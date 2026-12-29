# Contributing to Blood Bar

Bug reports, ideas and pull requests are welcome, also small ones such as a typo.

## Report a bug

[Open an issue](https://github.com/tuancookiez-hub/blood-bar/issues) with what you did, what you expected and what happened instead. Please add:

- the version of Blood Bar and of Windows
- how many screens you have, and their scaling
- a screenshot or a short recording, if it is something you can see

Is your taskbar gone? `bloodbar --restore` brings it back.

Take passwords, keys and private things out of logs and screenshots first.

Found a security hole? Not in an issue, please: see [SECURITY.md](SECURITY.md).

## Before a big change

Open an issue first, so that we agree on it before you spend your time. Small fixes can come straight as a pull request.

## Build it

You need Windows 11, Blood, LLVM 21, the Visual Studio 2022 build tools and the Windows SDK. The README names the [version of Blood](README.md#build-it).

`b.ps1` holds the folders of the author's PC. Change them to yours, and leave that change out of your pull request.

```powershell
powershell -ExecutionPolicy Bypass -File b.ps1 check    # names and types, in seconds
powershell -ExecutionPolicy Bypass -File b.ps1 test     # all tests
powershell -ExecutionPolicy Bypass -File b.ps1 dist     # dist\bloodbar.exe
.\dist\bloodbar.exe --try                                # beside the Windows taskbar, no keys taken
```

Use `--try` while you work: it leaves your taskbar and your keys alone.

## Where things are

| | |
|---|---|
| `src/bar/main.blood` | the start, the command line, and what happens when the bar is touched |
| `src/liquid` | how the blood moves, and `blood.hlsl`, the shader that draws it |
| `src/bar`, `src/panels` | the bar, its icons, and the panels that grow out of it |
| `src/system/guard.blood` | hiding the Windows taskbar, and bringing it back |
| `tests` | the tests |

The other folders are in the [README](README.md#build-it).

[FEATURES.md](FEATURES.md) lists every feature. `x` is tried and works, `~` is built but not all of it tried, `!` was never tried. Trying one of those on your PC helps too.

## Rules

- **Local only.** The program links no network library, and nothing may go online but the weather, which is off until it is switched on. `b.ps1 dist` refuses a build that does.
- **Whatever reads private things starts switched off:** notifications, the clipboard, login codes, recent files.
- **The Windows taskbar must always come back,** also after a crash.
- `src/liquid/shaders.blood` is written by `b.ps1` from `src/liquid/blood.hlsl`. Do not edit it by hand.

## Before you send it

- [ ] `b.ps1 test` passes.
- [ ] You ran it with `--try` and looked at it.
- [ ] A new feature has its line in [FEATURES.md](FEATURES.md).
- [ ] The pull request does one thing, and says what changed, why, and how you tried it.

By contributing, you agree that your work is shared under this project's licence, the [GPL 3.0](LICENSE).
