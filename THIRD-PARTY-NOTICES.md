# Third-party notices

MathLink's own files (the sources in `calculator/`, including the font in
`calculator/font.c`, `host/*.swift`, `host/*.py`, `installer.py`, `tests/`, the
phrase lists) are released under the MIT License in `LICENSE`. The libraries
below belong to other people and keep their own licences. Full licence texts
are in `licenses/`.

## Inside the calculator add-in (`calculator/*.g3a`)

The `.g3a` file was built with the fxSDK toolchain (sh-elf-gcc 14.1.0) and is
statically linked with these libraries (link line: `libgint-cg.a`, `libc.a`,
`-lopenlibm`, `-lgcc`):

| Component | Version used | Licence | Text |
|---|---|---|---|
| gint (add-in kernel for CASIO calculators) | 2.11.0-91 | gint README: "This is free software: you may use it for any purpose, share it, modify it, and share your changes." The fxSDK repository's LICENSE (MIT, "Copyright (C) 2015-2022 gint/fxSDK contributors") covers gint/fxSDK contributors. | `licenses/gint-fxSDK-LICENSE-MIT.txt` |
| fxlibc (C library for gint) | dev branch at build time | CC0 1.0 Universal (text taken from the upstream repository) | `licenses/fxlibc-LICENSE-CC0.txt` |
| OpenLibm (maths library, calculator port) | as installed by GiteaPC at build time | Several permissive licences (BSD, ISC, MIT, public domain parts), see the upstream OpenLibm LICENSE.md | `licenses/OpenLibm-LICENSE.md` |
| libgcc from GCC | 14.1.0 | GPL-3.0 with the GCC Runtime Library Exception 3.1 | https://www.gnu.org/licenses/gcc-exception-3.1.html |

Sources: gint https://git.planet-casio.com/Lephenixnoir/gint ,
fxSDK https://git.planet-casio.com/Lephenixnoir/fxsdk ,
fxlibc https://git.planet-casio.com/Vhex-Kernel-Core/fxlibc ,
OpenLibm https://git.planet-casio.com/Lephenixnoir/OpenLibm (upstream https://github.com/JuliaMath/openlibm).

## Inside the Mac app (`host/lib/`, copied into the app by `installer.py`)

| Component | Version | Licence | Text |
|---|---|---|---|
| PyUSB (`host/lib/usb/`) | 1.3.1 | BSD 3-Clause | `licenses/PyUSB-LICENSE.txt` |
| libusb (`host/lib/libusb-1.0.dylib`, universal arm64 + x86_64) | the `libusb-1.0.dylib` files shipped in the libusb-package 1.0.30.1 wheels, joined into one universal file | GNU LGPL 2.1 | `licenses/libusb-LGPL.txt` |
| libusb-package (the packaging the dylib came from) | 1.0.30.1 | Apache 2.0 | `licenses/libusb-package-LICENSE.txt` |

libusb source code: https://github.com/libusb/libusb . Packaging:
https://github.com/pyocd/libusb-package . The bridge loads `lib/libusb-1.0.dylib`
at run time, so you can replace it with your own libusb build. If you delete it,
the bridge falls back to a `libusb_package` installed into `lib/`
(`pip install --target lib libusb-package`).

The Mac app also uses Apple system frameworks (SwiftUI, AppKit, AVFoundation,
Speech). They are part of macOS and are not redistributed here.

## Font

`calculator/font.c` contains the 7x13 bitmap font "MathLink Latin Cyrillic"
(Latin and Cyrillic glyphs) as hexadecimal glyph data. It has been part of the
project since the first version and ships under the project's MIT licence.
No generator script or source font file was found in the project history, so
its provenance is not documented beyond that.

## Not included

No calculator operating system files, no CASIO manuals, no AI model, no
account data. Answers come from the AI service you sign in to yourself
(Claude Code or Codex CLI) under that service's own terms.

## Trademarks

CASIO and fx-CG50 are trademarks of CASIO Computer Co., Ltd. Claude and
Claude Code are trademarks of Anthropic. Codex and ChatGPT are trademarks of
OpenAI. This project is not affiliated with or endorsed by any of them.
