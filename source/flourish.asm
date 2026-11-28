.code
ALIGN 16

Report MACRO level, msg
    mov rcx, level
    lea rdx, [msg]
    mov r8, [rbp-160]
    mov r9, [rbp-176]
    mov rax, [rbp-48]
    mov [rsp+20h], rax
    mov rax, [rbp-56]
    mov [rsp+28h], rax
    call ReportMessage
ENDM

flourish PROC
    jmp entry

szGetProcAddress      db "GetProcAddress", 0
szLoadLibraryW         db "LoadLibraryW", 0

szOpenMutexW           db "OpenMutexW", 0
szOpenFileMappingW     db "OpenFileMappingW", 0
szMapViewOfFile        db "MapViewOfFile", 0
szWaitForSingleObject  db "WaitForSingleObject", 0
szReleaseMutex         db "ReleaseMutex", 0
szGetLastError         db "GetLastError", 0

ALIGN 8
wszMutex dw 'L','o','c','a','l','\','D','4','1','S','Y','.','R','e','p','o','r','t','.','M','u','t','e','x', 0
wszMapping dw 'L','o','c','a','l','\','D','4','1','S','Y','.','R','e','p','o','r','t', 0
wszMsgStart dw '[', 273Fh, ']',' ','i','n','j','e','c','t','i','n','g',' ','d','4','1','s','y','.','d','l','l','.','.','.', 0
wszMsgError dw '[', 273Fh, ']',' ','e','r','r','o','r',' ','o','c','c','u','r','r','e','d', 0
wszMsgEnd dw '[', 273Fh, ']',' ','d','4','1','s','y','.','d','l','l',' ','i','n','j','e','c','t','e','d', 0

ALIGN 16
entry:
    push rbp
    mov rbp, rsp
    and rsp, -16
    
    sub rsp, 300h
    mov [rsp+200h], rsi
    mov [rsp+208h], rdi
    mov [rsp+210h], rbx
    mov [rsp+218h], r12
    mov [rsp+220h], r13
    mov [rsp+228h], r14
    mov [rsp+230h], r15

    mov [rbp-120], rcx      ; Save lpParameter (DLL path)

    ; 1. Get Kernel32 Base
    mov rax, gs:[60h]
    mov rax, [rax + 18h]
    mov rax, [rax + 20h]
    mov rax, [rax]
    mov rax, [rax]
    mov rbx, [rax + 20h]
    mov [rbp-8], rbx

    ; 2. Find GetProcAddress
    mov rcx, rbx
    lea rdx, [szGetProcAddress]
    call GetExportAddress
    mov [rbp-16], rax

    ; OpenMutexW
    mov rcx, [rbp-8]
    lea rdx, [szOpenMutexW]
    mov rax, [rbp-16]
    call rax
    mov [rbp-24], rax
    ; OpenFileMappingW
    mov rcx, [rbp-8]
    lea rdx, [szOpenFileMappingW]
    mov rax, [rbp-16]
    call rax
    mov [rbp-32], rax
    ; MapViewOfFile
    mov rcx, [rbp-8]
    lea rdx, [szMapViewOfFile]
    mov rax, [rbp-16]
    call rax
    mov [rbp-40], rax
    ; WaitForSingleObject
    mov rcx, [rbp-8]
    lea rdx, [szWaitForSingleObject]
    mov rax, [rbp-16]
    call rax
    mov [rbp-48], rax
    ; ReleaseMutex
    mov rcx, [rbp-8]
    lea rdx, [szReleaseMutex]
    mov rax, [rbp-16]
    call rax
    mov [rbp-56], rax
    ; GetLastError
    mov rcx, [rbp-8]
    lea rdx, [szGetLastError]
    mov rax, [rbp-16]
    call rax
    mov [rbp-104], rax
    ; LoadLibraryW
    mov rcx, [rbp-8]
    lea rdx, [szLoadLibraryW]
    mov rax, [rbp-16]
    call rax
    mov [rbp-112], rax

    ; Open Mutex
    mov rcx, 00100001h      ; SYNCHRONIZE | MUTEX_MODIFY_STATE
    xor rdx, rdx
    lea r8, [wszMutex]
    mov rax, [rbp-24]       ; OpenMutexW
    call rax
    mov [rbp-160], rax
    test rax, rax
    jz Cleanup

    ; Open File Mapping (Report)
    mov rcx, 2              ; FILE_MAP_WRITE
    xor rdx, rdx
    lea r8, [wszMapping]
    mov rax, [rbp-32]       ; OpenFileMappingW
    call rax
    mov [rbp-168], rax
    test rax, rax
    jz Cleanup

    ; Map View Of File (Report)
    mov rcx, [rbp-168]
    mov rdx, 2              ; FILE_MAP_WRITE
    xor r8, r8
    xor r9, r9
    mov qword ptr [rsp + 20h], 0
    mov rax, [rbp-40]       ; MapViewOfFile
    call rax
    mov [rbp-176], rax
    test rax, rax
    jz Cleanup

    ; Write Start Message
    Report 3, wszMsgStart

    ; Load d41sy.dll
    mov rcx, [rbp-120] ; lpParameter (DLL path)
    mov rax, [rbp-112] ; LoadLibraryW
    call rax

    jmp SuccessOut

ErrorOut:
    ; GetLastError
    mov rax, [rbp-104]
    call rax
    
    ; We'll just report a generic error for now, but we could format the error code
    Report 2, wszMsgError

SuccessOut:
    ; Write End Message
    Report 3, wszMsgEnd

Cleanup:
    mov rsi, [rsp+200h]
    mov rdi, [rsp+208h]
    mov rbx, [rsp+210h]
    mov r12, [rsp+218h]
    mov r13, [rsp+220h]
    mov r14, [rsp+228h]
    mov r15, [rsp+230h]
    mov rsp, rbp
    pop rbp
    ret

flourish ENDP

; RCX = hModule, RDX = lpProcName
GetExportAddress:
    push rdi
    push rsi
    push rbx

    mov r8, rcx
    mov eax, [r8 + 3Ch]
    mov r9, r8
    add r9, rax
    
    mov eax, [r9 + 88h]
    mov r9, r8
    add r9, rax
    
    mov r10d, [r9 + 18h]
    mov eax, [r9 + 20h]
    mov r11, r8
    add r11, rax

    xor rax, rax

find_name_loop:
    cmp eax, r10d
    jge not_found

    mov edi, [r11 + rax * 4]
    add rdi, r8
    mov rsi, rdx

compare_loop:
    mov cl, byte ptr [rdi]
    mov bl, byte ptr [rsi]
    cmp cl, bl
    jne name_mismatch
    test cl, cl
    jz name_found
    inc rdi
    inc rsi
    jmp compare_loop

name_mismatch:
    inc rax
    jmp find_name_loop

name_found:
    mov ecx, [r9 + 24h]
    add rcx, r8
    movzx ecx, word ptr [rcx + rax * 2]

    mov edx, [r9 + 1Ch]
    add rdx, r8
    mov eax, [rdx + rcx * 4]
    add rax, r8
    jmp done

not_found:
    xor rax, rax

done:
    pop rbx
    pop rsi
    pop rdi
    ret

; RCX = Level, RDX = Message, R8 = hMutex, R9 = pBuffer
; [rsp+28h] = pWaitForSingleObject, [rsp+30h] = pReleaseMutex
ReportMessage PROC
    push rbp
    mov rbp, rsp
    push rsi
    push rdi
    push rbx
    sub rsp, 28h

    mov [rbp+10h], rcx      ; Level
    mov [rbp+18h], rdx      ; Message
    mov [rbp+20h], r8       ; hMutex
    mov [rbp+28h], r9       ; pBuffer

    ; WaitForSingleObject(hMutex, INFINITE)
    mov rcx, r8
    mov rdx, 0FFFFFFFFh     ; INFINITE
    mov rax, [rbp+30h]      ; pWaitForSingleObject
    call rax

    ; Write to Buffer
    mov rbx, [rbp+28h]      ; pBuffer
    mov eax, [rbx]          ; WriteCount
    and eax, 0FFh           ; WriteCount % 256

    imul eax, eax, 260      ; sizeof(REPORT_ENTRY)
    add eax, 4              ; offset to Entries array
    add rbx, rax            ; rbx = &entry

    mov eax, dword ptr [rbp+10h] ; Level
    mov dword ptr [rbx], eax     ; entry->Level = Level

    ; Copy Message to entry->Text
    mov rsi, [rbp+18h]      ; Message
    lea rdi, [rbx + 4]      ; entry->Text
msg_copy_loop:
    mov ax, [rsi]
    mov [rdi], ax
    add rsi, 2
    add rdi, 2
    test ax, ax
    jnz msg_copy_loop

    ; InterlockedIncrement(&pBuffer->WriteCount)
    mov rbx, [rbp+28h]
    lock inc dword ptr [rbx]

    ; ReleaseMutex(hMutex)
    mov rcx, [rbp+20h]
    mov rax, [rbp+38h]      ; pReleaseMutex
    call rax

    add rsp, 28h
    pop rbx
    pop rdi
    pop rsi
    pop rbp
    ret
ReportMessage ENDP

END