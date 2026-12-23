#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#ifdef AC_NATIVE
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)
#define ASM_SOURCE(FOLDER, NAME)
#define DATA_LABEL(NAME, BASE, OFF)
#else
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        ".set noat\n" \
        ".set noreorder\n" \
        ".include \"" FOLDER "/" #NAME ".s\"\n" \
        ".set reorder\n" \
        ".set at\n" \
    )
#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        ".include \"" FOLDER "/" #NAME ".s\"\n" \
    )
#endif

#endif /* INCLUDE_ASM_H */
