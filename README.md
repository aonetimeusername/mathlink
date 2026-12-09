# MathLink 2.6

MathLink turns a Casio fx-CG50 graphing calculator into a chat window for maths
homework. You type a question on the calculator (or dictate it into the Mac
microphone), press F1, and a small app on your Mac sends it to the AI you are
signed in to (Claude Code by default, or the Codex CLI). The worked solution
comes back to the calculator screen in two parts: **WRITE ON PAPER** (lines you
can copy into your exercise book) and **EXPLANATION** (why it works). A few
topics — straight lines through two points and quadratics — are also solved
exactly on the calculator itself, without the Mac.

*Русская версия: [README.ru.md](README.ru.md).*

## What you need

- A **Casio fx-CG50** that can run add-ins (`.g3a` files).
- A **Mac with macOS 13 or newer** (Apple Silicon or Intel).
- A **USB data cable** for the calculator.
- **Apple Command Line Tools** (they give you `/usr/bin/python3` and `swiftc`).
  If they are missing, run `xcode-select --install` in Terminal.
- **Your own AI sign-in**, one of:
  - **Claude Code** (default), installed and signed in with your own account, or
  - **Codex CLI**, installed and signed in with your own ChatGPT account.
- Optional: permission for the **microphone** and **speech recognition** on the
  Mac, if you want to dictate with F6.

Nothing else is bundled: no account, no key, no model. Your questions go to the
AI service under your own account and its terms.

## Install

1. Unzip `mathlink-2.6.zip`. You get a folder `MathLink-2.6`.
2. Open **Terminal** and go into that folder, for example:
   ```sh
   cd ~/Downloads/MathLink-2.6
   ```
3. Check that everything is in place (this changes nothing):
   ```sh
   /usr/bin/python3 installer.py --check
   ```
   It checks the files against `MANIFEST.json`, macOS, `swiftc`, your Claude
   Code (or Codex) sign-in and the USB library. Fix anything marked `!`.
4. Build and install the Mac app:
   ```sh
   /usr/bin/python3 installer.py --app-only
   ```
   The app is compiled on your Mac from `host/` (about a minute) and installed
   as `~/Applications/Math Link.app`, plus a starter
   `~/Applications/Open MathLink.command`. To use Codex instead of Claude Code,
   add `--backend codex`.
5. Put the add-in on the calculator: connect the USB cable and press **F1 (USB
   Flash)** on the calculator, then run
   ```sh
   /usr/bin/python3 installer.py --calculator-only
   ```
   The installer checks that the drive really is the calculator, keeps a copy
   of an older `MATHLINK.g3a` if there is one, verifies the copy and ejects
   the drive. Unplug the cable, press EXIT on the calculator.

   Without the installer: copy `calculator/MATHLINK.g3a` to the top level of
   the calculator drive, eject it, unplug.

If macOS refuses to load `libusb-1.0.dylib` the first time (it came from the
internet with the zip), open **System Settings → Privacy & Security** and allow
it there. You do not need to switch any protection off.

## Every day

1. On the Mac, open `~/Applications/Open MathLink.command` (or Math Link.app).
   Keep its window open. It shows the connection and the chat.
2. On the calculator, open **MENU → MathLink** *without* the cable, then plug
   the cable in. Wait for **Mac connected**.
3. Type or dictate the whole question and press **F1**.

USB Flash mode is only for installing. If you quit with MENU, just open
MathLink again; your chat history stays on the Mac.

## Keys

| Key | What it does |
|---|---|
| **F1** / EXE | send the question; on an answer: write a reply in the same chat |
| **F2** / ALPHA | letters (abc, red key labels) or numbers (123) |
| **F3** | chat history |
| **F4** | phrase list with search (see below) |
| **F5** | symbols, including space |
| **F6** | Mac microphone: start / stop dictation (max 45 s); check the draft, F1 sends it |
| SHIFT | yellow functions: SHIFT+x² gives `sqrt(`, SHIFT+log/ln give `10^(`/`e^(` |
| OPTN | chat menu: history, new chat, offline forms, retry, cancel, formula revision |
| ↑ ↓, F5/F6 | scroll an answer, page by page |
| F2 / F3 on an answer | pick option 1 or 2 when the AI asks to clarify |
| MENU | quit |

**Phrases (F4).** 330 ready-made question phrases such as *Find the distance
between*, *State the domain and range*, *Write down an expression for f^-1(x)*,
*Simplify sqrt(...)*. Search starts in abc mode: type the first letters of any
word (`dis`, `dom`, `inv`, `surd`, `round`), pick with ↑/↓, EXE inserts the
phrase at the cursor. Inserting never sends anything; add your numbers, then
F1. F3 or AC clears the search, EXIT goes back unchanged. The full list is in
`phrases/phrase-list.txt`.

**Short commands** also work: `line (2,3) (4,7)`, `dist (-2,1) (3,4)`,
`mid (-2,1) (3,4)`, `f=3x+2;g=x^2+4;fg(2)`, `f=(x-2)^2+3,x>=2;inv f dr`.

**Offline forms** (OPTN → Offline forms): *Points / straight lines* and
*Quadratic* are calculated exactly on the calculator with fractions and surds,
no Mac needed. The other forms (functions, composite/inverse, domain/range,
GDC) build a clean question for the AI.

## How it works

```
 fx-CG50                      USB cable                  Mac
┌──────────────────┐   (fxlink bulk messages)   ┌─────────────────────────────┐
│ MATHLINK.g3a     │ ─────── question ────────▶ │ Math Link.app (window, mic) │
│ editor, phrases, │                            │   └ bridge.py (PyUSB+libusb)│
│ offline forms    │ ◀────── answer ─────────── │       └ claude -p  /  codex exec
└──────────────────┘   plain text, ≤ 7900 chars └──────────────┬──────────────┘
                                                               │ your sign-in
                                                               ▼
                                                     AI model (Claude / Codex)
```

- The calculator add-in is C on the [gint](https://git.planet-casio.com/Lephenixnoir/gint)
  kernel. It talks to the Mac over USB as a vendor-specific interface.
- `bridge.py` finds the calculator, keeps the chat (the newest messages of the
  current chat, up to about 100,000 characters, go along as context), runs your CLI with a fixed tutoring instruction and no tools, turns
  the reply into plain ASCII and sends it back. Requests time out after 150 s.
- API keys in the environment are ignored on purpose: the bridge uses the
  CLI's own sign-in (your subscription).
- Dictation uses Apple's Speech framework (on-device when the Mac supports it,
  otherwise Apple may process the audio). Nothing is sent to the AI until you
  confirm the text on the calculator.
- Chat history is stored only on your Mac:
  `~/Library/Application Support/MathLink/conversation.json`.

Models are set at the top of `host/bridge.py`: Claude `claude-sonnet-5-5` with
effort `medium`; Codex `gpt-6.1-sol`, reasoning `medium`, service tier `fast`.
Change them there if your account has other models, then run the installer again.

## Limits — please read

- **Answers can be wrong.** Check every step, the domain and the rounding.
  Treat MathLink as a study helper, not as an authority.
- **Not for exams.** The calculator's Exam Mode blocks third-party add-ins, and
  using an AI during a test is not allowed anyway.
- The Mac must be on, awake and online. A MacBook's built-in microphone is off
  when the lid is closed.
- Keyboard input is Latin letters; dictation also accepts Russian. Answers come
  in English. A question can be up to 2047 bytes.
- The Mac app window is in Russian; the calculator screens are in English.
- Only one bridge can use the calculator at a time (quit Chem Link first).

## Build from source

**Mac app.** `installer.py` does it for you. By hand:
```sh
swiftc -O -parse-as-library -target arm64-apple-macosx13.0 \
  host/MathLink.swift host/Voice.swift -o MathLink
```
(use `x86_64-apple-macosx13.0` on Intel), then put the binary in
`Math Link.app/Contents/MacOS/`, `host/Info.plist` in `Contents/`, and
`bridge.py`, `chat.py`, `service.py`, `topics.txt`, `lib/` in `Contents/Resources/`.
The app runs `/usr/bin/python3 bridge.py --voice-ui` with `PYTHONPATH=Resources/lib`.

**Calculator add-in.** Install the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk)
with the sh-elf-gcc cross-compiler, gint, fxlibc and OpenLibm (the fxSDK
README explains GiteaPC; ready Docker images exist too). Then:
```sh
cd calculator
fxsdk build-cg
```
This writes `MATHLINK.g3a`. The shipped file was built with gint 2.11.0-91 and
GCC 14.1.0. This release was not rebuilt from source.

**Tests.** `tests/run_tests.sh` runs 20 host-side tests of the calculator UI
(phrase search, forms, voice draft, restart) with a normal C compiler:
`GINT_INCLUDE=/path/to/gint/include ./tests/run_tests.sh`.

**Phrases** live in `calculator/phrases.c` (label, inserted text, search
keywords, cursor offset); `phrases/phrase-catalog.json` has the same data.

## Files

| Path | What |
|---|---|
| `calculator/` | add-in source (C), icons, `CMakeLists.txt`, prebuilt `MATHLINK.g3a` |
| `host/` | Mac app (SwiftUI), Python USB bridge, `Info.plist`, `lib/` (PyUSB + libusb) |
| `installer.py` | checks, builds and installs everything |
| `phrases/` | the 330 phrases as a list and as JSON |
| `tests/` | host-side UI tests |
| `MANIFEST.json` | sha256 of every file |
| `LICENSE`, `THIRD-PARTY-NOTICES.md`, `licenses/` | licences |

## Licence

MIT, see `LICENSE`. Third-party parts (gint, fxlibc, OpenLibm, libgcc inside
the `.g3a`; PyUSB and libusb in `host/lib/`) keep their own licences, listed in
`THIRD-PARTY-NOTICES.md`.

Made by NAZAROFF.STUDIO — https://nazaroff.studio
