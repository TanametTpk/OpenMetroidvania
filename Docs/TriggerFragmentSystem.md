# Trigger Fragment System

`AFragmentTriggerVolume` runs an ordered list of configurable actions when a player-controlled pawn enters its box. The volume and every supplied fragment are native C++, so level designers can author event sequences entirely in the Details panel.

## Designer workflow

1. Place **Fragment Trigger Volume** in a level and resize its Trigger Box.
2. In **Trigger > Fragments**, add fragment instances in execution order.
3. Configure each fragment:
   - **Wait** pauses the list for its duration.
   - **Screen Fade** fades the triggering player's screen out to black or in from black.
   - **Play Dialogue** passes its file ID to the dialogue subsystem.
   - **Play Level Sequence** creates a runtime player for the selected Level Sequence asset.
4. Leave **Trigger Once** enabled for a one-shot volume, or disable it to allow a new run after the player exits and enters again.

Dialogue and Level Sequence fragments wait for natural completion by default. Disable **Wait for Completion** when following fragments should start immediately. A repeatable fire-and-forget Level Sequence fragment reuses its runtime player; triggering it during playback restarts the sequence instead of spawning another player.

Screen fades wait for their configured duration before advancing the list. **Fade Out** holds the screen black after it completes, so a later **Fade In** fragment can reveal the scene. A zero-duration fade changes the screen immediately. Enable **Fade Audio** when the master audio volume should follow the screen fade.

Invalid fragments and actions that cannot start are logged and skipped. A second overlap is ignored while the volume is already running. Waiting for an infinitely looping Level Sequence is invalid because it could never advance the list. The playback settings' **Auto Play** field is ignored because playback is controlled by the volume trigger.

## Adding a native fragment

1. Add the fragment's header and source under `TriggerSystem/Fragments`.
2. Derive a concrete `EditInlineNew` class from `UTriggerFragment` and implement `ExecuteFragment`.
3. Call `Succeed()` after completing the action, or `Fail(ErrorMessage)` if it cannot start or finish. Immediate commands may complete inside `ExecuteFragment`; latent commands may complete later.
4. Override `CancelFragment` to release timers and delegate bindings. Override `ShutdownFragment` for retained resources that also exist after a fire-and-forget execution.

The base class accepts only the first completion signal, clears execution context before notifying the volume, and makes instances reusable by repeatable volumes. New fragment types do not require changes to `AFragmentTriggerVolume`.
