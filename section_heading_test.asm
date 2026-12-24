; Simulate a renderer with a cached Y coordinate and a trampoline.
EXTERN sectionResume:QWORD
.code
testHeading PROC
    sub rsp, 128h
    movaps [rsp+110h], xmm6
    movaps xmm6, xmm2
    movss dword ptr [rsp+108h], xmm2
    mov [rsp+100h], ecx
    lea rax, resumed
    lea r8, sectionResume
    mov [r8+rcx*8], rax
    jmp rdx
resumed:
    movss xmm0, dword ptr [rsp+108h]
    cmp dword ptr [rsp+100h], 3
    jne finished
    movaps xmm0, xmm6
finished:
    movaps xmm6, [rsp+110h]
    add rsp, 128h
    ret
testHeading ENDP
; Run the real heading and exit bridges with the worker and mechanism
; frame used at 0x7B9876 and 0x7B9A0A. The caller owns the Y coordinate.
EXTERN listResume:QWORD
EXTERN listSites:BYTE
testList PROC
    push rbp
    push rsi
    push r12
    sub rsp, 410h
    mov rsi, rcx
    mov r12, rdx
    lea rbp, [r8+80h]
    lea rax, listResume
    lea rcx, headingDone
    lea rdx, exitDone
    mov [rax+4*8], rcx
    mov [rax+11*8], rcx
    mov [rax+38*8], rdx
    mov [rax+39*8], rdx
    mov [rsp+248h], r9
    mov [rsp+3F8h], r9
    test byte ptr [rsp+450h], 1
    jnz mechanism
    jmp qword ptr [listSites+4*40]
mechanism:
    jmp qword ptr [listSites+11*40]
headingDone:
    test byte ptr [rsp+450h], 1
    jnz mechanismDone
    jmp qword ptr [listSites+38*40]
mechanismDone:
    jmp qword ptr [listSites+39*40]
exitDone:
    add rsp, 410h
    pop r12
    pop rsi
    pop rbp
    ret
testList ENDP
; Factory import/export and plain headings. The window is at [rbp+28h].
testStoreHeading PROC
    push rbp
    push r13
    push r15
    mov r15, rcx
    mov r13, rdx
    lea rbp, [r8+80h]
    lea rax, storeDone
    test r13, r13
    jz plainStore
    mov [listResume+35*8], rax
    jmp qword ptr [listSites+35*40]
plainStore:
    mov [listResume+61*8], rax
    jmp qword ptr [listSites+61*40]
storeDone:
    pop r15
    pop r13
    pop rbp
    ret
testStoreHeading ENDP
EXTERN actionExit:PROC
EXTERN actionMore:QWORD
EXTERN actionDone:QWORD
testAction PROC
    push rbx
    push rsi
    push r13
    push r14
    push r15
    sub rsp, 90h
    movaps [rsp+60h], xmm9
    movaps [rsp+70h], xmm10
    movaps [rsp+80h], xmm11
    mov r13, rcx
    mov r15, rdx
    mov r14d, r8d
    mov ebx, r9d
    xor esi, esi
    mov eax, 42C80000h
    movd xmm9, eax
    movd xmm10, eax
    mov eax, 42000000h
    movd xmm11, eax
    lea rax, overflow
    mov actionMore, rax
    lea rax, normal
    mov actionDone, rax
    jmp actionExit
overflow:
    mov eax, 1000
    jmp checkCount
normal:
    xor eax, eax
checkCount:
    add eax, [rsp+50h]
    cmp ebx, [rsp+50h]
    je restored
    mov eax, -1
restored:
    movaps xmm9, [rsp+60h]
    movaps xmm10, [rsp+70h]
    movaps xmm11, [rsp+80h]
    add rsp, 90h
    pop r15
    pop r14
    pop r13
    pop rsi
    pop rbx
    ret
testAction ENDP
END
