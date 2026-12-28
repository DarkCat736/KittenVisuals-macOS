
    .global FILAGUI_RESOURCES_PACKAGE
    .section .rodata
    .balign 8
FILAGUI_RESOURCES_PACKAGE:
    .incbin "filagui_resources.bin"
#if defined(__ELF__)
    .section .note.GNU-stack,"",%progbits
#endif

