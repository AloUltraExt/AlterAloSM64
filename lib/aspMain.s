#include "macros.inc"
.set UCODE_SIZE, 0x800

.section .text


/* Audio Bins */

/*
 * Shindou is the only version to actually edit the audio microcode, and iQue uses Shindou's codebase
 */

.balign 16
glabel aspMainTextStart
#if VERSION_SH == 1 || VERSION_CN == 1
    .incbin "lib/PR/audio/aspMainSh.bin"
#else
    .incbin "lib/PR/audio/aspMain.bin"
#endif
glabel aspMainTextEnd

/* DATA SECTION START */

.section .data

/* Audio Data */

.balign 16
glabel aspMainDataStart
#if VERSION_SH == 1 || VERSION_CN == 1
    .incbin "lib/PR/audio/aspMainSh_data.bin"
#else
    .incbin "lib/PR/audio/aspMain_data.bin"
#endif
glabel aspMainDataEnd
