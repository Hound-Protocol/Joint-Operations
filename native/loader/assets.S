/* Files built into the loader: the link window's fonts (SIL OFL) and its three sounds (Pixabay Content License,
   trimmed and levelled). See assets/README.md. */
    .section .rdata,"dr"
    .balign 16
    .globl jo_font_head
jo_font_head:      .incbin "assets/BarlowSemiCondensed-Medium.ttf"
    .globl jo_font_head_end
jo_font_head_end:
    .balign 16
    .globl jo_font_mono
jo_font_mono:      .incbin "assets/JetBrainsMono-Regular.ttf"
    .globl jo_font_mono_end
jo_font_mono_end:
    .balign 16
    .globl jo_snd_tick
jo_snd_tick:       .incbin "assets/tick.wav"
    .balign 16
    .globl jo_snd_connected
jo_snd_connected:  .incbin "assets/connected.wav"
    .balign 16
    .globl jo_snd_failed
jo_snd_failed:     .incbin "assets/failed.wav"
    .balign 16
    .globl jo_snd_marker
jo_snd_marker:     .incbin "assets/marker.wav"
    .balign 16
    .globl jo_snd_step
jo_snd_step:       .incbin "assets/step.wav"
    .balign 16
    .globl jo_snd_redo
jo_snd_redo:       .incbin "assets/redo.wav"
