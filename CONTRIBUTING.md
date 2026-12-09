# Contributing — pvz-native-linux-c

🇮🇩 Bahasa Indonesia: [CONTRIBUTING.id.md](CONTRIBUTING.id.md)

Thanks for wanting to help. The project is small and deliberately simple, so
there are only a few rules — but some of them are absolute.

## Non-negotiable

### 1. Never attach game assets

Do not send `main.pak`, anything from `properties/`, `LawnStrings.txt`, artwork,
audio, fonts, or any other file from the game. That belongs to Electronic Arts,
not to this project. Pull requests or issues carrying them are closed
immediately.

If you need data to test something, build synthetic data the way `tests/`
already does:

```bash
python3 tests/test_c_parsers.py     # generates its own synthetic main.pak
```

### 2. The launcher stays C, with no interpreter

`src/` must stay buildable as one C binary. Do not add Python, Node, or any other
runtime dependency to the launcher or to the package. Python may only *drive*
the tests in `tests/`.

CI enforces this: if `src/` mentions `python3`, the build fails.

### 3. Do not add runtime dependencies without a strong reason

The package deliberately relies on libraries that are already present on nearly
every Linux desktop (GTK 3, SDL2, libpng16, libopenmpt, zlib). A new dependency
needs a clear justification in discussion first, because the user pays for it:
one missing package means the game will not start.

### 4. The engine must not link `libjpeg` dynamically

That is exactly what made release 0.7.0 fail to open with `libjpeg.so.62`.
`build-deb.sh` carries a dependency whitelist and stops the build if it is
violated. Do not loosen that list without discussing it first.

## Workflow

```bash
git clone https://github.com/Katon17/pvz-native-linux-c.git
cd pvz-native-linux-c

sudo apt install build-essential pkg-config libgtk-3-dev zlib1g-dev
make -C src CFLAGS="-O2 -Werror"      # warnings are errors, must be clean

PVZ_NATIVE_NO_GUI=1 python3 tests/test_c_parsers.py
PVZ_NATIVE_NO_GUI=1 python3 tests/test_c_launcher.py
bash -n build-deb.sh && bash -n scripts/release.sh
```

If you change the engine patch, rebuild the engine too — see
[docs/BUILDING.md](docs/BUILDING.md) — and update `ENGINE_SHA256` in
`build-deb.sh` **in the same commit** as the new binary. Otherwise CI rejects the
package.

## Commit style

One concise subject line, Indonesian or English both fine, plus a body when it
helps. Examples that mirror this project's history:

```
launcher: read ISOs with lowercase filenames
engine: make the Cheats panel a modal dialog
fix: don't drop the key name when writing the registry
docs: explain GPL obligations in PROTECTION.id
```

Prefixes in use: `launcher:`, `engine:`, `packaging:`, `docs:`, `fix:`, `test:`,
`ci:`.

If your commit fixes a reported bug, describe the *symptom* in the body, not just
the cause. This project's history is useful precisely because each fix records
what the user actually saw.

## Checklist before opening a PR

- [ ] `make -C src CFLAGS="-O2 -Werror"` is clean, zero warnings.
- [ ] Both test scripts pass.
- [ ] `bash -n build-deb.sh && bash -n scripts/release.sh` clean.
- [ ] No game assets, binaries, or `*.o` files committed.
- [ ] `CHANGELOG.md` updated if behaviour or UI changed.
- [ ] If the engine changed, `patches/widescreen.patch` and `ENGINE_SHA256` were
      updated together.
- [ ] Both EN **and** ID documentation updated — never just one.

## Reporting bugs

Include:

1. Distro and version (`lsb_release -a`).
2. The output of `pvz-native --doctor`.
3. The latest log from `~/.local/share/pvz-native/logs/`.
4. What you expected vs what happened.
5. A screenshot for visual issues — but read the rule below.

**About screenshots:** only real gameplay captures are accepted. Never send
artwork, `main.pak` contents, or asset files. Accepted screenshots get an EA
disclaimer like the ones already in the README.

## On AI assistance

This project is open about AI assistance — read
[AUTHORS/ai-assistance.md](AUTHORS/ai-assistance.md). Using a model to prepare a
PR is fine. What matters: you ran the code, you understand what changed, and you
can stand behind it. Two regressions in the changelog (0.8.1, 0.8.2) came from
code that looked correct but was wrong about how the framework worked — both were
only caught because a human ran it.

## Contribution license

By sending a PR you agree that your contribution is licensed
**GPL-3.0-or-later**, same as the rest of the project. You keep the copyright on
what you wrote, and you will be credited.
