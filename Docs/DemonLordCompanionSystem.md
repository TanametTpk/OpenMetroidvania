# Demon Lord Companion System

This feature turns the forced-loss Demon Lord boss into an optional, persistent
companion. It deliberately does not spawn a follower actor. Pressing the assist
input creates one short-lived, timer-driven presentation actor, so normal play
adds no companion Tick cost.

## Player flow

1. The existing story encounter still ends in its forced loss.
2. `ADemonLordCompanionDirector` replaces the defeated pawn while the screen is
   black, unlocks the companion, and plays `after_demon_lord_defeat`.
3. Press `Q` or gamepad Left Shoulder to request an assist. A successful cast
   spends 20 heart only after a target and assist actor have both been accepted.
4. Gifts restore heart while the companion is Allied. The placed gift uses a
   replaceable `UStaticMeshComponent`; the generated cube is only a visible
   placeholder for the intended salmon-sushi mesh.
5. Reaching zero heart latches `RebellionPending`. Gifts cannot cancel it.
   Assist is disabled, but the fight waits until the player reaches a companion
   checkpoint.
6. At a checkpoint, the director fades to black, activates the rebellion arena,
   teleports the player, and starts a duel-mode boss encounter.
7. Winning restores 40 heart and increments the rebellion difficulty count.
   Losing sets the bond to `Lost`, permanently disabling this companion.
   Either outcome returns the player to the saved checkpoint transform.

## Architecture

The implementation uses a small enum state machine, a world facade, and Unreal
multicast delegates. State objects, behavior trees, and a Strategy hierarchy are
intentionally avoided because there are only four durable states and one assist
policy.

| Responsibility | Type |
| --- | --- |
| Durable bond, heart, rebellion count, SaveGame | `UDemonLordCompanionSubsystem` |
| World transitions, target selection, story handoff | `ADemonLordCompanionDirector` |
| Short-lived cube + Demon Lord + laser presentation | `ACompanionAssistActor` |
| Mesh-configurable heart item | `ACompanionGiftPickup` |
| Safe return point and rebellion trigger | `ACompanionCheckpoint` |
| Streamed arena registration and player spawn | `ACompanionRebellionArena` |
| Story/duel terminal behavior | `ASideScrollingBossEncounter` |
| Event-driven heart display | `USideScrollingCompanionHUDWidget` |

Durable states are:

```text
Locked -> Allied -> RebellionPending -> Allied
                                  \-> Lost
```

Transient fade, streaming, fighting, and return states belong to the director
and are never written into the SaveGame.

## Heart and assist rules

The defaults are public constants on `UDemonLordCompanionSubsystem`:

- Maximum heart: 100
- Assist cost: 20
- Rebellion-win heart: 40
- High tier: 67-100 heart, all loaded normal enemies
- Medium tier: 34-66 heart, nearest 3 normal enemies
- Low tier: 1-33 heart, nearest 1 normal enemy

Targets are ordered deterministically by distance and then actor name. Normal
enemies receive a lethal player-team hit. Boss actors must have both `Boss` and
`CompanionVulnerable`; they receive the configured 1 damage instead. Add
`CompanionImmune` to exclude a scripted actor.

No target, spawn failure, or a second request while an assist is active spends
heart. A final cast from any positive heart value is legal and clamps the result
to zero.

## Arena streaming

`MainLevel` contains `Companion_Rebellion_LevelInstance` at Z +20000. It uses
Level Instance `LevelStreaming` behavior, is non-spatial, and belongs to the
runtime `DL_CompanionRebellionArena` Data Layer. That layer starts Unloaded.

When rebellion becomes pending, the director requests `Loaded` to preload the
small level without beginning play. A checkpoint requests `Activated`; the
arena registers from `BeginPlay`, and only then does the director teleport the
player. The director restores the camera and pawn before requesting Unloaded.
There is no actor Tick or polling outside the short activation timer.

## Rebuilding the authored content

After compiling the Editor target and restarting Unreal, run this in the Unreal
Python console:

```python
import sys, unreal
script_dir = unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_content_dir() + "Python"
)
if script_dir not in sys.path:
    sys.path.append(script_dir)
import setup_companion_content
setup_companion_content.run()
```

`Content/Python/setup_companion_content.py` is idempotent. It uses stable actor
labels, adds only missing content, preserves existing compatible assets, and
stops rather than overwriting a conflicting actor, reference, or input binding.
Run it from a clean Python console session: Unreal cannot switch maps while a
separate console variable still holds a live actor or world from the open map.

## Designer customization

- Replace `GiftMesh` on `DemonLordCompanionGift_SalmonSushi`, or subclass
  `ACompanionGiftPickup`, and tune `HeartValue`, `GiftSource`, mesh transform,
  collection effects, and destroy delay.
- Replace or edit
  `/Game/OpenMetroidvania/Companion/AS_DemonLord_AssistCastLoop`, or override
  `AssistAnimation`, Demon Lord skeletal mesh, cube mesh, laser materials, and
  timings on an `ACompanionAssistActor` Blueprint.
- Move the director's `PostBossSpawn` arrow to tune the recruitment respawn.
- Move a checkpoint's `ReturnPoint` arrow to choose the exact return transform.
- Edit the source arena map at
  `/Game/OpenMetroidvania/Companion/Lvl_CompanionRebellionArena` without changing
  the transition code.

## Persistence and tests

Progress is saved synchronously in slot `OpenMetroidvania_Companion`, user 0,
whenever recruitment, heart, pending, or rebellion resolution changes. The
development-only `ResetProgressForDevelopment` function deletes that slot.

Run the project automation set headlessly with:

```powershell
UnrealEditor-Cmd.exe OpenMetroidvania.uproject -Unattended -NullRHI `
  -ExecCmds="Automation RunTests OpenMetroidvania" `
  -TestExit="Automation Test Queue Empty"
```
