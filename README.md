# OpenMetroidvania

An open-source Unreal Engine 5.8 project for learning from and extending a side-scrolling Metroidvania foundation.

The project includes C++ and Unreal assets for side-scrolling movement, combat, enemies and bosses, dialogue, reusable trigger fragments, and a companion system.

## Requirements

- Unreal Engine 5.8
- Visual Studio 2022 with the **Game development with C++** workload on Windows

## Getting started

1. Clone this repository.
2. Right-click `OpenMetroidvania.uproject` and select **Generate Visual Studio project files**.
3. Open the generated solution and build the `OpenMetroidvaniaEditor` target.
4. Open `OpenMetroidvania.uproject` in Unreal Editor.

Generated Unreal folders such as `Binaries`, `Intermediate`, `Saved`, and `DerivedDataCache` are intentionally excluded. Unreal will recreate them locally.

## Documentation

- [Demon Lord companion system](Docs/DemonLordCompanionSystem.md)
- [Dialogue system](Docs/DialogueSystem.md)
- [Side-scroller combat editor setup](Docs/SideScrollerCombatEditorSetup.md)
- [Trigger fragment system](Docs/TriggerFragmentSystem.md)

## Repository notes

- Git LFS is not required for the current repository: all tracked files are below GitHub's regular 100 MiB per-file limit.
- The local `Plugins/VibeUE` checkout is a development tool and is not required by the project, so it is excluded from this repository.
- Before distributing a derived project, review the licenses and redistribution terms of any third-party or Unreal Engine sample assets you retain. The repository's MIT License applies to original project code and content except where another license applies.

## License

Released under the [MIT License](LICENSE), except for third-party assets governed by their respective licenses.
