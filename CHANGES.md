# Changes

Dates are file dates from the project history (2026).

## 2.6 — 1 December
- Calculator: the add-in writes nothing to USB until the Mac app says it is
  ready. Before this, a plugged-in cable with no Mac app running made the
  calculator slow and could hang it.
- Mac app and phrase list: only the version label changed.
- Packaging (9 December): `calculator/main.c` and `MATHLINK.g3a` are the 2.6 build
  that was installed on the calculator on 1 December; nothing was rebuilt.

## 2.5 — 24 November
- Calculator: 72 more phrases for graphs, surds and algebraic fractions
  (330 in total, up from 258); phrase limit raised from 320 to 400.
- Mac bridge: answers can come from Claude Code (now the default) or from the
  Codex CLI.

## 2.4.1 — 12 November (Mac only)
- Codex model settings sent explicitly with every request
  (gpt-6.1-sol, reasoning medium, fast tier) and shown in the Mac window.

## 2.4 — 12 November
- 258 full question phrases in the F4 list, with search by any word.

## 2.3 — 12 November
- F4 phrase list with search (44 phrases).
- Fixed the 'm' glyph in the calculator font; short commands such as
  `line (2,3) (4,7)` and `f=...;g=...;fg(2)`.

## 2.2 — 12 November
- Fixed: opening MathLink a second time from MENU closed it at once
  (the add-in now asks gint to restart on re-entry).
- WRITE ON PAPER / EXPLANATION answer format; F4 input help; optional forms
  moved under OPTN.

## 2.1 — 12 November
- Offline forms for straight lines, functions, composite and inverse
  functions, domain and range, quadratics and GDC questions.

## 1.x — 11 November
- First version: question typed on the calculator, answer from the Mac.
- Dictation with the Mac microphone (F6) and a draft to check before sending.
- Chat history kept on the Mac; Russian and English dictation.
- First installer for another Mac (1.1).

## Packaging of the 2.5 public release (25 November)
- Calculator sources and `MATHLINK.g3a` are byte-identical to the 2.5 build
  that was installed on the calculator on 24 November.
- Mac side: version label in the window changed to 2.5 and the subtitle to
  "Claude Code / Codex"; `topics.txt` header, model section and phrase count
  updated to match 2.5; one stale error hint in `bridge.py` now points to
  `installer.py`.
- New `installer.py` builds the Mac app from source on the user's Mac
  (no prebuilt Mac app is shipped); `--backend codex` switches the AI.
- `tests/test_ui.c`: include path adjusted to the release layout.

### Tutor instruction wording (25.11.2026)
`bridge.py`: the tutor instruction no longer mentions any particular school or class
(wording only; the same rules for the answer).
