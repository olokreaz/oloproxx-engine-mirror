    .text
    .intel_syntax noprefix

    // Объявляем внешний символ Coroutine_Finish с его MSVC-манглированным именем
    .extern ?Coroutine_Finish@@YAXXZ

    // ----------------------------------------------------------------------------
    // Function: SaveNonVolatileRegs
    // Сохраняет регистры, которые не изменяются по соглашению Win64.
    // Вход: rcx – указатель на массив из 8 qword
    // ----------------------------------------------------------------------------
    .global SaveNonVolatileRegs
SaveNonVolatileRegs:
    mov [rcx + 0], rbx
    mov [rcx + 8], rbp
    mov [rcx + 16], rsi
    mov [rcx + 24], rdi
    mov [rcx + 32], r12
    mov [rcx + 40], r13
    mov [rcx + 48], r14
    mov [rcx + 56], r15
    ret

    // ----------------------------------------------------------------------------
    // Function: Coroutine_Launch_ASM
    // Параметры по Win64: rcx, rdx, r8, r9
    //   rcx – указатель, куда записывается "верх" стека корутины (корректируем значение rsp)
    //   rdx – указатель, куда сохраняется адрес сохранённых регистров
    //   r8  – указатель на функцию (pfnExec)
    //   r9  – параметр для pfnExec (pvParam)
    // ----------------------------------------------------------------------------
    .global Coroutine_Launch_ASM
Coroutine_Launch_ASM:
    // Сохраняем неволатильные регистры в обратном порядке.
    push r15
    push r14
    push r13
    push r12
    push rdi
    push rsi
    push rbp
    push rbx

    // Выделяем пространство под shadow space и для выравнивания:
    // Здесь вычитается 0x28 (40 байт) из rsp.
    sub rsp, 0x28

    // Вычисляем "верх" стека для корутины:
    // Согласно исходному коду: верх = rsp + 0x70.
    lea rax, [rsp + 0x70]
    mov [rcx], rax

    // Сохраняем адрес области с сохранёнными регистрами.
    lea rax, [rsp + 0x28]
    mov [rdx], rax

    // Вызываем pfnExec(pvParam)
    mov rcx, r9
    call r8

    // После возврата вызываем Coroutine_Finish, которая не возвращает.
    call "?Coroutine_Finish@@YAXXZ"

    // ----------------------------------------------------------------------------
    // Function: Coroutine_LongJmp_Unchecked
    // Параметры по Win64: rcx = buf (jmp_buf), rdx = nResult.
    // Восстанавливает регистры и переходит по адресу, сохранённому в buf.
    // Структура _JUMP_BUFFER предполагается со следующей разметкой:
    //   offset  0: m_Frame (8 байт)
    //   offset  8: m_Rbx   (8)
    //   offset 16: m_Rsp   (8)
    //   offset 24: m_Rbp   (8)
    //   offset 32: m_Rsi   (8)
    //   offset 40: m_Rdi   (8)
    //   offset 48: m_R12   (8)
    //   offset 56: m_R13   (8)
    //   offset 64: m_R14   (8)
    //   offset 72: m_R15   (8)
    //   offset 80: m_Rip   (8)
    //   offset 88: m_MxCsr (4)
    //   offset 92: m_FpCsr (2)
    //   offset 94: m_Spare (2) -- пропускаем
    //   offset 96: m_Xmm6  (16)
    //   offset 112: m_Xmm7 (16)
    //   offset 128: m_Xmm8 (16)
    //   offset 144: m_Xmm9 (16)
    //   offset 160: m_Xmm10 (16)
    //   offset 176: m_Xmm11 (16)
    //   offset 192: m_Xmm12 (16)
    //   offset 208: m_Xmm13 (16)
    //   offset 224: m_Xmm14 (16)
    //   offset 240: m_Xmm15 (16)
    // ----------------------------------------------------------------------------
    .global Coroutine_LongJmp_Unchecked
Coroutine_LongJmp_Unchecked:
    // Зануляем rax и переносим nResult (rdx) в eax.
    xor rax, rax
    mov eax, edx

    // Восстанавливаем регистры из структуры, на которую указывает rcx.
    mov rdx, qword ptr [rcx + 0]     // m_Frame (обычно не используется далее)
    mov rbx, qword ptr [rcx + 8]       // m_Rbx
    mov rsp, qword ptr [rcx + 16]      // m_Rsp
    mov rbp, qword ptr [rcx + 24]      // m_Rbp
    mov rsi, qword ptr [rcx + 32]      // m_Rsi
    mov rdi, qword ptr [rcx + 40]      // m_Rdi
    mov r12, qword ptr [rcx + 48]      // m_R12
    mov r13, qword ptr [rcx + 56]      // m_R13
    mov r14, qword ptr [rcx + 64]      // m_R14
    mov r15, qword ptr [rcx + 72]      // m_R15
    mov r10, qword ptr [rcx + 80]      // m_Rip

    // Восстанавливаем MXCSR и FPU control word.
    ldmxcsr dword ptr [rcx + 88]       // m_MxCsr
    fldcw word ptr [rcx + 92]          // m_FpCsr

    // Восстанавливаем XMM-регистры.
    movaps xmm6, xmmword ptr [rcx + 96]    // m_Xmm6
    movaps xmm7, xmmword ptr [rcx + 112]   // m_Xmm7
    movaps xmm8, xmmword ptr [rcx + 128]   // m_Xmm8
    movaps xmm9, xmmword ptr [rcx + 144]   // m_Xmm9
    movaps xmm10, xmmword ptr [rcx + 160]  // m_Xmm10
    movaps xmm11, xmmword ptr [rcx + 176]  // m_Xmm11
    movaps xmm12, xmmword ptr [rcx + 192]  // m_Xmm12
    movaps xmm13, xmmword ptr [rcx + 208]  // m_Xmm13
    movaps xmm14, xmmword ptr [rcx + 224]  // m_Xmm14
    movaps xmm15, xmmword ptr [rcx + 240]  // m_Xmm15

    // Эмитируем байт 0x48, чтобы обеспечить REX-префикс.
    .byte 0x48

    // Переход по адресу, сохранённому в m_Rip.
    jmp r10

    .att_syntax prefix
