; Windows and Linux use different registers for C arguments.
%ifidn __OUTPUT_FORMAT__, win64
    %define INPUT  RCX
    %define OUTPUT RDX
    %define COUNT  R8
%else
    %define INPUT  RDI
    %define OUTPUT RSI
    %define COUNT  RDX
%endif

section .data
    divisor dd 255.0

section .text
    global imgCvtGrayInttoFloat

imgCvtGrayInttoFloat:
    MOV R10, 0                  ; Pixel index
    MOVSS XMM1, [rel divisor]   ; Load 255.0

convert_loop:
    CMP R10, COUNT
    JAE done                    ; Stop when all pixels are converted

    MOVZX EAX, BYTE [INPUT + R10] ; Read one unsigned byte
    CVTSI2SS XMM0, EAX            ; Convert integer to float
    DIVSS XMM0, XMM1              ; Divide by 255.0
    MOVSS [OUTPUT + R10 * 4], XMM0 ; Store the float (4 bytes)

    INC R10
    JMP convert_loop

done:
    RET

%ifidn __OUTPUT_FORMAT__, elf64
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
