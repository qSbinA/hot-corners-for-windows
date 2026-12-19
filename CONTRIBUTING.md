# Contributing to Hot Corners for Windows

Thanks for helping. Bug reports, ideas and pull requests are all welcome.

## Report a bug

Open an issue and pick **Bug report**. Please include:

- Your Windows version (Settings > System > About).
- The Hot Corners version (Settings > Apps > Installed apps, or the Setup file name).
- Your display scaling (Settings > System > Display > Scale).
- Which corner and which action, what you did, what you expected, and what happened.

First check [Troubleshooting](docs/TROUBLESHOOTING.md). Many problems have a quick fix there.

## Suggest a feature

Open an issue and pick **Feature request**. Tell us what you want to do and why. Hot Corners is meant
to stay small, so not every idea will fit, but every idea gets read.

## Build and test

You need Windows 11, PowerShell and Git. Clone the repository, then run these from its folder:

```powershell
git clone https://github.com/qSbinA/hot-corners-for-windows.git
cd hot-corners-for-windows
./setup-toolchain.ps1   # once per PC: installs the C compiler (LLVM-MinGW)
./build.ps1 test        # compile and run the unit tests
./build.ps1 all         # tests, then build\Corners.exe
./build.ps1 installer   # tests, app, then dist\HotCorners-Setup-<version>.exe (needs Inno Setup 6)
```

More detail is in [Building](docs/BUILDING.md). [Architecture](docs/ARCHITECTURE.md) explains how the
code fits together, and [Changing features](docs/CHANGING-FEATURES.md) shows where to make common changes.

## Code style

- C11, compiled with `-Wall -Wextra -Werror`. The build must have no warnings.
- Follow [.editorconfig](.editorconfig): UTF-8, 4 spaces, LF line endings (CRLF for `.ps1`, `.rc`
  and `.manifest`), a final newline, no trailing spaces.
- Keep the app tiny and cheap when idle. The one 100 ms coalescable timer is the only periodic work. No
  hooks, no extra timers or threads that wake up for nothing, no new runtime dependencies.
- Put pure logic in `src/logic.c` with tests in `tests/test_logic.c`. Keep Windows calls out of it.
- Never rename the stored action names (for example `All Windows` or `Monitors Off`). They are the
  `corners.ini` format, and renaming one would break existing settings.

## Pull request checklist

- [ ] `./build.ps1 all` passes with no warnings.
- [ ] New logic has a unit test.
- [ ] No stored action names were renamed.
- [ ] Docs and `CHANGELOG.md` are updated if behavior changed.
- [ ] The change is small and focused on one thing.

By contributing, you agree that your work is released under the same terms as the project: the MIT
License with the Commons Clause condition (free to use and change, not for sale). See [LICENSE](LICENSE).
