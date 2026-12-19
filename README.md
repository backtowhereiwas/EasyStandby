# Easy Standby

![Easy Standby icon](Resources/Icon128.png)

Easy Standby is a quality-of-life mod for Satisfactory that toggles native machine standby directly from the world. Aim at a compatible machine and right-click to enter or resume standby without opening its configuration menu.

## Installation and controls

Install Easy Standby through [Satisfactory Mod Manager](https://smm.ficsit.app/) once its release is approved. This is a prerelease; choose `1.0.0-beta.1` explicitly in the version picker if needed.

The default binding is **Right Mouse Button (RMB)**. The prompt updates according to the machine's standby state. You can change the binding under the game's controls settings. If a key conflicts with a core game action, such as Build Mode or Resource Scanner, that action may take priority and the prompt may disappear. Use the default RMB or an unused key.

## Compatibility

- Tested: Windows/Steam single-player, Satisfactory 1.2.6 (CL 588266), Satisfactory Mod Loader 3.12.1.
- Windows/Epic: binaries compiled, gameplay untested.
- Multiplayer, dedicated servers and experimental game builds: not tested; outside the beta's supported scope.

## Building from source

1. Set up the matching Satisfactory mod development environment using the [Satisfactory Modding Documentation](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/index.html) and SML 3.12.1-compatible starter project.
2. Place the contents of this repository in the starter project's `Mods/GameFeatures/EasyStandby` directory. Keep the plugin directory and mod reference named `EasyStandby`.
3. Open `FactoryGame.uproject`. The Game Feature plugin is configured to activate automatically; the input mapping and Game Feature Data assets are in `Content/`.
4. Use Alpakit Dev to test locally. Use Alpakit Release with the Windows client target only to build a distributable `EasyStandby.zip` containing Steam and Epic binaries. Do not enable dedicated server targets for this beta.

The base game, Unreal Engine, SML starter project and game stubs are not included. No base-game art or font files are redistributed; the mod references the installed interaction font at runtime.

## Transparency

- AI assistance: ChatGPT assisted with C++ source code, technical development, documentation, listing text, changelog and generation of the original gear/pause icon. The mod was tested in-game by ZackBackZack. No generative AI is used at runtime.
- Network activity: Easy Standby itself does not contact any external services or transmit player data at runtime.

## Issues

Use this repository's Issues tab for reproducible bug reports. Include your game and SML versions, mod version, whether you are playing single-player, affected machine, keybinding, and steps to reproduce.

## Credits

Created by **ZackBackZack**. Satisfactory and its game assets belong to their respective owners.
