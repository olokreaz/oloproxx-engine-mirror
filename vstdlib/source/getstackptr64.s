    .text
    .intel_syntax noprefix
    .global GetStackPtr64
GetStackPtr64:
    mov rax, rsp    // получаем указатель стека
    add rax, 8      // компенсируем 8-байтовое смещение (возвратный адрес)
    ret
    .att_syntax prefix 