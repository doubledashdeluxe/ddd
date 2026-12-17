# [![Double Dash Deluxe](data/logo.png)](https://mkdd.org/wiki/Double_Dash_Deluxe)

[Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) is an open-source (AGPLv3), cross-platform (GameCube, Wii, vWii, Dolphin Emulator) mod for MKDD aiming to provide a variety of features and improvements over the base game, including online gameplay.

It is currently in open beta. Backup your SD card and expect bugs!

## [Releases](https://github.com/doubledashdeluxe/ddd/releases)

## GC Loader on GameCube

1. Copy DDD's `boot.dol` into `/apps/ddd/` on the GC Loader SD card. Leave Swiss's `boot.iso` in place.
2. Put an unmodified, full-size Mario Kart: Double Dash!! ISO next to the DOL as `data.iso` for Swiss to mount, or put it in `/games` for DDD to find.
3. Launch `boot.dol` from Swiss. Set Swiss's **Apps Video Mode** to **480i** or **480p** for 60 Hz (480p requires compatible hardware). A 576-line PAL mode runs at 50 Hz; the DDD boot log reports the detected rate.

DDD can use the same card for `/ddd` content, logs, and saves with either launch path. An EXI SD adapter, if present, still takes priority for `/ddd` data. Use GC Loader HW2 firmware 1.0.1 or later; on HW1, firmware 2.0.0 or later is required for writes.

### Indigo Apps

[Indigo](https://github.com/spencernorton/indigo) hides `boot.dol` from its Apps menu. Run `python3 build.py -- ddd-indigo`, then copy `build/ddd-indigo` to the SD card as `/apps/ddd-indigo`. The folder contains `default.dol` and `opening.bnr`, so Indigo shows **Double Dash Deluxe** in **Home › Apps**. You can also launch `default.dol` from the file browser in Indigo or Swiss.

Keep the full-size MKDD ISO in `/games`, or put it beside `default.dol` as `data.iso` for Indigo to mount on GC Loader. For 60 Hz, select **480i** or **480p** in Indigo's **Apps Video Mode**. Update this side-by-side install by copying a newer build to the card; DDD's in-game updater targets `/apps/ddd`, not `/apps/ddd-indigo`.

## Building

You need:

- Python 3.11 or later
- Ninja
- cargo
- LLVM 23

The used compiler is [NXP 'CodeWarrior Special Edition' for MPC55xx/MPC56xx v2.10](https://www.nxp.com/lgfiles/devsuites/PowerPC/CW55xx_v2_10_SE.exe). You can run `tools/prepare.sh` which will extract the relevant files from the installer with 7-Zip, or do the same manually. To use the compiler on non-Windows platforms, a Wine installation is needed.

If you already have the compiler installed, you can find the relevant files in `C:\Program Files (x86)\Freescale\CW for MPC55xx and MPC56xx 2.10` and manually move them.

- `./license.dat` -> `tools/cw/license.dat`
- `./bin/lmgr11.dll` -> `tools/cw/lmgr11.dll`
- `./PowerPC_EABI_Tools/Command_Line_Tools/mwcceppc.exe` -> `tools/cw/mwcceppc.exe`

You can then simply run `build.py` to build the project. The `build/ddd` directory will contain the generated binary.

## Running tests

You can launch `build/tests` to run all tests.

## Formatting

```bash
format.py # C++
cargo fmt # Rust
```

## Contributing

AI-generated contributions are not accepted.

If you are working on something, please comment on the relevant issue or open a new one if necessary.

C++ is preferred over C and assembly for new code running on console. This does not apply to dependencies.

## Docs

- [Design](docs/design.md)

## Links and resources

- [Discord guild](https://discord.gg/3wQxMKG3mp)
- Ghidra project: ask stebler on Discord for access
- [MKDD decompilation](https://github.com/doldecomp/mkdd)
- [MKDD Wiki](https://mkdd.org/wiki/Main_Page)

## [Licensing](NOTICE.md)

## Credits

Double Dash Deluxe is based on [MKW-SP](https://github.com/mkw-sp/mkw-sp), see the list of contributors [here](https://github.com/mkw-sp/mkw-sp/graphs/contributors).
