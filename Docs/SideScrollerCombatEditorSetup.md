# Side Scroller Combat Editor Setup

The C++ combat layer is independent from `Variant_Combat`. Complete these asset assignments after rebuilding the project and reopening Unreal Editor.

## 1. Create Side Scroller combat folders

Under `/Game/Variant_SideScrolling`, create:

- `Combat/Animations`
- `Combat/Blueprints`
- `Combat/Blueprints/AI`
- `Combat/Input/Actions`
- `Combat/UI`
- `Combat/VFX`

Do not place dependencies on assets under `/Game/Variant_Combat`.

## 2. Create combat input

1. Create Boolean Input Actions:
   - `IA_SideScrollingComboAttack`
   - `IA_SideScrollingChargedAttack`
2. Open `/Game/Variant_SideScrolling/Input/IMC_SideScroller`.
3. Add mappings:
   - Combo: `Left Mouse Button`
   - Combo: `Gamepad Right Shoulder`
   - Charged: `Right Mouse Button`
   - Charged: `Gamepad Right Trigger`
4. Open `BP_SideScrollingCharacter`.
5. In Class Defaults, assign the new actions to `Combo Attack Action` and `Charged Attack Action`.

## 3. Create independent attack montages

Create the assets below from the shared mannequin sequences under `/Game/Characters/Mannequins/Anims/Unarmed/Attack`; do not duplicate or reference the Combat variant montages.

### `AM_SideScrollingComboAttack`

1. Use `MM_Attack_01`, `MM_Attack_02`, and `MM_Attack_03` in one montage.
2. Use slot `DefaultSlot`.
3. Create sections named exactly:
   - `Melee01`
   - `Melee02`
   - `Melee03`
4. Near each strike's contact frame, add `Combat Attack Trace`.
5. Set each trace notify's attack bone to the striking hand or foot:
   - Attack 1: `hand_r`
   - Attack 2: use the visibly striking hand
   - Attack 3: use the visibly striking hand or `foot_r`
6. Near the end of the first and second sections, add `Combat Combo Window`.
7. Set the section associations so each section ends unless `UMeleeCombatComponent` explicitly jumps to the next section.

### `AM_SideScrollingChargedAttack`

1. Use `MM_ChargedAttack`.
2. Use slot `DefaultSlot`.
3. Create sections named exactly:
   - `Charge`
   - `Attack`
4. Make `Charge` loop back to itself.
5. Near the end of the charge loop, add `Combat Charge Loop`.
6. At the attack contact frame, add `Combat Attack Trace` with bone `hand_r`.
7. Ensure `Attack` exits the montage normally.

Open `BP_SideScrollingCharacter`, select the inherited `MeleeCombat` component, and assign both montages. Keep combo section names `Melee01`, `Melee02`, `Melee03`, charge loop `Charge`, and charged release `Attack`.

## 4. Update the Side Scroller HUD

1. Open `/Game/Variant_SideScrolling/UI/UI_SideScrolling`.
2. Add a player health Progress Bar.
3. Implement `Update Health`:
   - Divide `Current Health` by `Max Health`, guarding against zero.
   - Set the Progress Bar percentage.
4. Implement `Set Pickups Visible` by toggling only the pickup counter container.
5. Leave the health container visible from startup.

## 5. Create the enemy health bar

1. Create `UI_SideScrollingEnemyHealthBar` in `Combat/UI`.
2. Set its parent class to `CombatHealthBarWidget`.
3. Add a Progress Bar.
4. Implement `Set Health Percent` and apply the supplied percentage to the bar.

## 6. Create the Side Scroller combat enemy

1. Create `BP_SideScrollingCombatEnemy` in `Combat/Blueprints/AI`.
2. Set its parent class to `SideScrollingCombatEnemy`.
3. Configure its mesh and Anim Class to match the Side Scroller mannequin setup.
4. On the inherited `LifeBar` component, set Widget Class to `UI_SideScrollingEnemyHealthBar`.
5. On the inherited `MeleeCombat` component:
   - Assign `AM_SideScrollingComboAttack`.
   - Set damage to `1`.
   - Set trace distance/radius for the enemy's visible reach.
6. Confirm the inherited Health component has max health `3` and team `Enemy`.
7. Optionally implement `On Combat Damaged` and `On Combat Death` for Niagara, sound, and camera feedback.

## 7. Create the enemy StateTree

1. Duplicate `BP_SideScrollingAIController` into `Combat/Blueprints/AI` as `BP_SideScrollingCombatAIController`.
2. Create `ST_SideScrollingCombatEnemy`.
3. Use the existing `Get Player` task to output the closest valid player.
4. Configure a repeating selection:
   - If `Target Is In Combat Range` is false, run the built-in Move To task toward the target.
   - If it is true, run `Side Scroller Melee Attack`.
   - After a completed attack, wait approximately `0.75` seconds before selecting again.
5. Bind the condition Character to the controlled enemy and Target to the `Get Player` output.
6. Bind the attack task Character and Target the same way.
7. Assign the StateTree to the controller's StateTree component.
8. Assign `BP_SideScrollingCombatAIController` as the enemy Blueprint's AI Controller Class.

## 8. Add the enemy to the level

1. Open `/Game/Variant_SideScrolling/Lvl_SideScrolling`.
2. Ensure a Nav Mesh Bounds Volume covers the walkable combat section, including a narrow band around the Side Scroller plane.
3. Place `BP_SideScrollingCombatEnemy` on the constrained plane.
4. Press `P` to confirm the intended chase path is green.

## 9. Verify in PIE

1. Combo input advances through all three attacks only when subsequent presses reach the combo windows.
2. Holding charged attack loops `Charge`; release jumps to `Attack`.
3. The character can move and jump while attacking but does not visually reverse until the montage ends.
4. Player attacks reduce enemy health once per trace and never damage the player.
5. Enemy attacks reduce player health and never damage enemies.
6. Player death ragdolls for three seconds and respawns at a PlayerStart with full health and a rebound HUD.
7. Enemy death hides its health bar, stops AI, ragdolls, and removes the actor after five seconds.
8. Wall jump, double jump, coyote time, platform drop, interaction, pickup, and camera behavior still work.
