# [![Double Dash Deluxe](data/logo.png)](https://mkdd.org/wiki/Double_Dash_Deluxe)

[Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) is an open-source (AGPLv3), cross-platform (GameCube, Wii, vWii, Dolphin Emulator) mod for MKDD aiming to provide a variety of features and improvements over the base game, including online gameplay.

It is currently in open beta. Backup your SD card and expect bugs!

## [Releases](https://github.com/doubledashdeluxe/ddd/releases)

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
