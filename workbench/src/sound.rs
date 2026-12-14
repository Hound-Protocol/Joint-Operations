// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! The Workbench's sounds (Probe 5-0C): the same short UI sounds as the loader's link window (Pixabay Content
//! License, trimmed and levelled, native/loader/assets). Windows plays them from memory; on Linux the Workbench is
//! silent (sound there would need an extra audio library). The speaker button in the title bar mutes them.
use std::sync::atomic::{AtomicBool, Ordering};

static ON: AtomicBool = AtomicBool::new(true);

#[derive(Clone, Copy)]
pub enum Snd {
    Click,
    Copy,
    Done,
    Notify,
    Connected,
    Failed,
    Tick,
}

pub fn set_on(on: bool) {
    ON.store(on, Ordering::Relaxed);
}
pub fn is_on() -> bool {
    ON.load(Ordering::Relaxed)
}

#[cfg(windows)]
pub fn play(s: Snd) {
    use windows_sys::Win32::Media::Audio::{PlaySoundW, SND_ASYNC, SND_MEMORY, SND_NODEFAULT};
    static CLICK: &[u8] = include_bytes!("../../native/loader/assets/click.wav");
    static COPY: &[u8] = include_bytes!("../../native/loader/assets/copy.wav");
    static DONE: &[u8] = include_bytes!("../../native/loader/assets/done.wav");
    static NOTIFY: &[u8] = include_bytes!("../../native/loader/assets/notify.wav");
    static CONNECTED: &[u8] = include_bytes!("../../native/loader/assets/connected.wav");
    static FAILED: &[u8] = include_bytes!("../../native/loader/assets/failed.wav");
    static TICK: &[u8] = include_bytes!("../../native/loader/assets/tick.wav");
    if !is_on() {
        return;
    }
    let w = match s {
        Snd::Click => CLICK,
        Snd::Copy => COPY,
        Snd::Done => DONE,
        Snd::Notify => NOTIFY,
        Snd::Connected => CONNECTED,
        Snd::Failed => FAILED,
        Snd::Tick => TICK,
    };
    // Returns at once; Windows plays the sound. A new sound replaces one still playing.
    unsafe {
        PlaySoundW(w.as_ptr() as *const u16, std::ptr::null_mut(), SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
}

#[cfg(not(windows))]
pub fn play(_s: Snd) {}
