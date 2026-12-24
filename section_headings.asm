; The four call sites have aligned stacks. Keep the live volatile registers
; across sectionVisible. Its return value is the extra height above the title.
EXTERN sectionVisible:PROC
EXTERN sectionResume:QWORD
.code
heading MACRO labelName, idx
labelName PROC
    sub rsp, 50h
    mov [rsp+20h], rax
    mov [rsp+28h], rcx
    mov [rsp+30h], rdx
    mov [rsp+38h], r9
    movaps [rsp+40h], xmm0
    mov ecx, idx
    call sectionVisible
    ; These two renderers already copied the vertical cursor.
    IF idx EQ 2
        addss xmm0, dword ptr [rsp+50h+108h]
        movss dword ptr [rsp+50h+108h], xmm0
    ELSEIF idx EQ 3
        addss xmm6, xmm0
    ENDIF
    movaps xmm0, [rsp+40h]
    mov r9, [rsp+38h]
    mov rdx, [rsp+30h]
    mov rcx, [rsp+28h]
    mov rax, [rsp+20h]
    add rsp, 50h
    jmp qword ptr [sectionResume+8*idx]
labelName ENDP
ENDM
heading officesVisible, 0
heading maintenanceVisible, 1
heading garbageVisible, 2
heading vehiclesVisible, 3

; Keep the native arguments and title coordinates across a mod callback.
; All sites have an aligned stack. No displaced instruction reads flags.
EXTERN listResume:QWORD
EXTERN listHeading:PROC
EXTERN listFinished:PROC
.const
PUBLIC listSites
ALIGN 8
listSites LABEL BYTE
listSite MACRO idx, location, listCall, ctx, wnd, xpos, ypos, store, bytes
    LOCAL entryPoint, firstByte, lastByte
    .const
    dq entryPoint
    dd location, listCall
    db lastByte-firstByte
firstByte LABEL BYTE
    db bytes
lastByte LABEL BYTE
    db (23-(lastByte-firstByte)) dup(0)
    .code
entryPoint:
    sub rsp, 0D0h
    mov [rsp+30h], rax
    mov [rsp+38h], rcx
    mov [rsp+40h], rdx
    mov [rsp+48h], r8
    mov [rsp+50h], r9
    mov [rsp+58h], r10
    mov [rsp+60h], r11
    movaps [rsp+70h], xmm0
    movaps [rsp+80h], xmm1
    movaps [rsp+90h], xmm2
    movaps [rsp+0A0h], xmm3
    movaps [rsp+0B0h], xmm4
    movaps [rsp+0C0h], xmm5
    mov ecx, idx
    IF listCall NE 0
        mov rdx, ctx
        mov r8, wnd
        lea r9, [xpos]
        lea rax, [ypos]
        mov [rsp+20h], rax
        mov rax, store
        mov [rsp+28h], rax
        call listHeading
    ELSE
        IF idx EQ 38
            mov rdx, [rsp+0D0h+248h]
        ELSE
            mov rdx, [rsp+0D0h+3F8h]
        ENDIF
        call listFinished
    ENDIF
    movaps xmm5, [rsp+0C0h]
    movaps xmm4, [rsp+0B0h]
    movaps xmm3, [rsp+0A0h]
    movaps xmm2, [rsp+90h]
    movaps xmm1, [rsp+80h]
    movaps xmm0, [rsp+70h]
    mov r11, [rsp+60h]
    mov r10, [rsp+58h]
    mov r9, [rsp+50h]
    mov r8, [rsp+48h]
    mov rdx, [rsp+40h]
    mov rcx, [rsp+38h]
    mov rax, [rsp+30h]
    add rsp, 0D0h
    jmp qword ptr [listResume+8*idx]
ENDM
include ..\section_sites.inc
EXTERN drawBuildingActions:PROC
EXTERN actionMore:QWORD
EXTERN actionDone:QWORD
.code
actionExit PROC
    ; The loop has finished. The native code uses both copies of the overflow count.
    sub rsp, 40h
    mov rcx, r13
    mov rdx, r15
    mov r8d, r14d
    lea r9, [rsp+20h]
    movss dword ptr [r9], xmm9
    movss dword ptr [r9+4], xmm10
    movss dword ptr [r9+8], xmm11
    call drawBuildingActions
    movss xmm9, dword ptr [rsp+20h]
    add rsp, 40h
    add ebx, eax
    mov [rsp+50h], ebx
    ; Reproduce both relative branches. The loader trampoline cannot relocate them.
    test ebx, ebx
    jne showMore
    cmp byte ptr [r15+6C4h], sil
    jne showMore
    jmp qword ptr [actionDone]
showMore:
    jmp qword ptr [actionMore]
actionExit ENDP
END
