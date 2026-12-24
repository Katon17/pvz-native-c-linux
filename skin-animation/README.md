# Skin Animation 0.9.3 — source and scope

This directory records the separate skin-enabled candidate; it does not change
the main launcher's `VERSION` or make its normal CI/release scripts build the
skin edition. Do not tag the standard workflow as a skin release: it produces a
different, skin-free package. These files do not constitute a complete automated
reproducible build recipe for the DEB and AppImage.

- `engine-lab8-source.tar.gz` contains the lab8 engine and associated source,
  tests, notices and historical patches. It does **not** contain the game or
  PVZ2PAK skin assets.
- `bundled-default9.patch` applies to that engine and enables the skin by
  default only when no saved preference exists. A previous OFF remains OFF.
- `pvz-skin-bundled-preview` is the latest separate-profile launcher, including
  the display name change. The tests exercise its isolated first-run behavior.
- `options-layout8-experimental.patch` records the lab8 layout change for
  reference; it is already applied in the engine source archive.

The prepared personal-use DEB and AppImage contain transformed PVZ2PAK skin
assets by JiangNanGame, but not the original game. The pack and the built
packages are **not** included in this repository. PVZ2PAK uses the Changjiang
River License, not this project's GPL; its conditions include non-profit use
and restrictions on separating parts. Check the applicable rights and original
license and notices before redistribution; no brand rights are granted by that
license. <https://github.com/jiangnangame/PVZ2PAK>

Tested: selected engine/widget and launcher checks plus user-reported gameplay
in Mint. Not tested: complete gameplay, all levels, and every Linux distribution.
