#pragma once
#include <cstdint>
#include <cstring>
#include <windows.h>

namespace grml_chain {
// Only GRML retargets a five-byte jump without overwriting the next instruction.
// The Tesmio installer copies at least 14 bytes and must never receive this form.
inline bool bridge(const void* installer) {
    HMODULE owner{};
    return installer &&
           GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                  GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              static_cast<LPCWSTR>(installer), &owner) &&
           owner == GetModuleHandleW(L"grml_runtime.dll");
}

// MinHook leaves the bytes after E9 intact. A distant DLL uses one nearby
// FF 25 relay. The caller must verify the final target in a loaded image.
template <size_t N>
void* destination(const unsigned char* site, const unsigned char (&bytes)[N],
                  const unsigned char (&original)[N]) {
    static_assert(N >= 14);
    if (bytes[0] != 0xe9 || std::memcmp(bytes + 5, original + 5, N - 5))
        return nullptr;
    std::int32_t delta{};
    std::memcpy(&delta, bytes + 1, sizeof(delta));
    const auto start = reinterpret_cast<std::uintptr_t>(site);
    auto address = start + 5 + static_cast<std::uintptr_t>(delta);
    auto* target = reinterpret_cast<void*>(address);
    MEMORY_BASIC_INFORMATION relayPage{};
    if (!VirtualQuery(target, &relayPage, sizeof(relayPage)) || relayPage.State != MEM_COMMIT ||
        (relayPage.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
        return nullptr;
    if (relayPage.Type == MEM_PRIVATE) {
        unsigned char relay[14]{};
        if (!(relayPage.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) ||
            !ReadProcessMemory(GetCurrentProcess(), target, relay, sizeof relay, nullptr) ||
            std::memcmp(relay, "\xff\x25\0\0\0\0", 6))
            return nullptr;
        std::memcpy(&target, relay + 6, sizeof target);
        address = reinterpret_cast<std::uintptr_t>(target);
    }
    return address >= start && address < start + N ? nullptr : target;
}
} // namespace grml_chain
