/* Files built into the loader: the HUD's fonts (SIL OFL), its sounds (Pixabay Content License, trimmed and levelled)
   and our own mark. See assets/README.md. */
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
    .globl jo_snd_connected
jo_snd_connected:  .incbin "assets/connected.wav"
    .balign 16
    .globl jo_snd_failed
jo_snd_failed:     .incbin "assets/failed.wav"
    .balign 16
    .globl jo_snd_marker
jo_snd_marker:     .incbin "assets/marker.wav"
    .balign 16
    .globl jo_snd_chat
jo_snd_chat:       .incbin "assets/chat.wav"
    .balign 16
    .globl jo_snd_step
jo_snd_step:       .incbin "assets/step.wav"
    .balign 16
    .globl jo_snd_redo
jo_snd_redo:       .incbin "assets/redo.wav"
    .balign 16
    .globl jo_snd_boot
jo_snd_boot:       .incbin "assets/boot.wav"
    .balign 16
    .globl jo_snd_search
jo_snd_search:     .incbin "assets/search.wav"
    .balign 16
    .globl jo_snd_shutdown
jo_snd_shutdown:   .incbin "assets/shutdown.wav"
    .balign 16
    .globl jo_snd_warning
jo_snd_warning:    .incbin "assets/warning.wav"
    .balign 16
    .globl jo_snd_complete
jo_snd_complete:   .incbin "assets/complete.wav"
    .balign 16
    .globl jo_snd_done
jo_snd_done:       .incbin "assets/done.wav"
    .balign 16
    .globl jo_logo
jo_logo:           .incbin "assets/jo-mark.bin"
    .balign 16
    .globl jo_snd_startup
jo_snd_startup:    .incbin "assets/startup.wav"
