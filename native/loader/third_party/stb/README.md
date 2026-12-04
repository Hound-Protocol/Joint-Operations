# stb_truetype

`stb_truetype.h` from https://github.com/nothings/stb (commit 6b5799bae8a1fe3792691ef4b72ae26434c3e799, 2026-11-19), by Sean Barrett. MIT or public domain, at the user's choice; the licence text is at the end of the file.

One local change: four buffer-size multiplications are cast to `size_t` before multiplying (marked *Hound Protocol: size_t cast*), so they cannot overflow `int`. The loader only rasterizes its own two fonts at small sizes, so this never mattered in practice; it keeps code scanning clean.
