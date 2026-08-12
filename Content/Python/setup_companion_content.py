"""Idempotent editor setup for the Demon Lord companion content.

Run this only after the OpenMetroidvania C++ module containing the companion
classes has compiled and the editor has restarted.  From Unreal's Python
console:

    import setup_companion_content
    setup_companion_content.run()

Run it from a clean Python console session. Unreal cannot switch editor maps
while any separate console variable still holds an Actor or UWorld from the
currently open map.

The script never deletes assets or actors.  Stable actor labels are used to
recognise objects created by an earlier run.  A conflicting asset, actor, or
reference aborts the affected run instead of repurposing user content.

UE 5.8 API notes used here:
  * VibeUE's InputService provides idempotent Enhanced Input inspection and mapping.
  * UDataLayerEditorSubsystem.CreateDataLayerInstance takes
    FDataLayerCreationParameters; SetDataLayerInitialRuntimeState and
    AddActorToDataLayer are also callable.
  * ULevelEditorSubsystem.NewLevel/LoadLevel/SaveAllDirtyLevels and
    UEditorActorSubsystem.SpawnActorFromClass are the current subsystem APIs.
  * ALevelInstance's WorldAsset and DesiredRuntimeBehavior are reflected editor
    properties.  Setting them through set_editor_property invokes editor
    property-change handling, just like editing them in Details.
"""

import unreal


# Asset paths -----------------------------------------------------------------

INPUT_ACTION_PATH = "/Game/Variant_SideScrolling/Input/Actions/IA_CompanionAssist"
INPUT_CONTEXT_PATH = "/Game/Variant_SideScrolling/Input/IMC_SideScroller"

SOURCE_ANIMATION_PATH = "/Game/OpenMetroidvania/squat"
ASSIST_ANIMATION_PATH = (
    "/Game/OpenMetroidvania/Companion/AS_DemonLord_AssistCastLoop"
)

DATA_LAYER_PATH = (
    "/Game/OpenMetroidvania/Companion/DL_CompanionRebellionArena"
)
ARENA_MAP_PATH = (
    "/Game/OpenMetroidvania/Companion/Lvl_CompanionRebellionArena"
)
MAIN_MAP_PATH = "/Game/OpenMetroidvania/MainLevel"
PRESENTATION_BLUEPRINT_PATH = (
    "/Game/OpenMetroidvania/Boss/BP_DemonLordBossPresentation"
)

CUBE_MESH_PATH = "/Engine/BasicShapes/Cube.Cube"


# Placement values are deliberately gathered here so a designer can tune the
# generated layout without changing the setup logic.
ARENA_LEVEL_INSTANCE_LOCATION = unreal.Vector(0.0, 1000.0, 20000.0)
DIRECTOR_LOCATION = unreal.Vector(20750.0, 1000.0, 920.0)
CHECKPOINT_LOCATION = unreal.Vector(21000.0, 1000.0, 920.0)
GIFT_LOCATION = unreal.Vector(21250.0, 1000.0, 1020.0)
STORY_BOSS_EXPECTED_LOCATION = unreal.Vector(19750.0, 1000.0, 970.0)


# Stable labels.  The script only reuses an existing actor when both its label
# and class match.
LABEL_ARENA_FLOOR = "Companion_Rebellion_Floor"
LABEL_ARENA_WALL_LEFT = "Companion_Rebellion_Wall_Left"
LABEL_ARENA_WALL_RIGHT = "Companion_Rebellion_Wall_Right"
LABEL_ARENA_ROOT = "Companion_Rebellion_Arena"
LABEL_ARENA_BOSS = "Companion_Rebellion_Boss"
LABEL_ARENA_PRESENTATION = "Companion_Rebellion_Presentation"
LABEL_ARENA_KEY_LIGHT = "Companion_Rebellion_KeyLight"

LABEL_LEVEL_INSTANCE = "Companion_Rebellion_LevelInstance"
LABEL_DIRECTOR = "DemonLordCompanionDirector"
LABEL_CHECKPOINT = "DemonLordCompanionCheckpoint"
LABEL_GIFT = "DemonLordCompanionGift_SalmonSushi"


class CompanionSetupError(RuntimeError):
    """A safe, actionable setup failure."""


def _log(message):
    unreal.log("[CompanionSetup] {}".format(message))


def _warn(message):
    unreal.log_warning("[CompanionSetup] {}".format(message))


def _error(message):
    unreal.log_error("[CompanionSetup] {}".format(message))


def _stage(name, function):
    _log("--- {} ---".format(name))
    result = function()
    _log("OK: {}".format(name))
    return result


def _require_asset(path, description):
    asset = unreal.load_asset(path)
    if asset is None:
        raise CompanionSetupError(
            "Missing {} at {}. No level changes were made by this stage."
            .format(description, path)
        )
    return asset


def _save_asset(path):
    # save_asset is stable across the UE 5.x editor scripting API.  Passing
    # only_if_is_dirty=False also saves a just-created package reliably.
    if not unreal.EditorAssetLibrary.save_asset(path, False):
        raise CompanionSetupError("Could not save asset {}".format(path))


def _ensure_directory(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        if not unreal.EditorAssetLibrary.make_directory(path):
            raise CompanionSetupError("Could not create content folder {}".format(path))


def _ensure_input_action():
    existing = unreal.load_asset(INPUT_ACTION_PATH)
    if existing is not None:
        if not isinstance(existing, unreal.InputAction):
            raise CompanionSetupError(
                "{} exists but is not an InputAction; leaving it untouched."
                .format(INPUT_ACTION_PATH)
            )
        _log("Input action already exists; preserving it.")
        return existing

    _ensure_directory("/Game/Variant_SideScrolling/Input/Actions")
    factory_class = getattr(unreal, "InputAction_Factory", None)
    if factory_class is None:
        raise CompanionSetupError(
            "InputAction_Factory is unavailable. Ensure Enhanced Input editor support is loaded."
        )

    action = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "IA_CompanionAssist",
        "/Game/Variant_SideScrolling/Input/Actions",
        unreal.InputAction,
        factory_class(),
    )
    if action is None:
        raise CompanionSetupError("Failed to create {}".format(INPUT_ACTION_PATH))

    # Digital/Boolean is the intended Started-trigger action.  This is applied
    # only when the action is first created, never over an existing user asset.
    value_type = getattr(unreal, "InputActionValueType", None)
    if value_type is not None and hasattr(value_type, "BOOLEAN"):
        action.set_editor_property("value_type", value_type.BOOLEAN)
    _save_asset(INPUT_ACTION_PATH)
    return action


def _ensure_input_mappings(_action):
    context = _require_asset(INPUT_CONTEXT_PATH, "side-scroller input mapping context")
    if not isinstance(context, unreal.InputMappingContext):
        raise CompanionSetupError(
            "{} is not an InputMappingContext; leaving it untouched."
            .format(INPUT_CONTEXT_PATH)
        )

    wanted_keys = ("Q", "Gamepad_LeftShoulder")
    changed = False
    action_package = INPUT_ACTION_PATH.split(".", 1)[0]
    mappings = list(unreal.InputService.get_mappings(INPUT_CONTEXT_PATH))

    # Preflight every requested key before mutating the context so a conflict
    # on the second binding cannot leave the first binding partially applied.
    for key_name in wanted_keys:
        conflicting_actions = sorted({
            str(mapping.action_path).split(".", 1)[0]
            for mapping in mappings
            if str(mapping.key_name) == key_name
            and str(mapping.action_path).split(".", 1)[0] != action_package
        })
        if conflicting_actions:
            raise CompanionSetupError(
                "Input key {} is already mapped to {} in {}. Choose the companion binding "
                "manually; the script will not create an input conflict."
                .format(key_name, ", ".join(conflicting_actions), INPUT_CONTEXT_PATH)
            )

    for key_name in wanted_keys:
        already_mapped = any(
            str(mapping.action_path).split(".", 1)[0] == action_package
            and str(mapping.key_name) == key_name
            for mapping in mappings
        )
        if already_mapped:
            _log("Mapping already present: {}".format(key_name))
            continue
        if not unreal.InputService.add_key_mapping(
            INPUT_CONTEXT_PATH, INPUT_ACTION_PATH, key_name
        ):
            raise CompanionSetupError(
                "Could not add companion mapping {}".format(key_name)
            )
        changed = True
        _log("Added mapping: {}".format(key_name))

    if changed:
        _save_asset(INPUT_CONTEXT_PATH)
    return context


def _ensure_assist_animation():
    existing = unreal.load_asset(ASSIST_ANIMATION_PATH)
    if existing is not None:
        if not isinstance(existing, unreal.AnimationAsset):
            raise CompanionSetupError(
                "{} exists but is not an AnimationAsset; leaving it untouched."
                .format(ASSIST_ANIMATION_PATH)
            )
        _log("Assist animation already exists; preserving it.")
        return existing

    _require_asset(SOURCE_ANIMATION_PATH, "source squat animation")
    _ensure_directory("/Game/OpenMetroidvania/Companion")
    duplicated = unreal.EditorAssetLibrary.duplicate_asset(
        SOURCE_ANIMATION_PATH, ASSIST_ANIMATION_PATH
    )
    if duplicated is None:
        raise CompanionSetupError(
            "Failed to duplicate {} to {}"
            .format(SOURCE_ANIMATION_PATH, ASSIST_ANIMATION_PATH)
        )
    _save_asset(ASSIST_ANIMATION_PATH)
    return duplicated


def _ensure_runtime_data_layer_asset():
    existing = unreal.load_asset(DATA_LAYER_PATH)
    if existing is not None:
        if not isinstance(existing, unreal.DataLayerAsset):
            raise CompanionSetupError(
                "{} exists but is not a DataLayerAsset; leaving it untouched."
                .format(DATA_LAYER_PATH)
            )
        if not existing.is_runtime():
            raise CompanionSetupError(
                "{} already exists but is not Runtime. Change it manually or choose another path; "
                "the script will not overwrite the existing asset."
                .format(DATA_LAYER_PATH)
            )
        _log("Runtime Data Layer asset already exists; preserving it.")
        return existing

    factory_class = getattr(unreal, "DataLayerFactory", None)
    if factory_class is None:
        raise CompanionSetupError(
            "DataLayerFactory is unavailable. Ensure the Data Layer Editor module is loaded."
        )

    _ensure_directory("/Game/OpenMetroidvania/Companion")
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "DL_CompanionRebellionArena",
        "/Game/OpenMetroidvania/Companion",
        unreal.DataLayerAsset,
        factory_class(),
    )
    if asset is None:
        raise CompanionSetupError("Failed to create {}".format(DATA_LAYER_PATH))

    data_layer_type = getattr(unreal, "DataLayerType", None)
    if data_layer_type is None or not hasattr(data_layer_type, "RUNTIME"):
        raise CompanionSetupError("DataLayerType.RUNTIME is unavailable in this editor build.")
    asset.set_editor_property("data_layer_type", data_layer_type.RUNTIME)
    _save_asset(DATA_LAYER_PATH)
    if not asset.is_runtime():
        raise CompanionSetupError("Created Data Layer did not retain Runtime type.")
    return asset


def _native_classes():
    names = (
        "CompanionRebellionArena",
        "SideScrollingBossEncounter",
        "DemonLordCompanionDirector",
        "CompanionCheckpoint",
        "CompanionGiftPickup",
    )
    classes = {}
    missing = []
    for name in names:
        actor_class = getattr(unreal, name, None)
        if actor_class is None:
            missing.append(name)
        else:
            classes[name] = actor_class
    if missing:
        raise CompanionSetupError(
            "Companion C++ classes are not loaded: {}. Compile the Editor target and restart Unreal."
            .format(", ".join(missing))
        )
    return classes


def _get_actor_label(actor):
    try:
        return actor.get_actor_label()
    except Exception:
        return str(actor.get_name())


def _is_expected_actor_class(actor, expected_class):
    try:
        # Native reflected Python classes are regular Python types.
        return isinstance(actor, expected_class)
    except TypeError:
        # BlueprintGeneratedClass objects are UClass instances instead.
        return actor.get_class() == expected_class


def _find_actor_by_label(actor_subsystem, label):
    for actor in actor_subsystem.get_all_level_actors():
        if _get_actor_label(actor) == label:
            return actor
    return None


def _ensure_actor(actor_subsystem, actor_class, label, location, rotation=None):
    existing = _find_actor_by_label(actor_subsystem, label)
    if existing is not None:
        if not _is_expected_actor_class(existing, actor_class):
            raise CompanionSetupError(
                "Actor label '{}' is already used by {}. It was left untouched."
                .format(label, existing.get_class().get_name())
            )
        _log("Actor already exists: {}".format(label))
        return existing, False

    if rotation is None:
        rotation = unreal.Rotator(0.0, 0.0, 0.0)
    actor = actor_subsystem.spawn_actor_from_class(actor_class, location, rotation, False)
    if actor is None:
        raise CompanionSetupError("Failed to spawn actor '{}'".format(label))
    actor.set_actor_label(label, True)
    _log("Created actor: {}".format(label))
    return actor, True


def _try_set_folder(actor, folder):
    try:
        actor.set_folder_path(unreal.Name(folder))
    except Exception:
        # Folder organisation is cosmetic and must never fail content setup.
        pass


def _ensure_reference(owner, property_name, desired, description):
    current = owner.get_editor_property(property_name)
    if current == desired:
        return
    if current is not None:
        raise CompanionSetupError(
            "{} already has a different {} reference. It was left untouched."
            .format(_get_actor_label(owner), description)
        )
    owner.modify()
    owner.set_editor_property(property_name, desired)


def _soft_reference_matches(reference, asset):
    """Compare a reflected TSoftObjectPtr with either a loaded object or path."""
    if reference is None or asset is None:
        return reference is None and asset is None
    if reference == asset:
        return True
    try:
        if reference.get() == asset:
            return True
    except Exception:
        pass
    try:
        asset_package = asset.get_path_name().split(".", 1)[0]
    except Exception:
        asset_package = str(asset).split(".", 1)[0]
    return asset_package in str(reference)


def _configure_static_cube(actor, cube_mesh, scale):
    component = actor.get_editor_property("static_mesh_component")
    if component.get_editor_property("static_mesh") is not None:
        return
    component.set_static_mesh(cube_mesh)
    actor.set_actor_scale3d(scale)
    try:
        actor.set_mobility(unreal.ComponentMobility.STATIC)
    except Exception:
        pass


def _load_presentation_class():
    blueprint = _require_asset(
        PRESENTATION_BLUEPRINT_PATH, "Demon Lord presentation Blueprint"
    )
    try:
        generated_class = blueprint.generated_class()
    except Exception:
        generated_class = unreal.load_object(
            None,
            "{}.{}_C".format(
                PRESENTATION_BLUEPRINT_PATH,
                PRESENTATION_BLUEPRINT_PATH.rsplit("/", 1)[-1],
            ),
        )
    if generated_class is None:
        raise CompanionSetupError(
            "Could not resolve generated class for {}".format(PRESENTATION_BLUEPRINT_PATH)
        )
    return generated_class


def _save_current_level(level_subsystem):
    if not level_subsystem.save_current_level():
        raise CompanionSetupError("Failed to save the current level.")
    if not level_subsystem.save_all_dirty_levels():
        raise CompanionSetupError("Failed to save one or more dirty level packages.")


def _load_level_or_raise(level_subsystem, path):
    if not level_subsystem.load_level(path):
        raise CompanionSetupError("Could not load level {}".format(path))


def _ensure_arena_map(classes, level_subsystem, actor_subsystem):
    _ensure_directory("/Game/OpenMetroidvania/Companion")
    if unreal.EditorAssetLibrary.does_asset_exist(ARENA_MAP_PATH):
        _load_level_or_raise(level_subsystem, ARENA_MAP_PATH)
        _log("Arena map already exists; ensuring only missing labelled actors.")
    else:
        if not level_subsystem.new_level(ARENA_MAP_PATH, False):
            raise CompanionSetupError("Failed to create arena map {}".format(ARENA_MAP_PATH))
        _log("Created compact arena map.")

    cube_mesh = _require_asset(CUBE_MESH_PATH, "Engine cube mesh")
    presentation_class = _load_presentation_class()

    floor, _ = _ensure_actor(
        actor_subsystem,
        unreal.StaticMeshActor,
        LABEL_ARENA_FLOOR,
        unreal.Vector(0.0, 0.0, -50.0),
    )
    _configure_static_cube(floor, cube_mesh, unreal.Vector(40.0, 8.0, 1.0))

    wall_left, _ = _ensure_actor(
        actor_subsystem,
        unreal.StaticMeshActor,
        LABEL_ARENA_WALL_LEFT,
        unreal.Vector(-1950.0, 0.0, 550.0),
    )
    _configure_static_cube(wall_left, cube_mesh, unreal.Vector(1.0, 8.0, 12.0))

    wall_right, _ = _ensure_actor(
        actor_subsystem,
        unreal.StaticMeshActor,
        LABEL_ARENA_WALL_RIGHT,
        unreal.Vector(1950.0, 0.0, 550.0),
    )
    _configure_static_cube(wall_right, cube_mesh, unreal.Vector(1.0, 8.0, 12.0))

    arena, _ = _ensure_actor(
        actor_subsystem,
        classes["CompanionRebellionArena"],
        LABEL_ARENA_ROOT,
        unreal.Vector(0.0, 0.0, 0.0),
    )
    boss, boss_created = _ensure_actor(
        actor_subsystem,
        classes["SideScrollingBossEncounter"],
        LABEL_ARENA_BOSS,
        unreal.Vector(0.0, 0.0, 50.0),
    )
    presentation, _ = _ensure_actor(
        actor_subsystem,
        presentation_class,
        LABEL_ARENA_PRESENTATION,
        unreal.Vector(1710.0, 0.0, 50.0),
    )
    key_light, light_created = _ensure_actor(
        actor_subsystem,
        unreal.PointLight,
        LABEL_ARENA_KEY_LIGHT,
        unreal.Vector(0.0, -250.0, 900.0),
    )
    if light_created:
        light_component = key_light.get_editor_property("point_light_component")
        light_component.set_editor_property("intensity", 7500.0)
        light_component.set_editor_property("attenuation_radius", 5000.0)
        light_component.set_editor_property(
            "light_color", unreal.Color(150, 95, 255, 255)
        )

    for actor in (floor, wall_left, wall_right, arena, boss, presentation, key_light):
        _try_set_folder(actor, "Companion/RebellionArena")
        # Explicitly preserve non-spatial loading on every embedded actor. The
        # LevelInstance setting propagates during cook, while this instance
        # value also makes editor PIE behave identically before a cook.
        actor.set_editor_property("is_spatially_loaded", False)

    _ensure_reference(arena, "boss_encounter", boss, "Boss Encounter")
    _ensure_reference(boss, "presentation_actor", presentation, "Presentation Actor")

    encounter_mode = getattr(unreal, "SideScrollingBossEncounterMode", None)
    if boss_created and encounter_mode is not None and hasattr(encounter_mode, "REBELLION_DUEL"):
        boss.set_editor_property("encounter_mode", encounter_mode.REBELLION_DUEL)
        boss.set_editor_property("rebellion_difficulty_tier", 1)

    _save_current_level(level_subsystem)
    # Do not return or otherwise retain the live editor UWorld. Holding a
    # Python reference to the arena while LoadLevel switches back to MainLevel
    # prevents Unreal's world cleanup and triggers a World Memory Leaks assert.
    return None


def _ensure_data_layer_instance(data_layer_asset):
    subsystem_class = getattr(unreal, "DataLayerEditorSubsystem", None)
    if subsystem_class is None:
        raise CompanionSetupError("DataLayerEditorSubsystem is unavailable.")
    subsystem = unreal.get_editor_subsystem(subsystem_class)
    if subsystem is None:
        raise CompanionSetupError("Could not acquire DataLayerEditorSubsystem.")

    instances = list(subsystem.get_data_layer_instances([data_layer_asset]))
    if len(instances) > 1:
        raise CompanionSetupError(
            "More than one Data Layer instance references {}. Resolve the duplicate manually."
            .format(DATA_LAYER_PATH)
        )
    if instances:
        instance = instances[0]
        _log("Runtime Data Layer instance already exists.")
    else:
        parameters = unreal.DataLayerCreationParameters()
        parameters.set_editor_property("data_layer_asset", data_layer_asset)
        parameters.set_editor_property("is_private", False)
        instance = subsystem.create_data_layer_instance(parameters)
        if instance is None:
            raise CompanionSetupError(
                "Could not create a Data Layer instance in MainLevel. MainLevel must be a "
                "World Partition map; the script will not convert it automatically."
            )
        _log("Created Runtime Data Layer instance in MainLevel.")

    runtime_state = getattr(unreal, "DataLayerRuntimeState", None)
    if runtime_state is None or not hasattr(runtime_state, "UNLOADED"):
        raise CompanionSetupError("DataLayerRuntimeState.UNLOADED is unavailable.")
    subsystem.set_data_layer_initial_runtime_state(instance, runtime_state.UNLOADED)
    return subsystem, instance


def _find_story_boss(actor_subsystem, boss_class):
    candidates = []
    mode_enum = getattr(unreal, "SideScrollingBossEncounterMode", None)
    story_mode = getattr(mode_enum, "STORY_FORCED_LOSS", None) if mode_enum else None

    for actor in actor_subsystem.get_all_level_actors():
        if not _is_expected_actor_class(actor, boss_class):
            continue
        if _get_actor_label(actor) == LABEL_ARENA_BOSS:
            continue
        if story_mode is not None:
            try:
                if actor.get_editor_property("encounter_mode") != story_mode:
                    continue
            except Exception:
                pass
        candidates.append(actor)

    if not candidates:
        raise CompanionSetupError(
            "No StoryForcedLoss SideScrollingBossEncounter was found in MainLevel."
        )
    if len(candidates) > 1:
        # The known shipped encounter is near this anchor.  This deterministic
        # choice avoids relying on user-editable actor labels.
        candidates.sort(
            key=lambda actor: (
                actor.get_actor_location() - STORY_BOSS_EXPECTED_LOCATION
            ).length()
        )
        nearest_distance = (
            candidates[0].get_actor_location() - STORY_BOSS_EXPECTED_LOCATION
        ).length()
        if nearest_distance > 1500.0:
            raise CompanionSetupError(
                "Multiple story boss candidates exist and none is near the expected shipped location. "
                "Wire StoryBossEncounter manually instead of guessing."
            )
        _warn(
            "Multiple story encounters found; using nearest shipped encounter '{}' (distance {:.0f} cm)."
            .format(_get_actor_label(candidates[0]), nearest_distance)
        )
    return candidates[0]


def _ensure_level_instance(actor_subsystem, arena_world, data_layer_subsystem, data_layer_instance):
    level_instance, created = _ensure_actor(
        actor_subsystem,
        unreal.LevelInstance,
        LABEL_LEVEL_INSTANCE,
        ARENA_LEVEL_INSTANCE_LOCATION,
    )

    current_world_asset = level_instance.get_editor_property("world_asset")
    if current_world_asset is not None and not _soft_reference_matches(
        current_world_asset, arena_world
    ):
        raise CompanionSetupError(
            "{} references another map and was left untouched."
            .format(LABEL_LEVEL_INSTANCE)
        )

    level_instance.modify()
    if not level_instance.set_world_asset(arena_world):
        raise CompanionSetupError(
            "Could not assign {} to the arena LevelInstance."
            .format(ARENA_MAP_PATH)
        )

    behavior_enum = getattr(unreal, "LevelInstanceRuntimeBehavior", None)
    if behavior_enum is None or not hasattr(behavior_enum, "LEVEL_STREAMING"):
        raise CompanionSetupError("LevelInstanceRuntimeBehavior.LEVEL_STREAMING is unavailable.")
    level_instance.set_editor_property(
        "desired_runtime_behavior", behavior_enum.LEVEL_STREAMING
    )
    level_instance.set_editor_property("is_spatially_loaded", False)
    if created:
        level_instance.set_actor_location(ARENA_LEVEL_INSTANCE_LOCATION, False, False)

    try:
        assigned_assets = list(level_instance.get_editor_property("data_layer_assets"))
    except Exception:
        assigned_assets = []
    desired_asset = data_layer_instance.get_asset()
    already_assigned = any(
        _soft_reference_matches(asset, desired_asset) for asset in assigned_assets
    )
    if not already_assigned:
        if not data_layer_subsystem.add_actor_to_data_layer(
            level_instance, data_layer_instance
        ):
            # AddActorToDataLayer returns false both for an invalid actor and an
            # existing membership. Recheck the reflected asset list before fail.
            refreshed = list(level_instance.get_editor_property("data_layer_assets"))
            if not any(
                _soft_reference_matches(asset, desired_asset) for asset in refreshed
            ):
                raise CompanionSetupError(
                    "Could not assign the arena LevelInstance to the Runtime Data Layer."
                )
    _try_set_folder(level_instance, "Companion")
    return level_instance


def _configure_gift_placeholder(gift, cube_mesh):
    # The native actor exposes a designer-replaceable UStaticMeshComponent.  A
    # tiny cube is assigned only while that mesh slot is empty, so an interrupted
    # setup can repair itself without replacing the user's salmon-sushi mesh.
    try:
        mesh_component = gift.get_editor_property("gift_mesh")
    except Exception:
        mesh_components = gift.get_components_by_class(unreal.StaticMeshComponent)
        mesh_component = mesh_components[0] if mesh_components else None
    if mesh_component is None:
        _warn("Gift mesh component was not accessible; the mesh slot remains empty.")
        return
    if mesh_component.get_editor_property("static_mesh") is not None:
        return
    mesh_component.set_static_mesh(cube_mesh)
    mesh_component.set_relative_scale3d(unreal.Vector(0.5, 0.5, 0.25))


def _ensure_main_level_content(classes, level_subsystem, actor_subsystem, data_layer_asset):
    _load_level_or_raise(level_subsystem, MAIN_MAP_PATH)
    # Load the arena asset only after MainLevel owns the editor world. Keeping
    # this reference during the preceding map switch would pin the old world.
    arena_world = _require_asset(ARENA_MAP_PATH, "rebellion arena map")
    data_layer_subsystem, data_layer_instance = _ensure_data_layer_instance(
        data_layer_asset
    )
    _ensure_level_instance(
        actor_subsystem, arena_world, data_layer_subsystem, data_layer_instance
    )

    story_boss = _find_story_boss(
        actor_subsystem, classes["SideScrollingBossEncounter"]
    )
    director, _ = _ensure_actor(
        actor_subsystem,
        classes["DemonLordCompanionDirector"],
        LABEL_DIRECTOR,
        DIRECTOR_LOCATION,
    )
    checkpoint, _ = _ensure_actor(
        actor_subsystem,
        classes["CompanionCheckpoint"],
        LABEL_CHECKPOINT,
        CHECKPOINT_LOCATION,
    )
    gift, _ = _ensure_actor(
        actor_subsystem,
        classes["CompanionGiftPickup"],
        LABEL_GIFT,
        GIFT_LOCATION,
    )

    _ensure_reference(
        director, "story_boss_encounter", story_boss, "Story Boss Encounter"
    )
    _ensure_reference(
        director,
        "rebellion_arena_data_layer",
        data_layer_asset,
        "Rebellion Arena Data Layer",
    )
    director.set_editor_property("is_spatially_loaded", False)

    _configure_gift_placeholder(
        gift, _require_asset(CUBE_MESH_PATH, "Engine cube mesh")
    )

    for actor in (director, checkpoint, gift):
        _try_set_folder(actor, "Companion")

    _save_current_level(level_subsystem)
    return director, checkpoint, gift


def run():
    """Create or safely ensure all companion assets and placed content."""
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if level_subsystem is None or actor_subsystem is None:
        raise CompanionSetupError("Required Unreal editor subsystems are unavailable.")
    if level_subsystem.is_in_play_in_editor():
        raise CompanionSetupError("Stop PIE/Simulate before running companion setup.")

    try:
        classes = _stage("Validate compiled companion classes", _native_classes)
        _stage("Save current level before map switching", lambda: _save_current_level(level_subsystem))
        action = _stage("Ensure IA_CompanionAssist", _ensure_input_action)
        _stage("Ensure Q + Gamepad Left Shoulder mappings", lambda: _ensure_input_mappings(action))
        _stage("Ensure assist animation duplicate", _ensure_assist_animation)
        data_layer_asset = _stage(
            "Ensure Runtime Data Layer asset", _ensure_runtime_data_layer_asset
        )
        _stage(
            "Ensure compact rebellion arena map",
            lambda: _ensure_arena_map(classes, level_subsystem, actor_subsystem),
        )
        _stage(
            "Ensure MainLevel companion actors and references",
            lambda: _ensure_main_level_content(
                classes,
                level_subsystem,
                actor_subsystem,
                data_layer_asset,
            ),
        )
        _log(
            "COMPLETE. MainLevel is open. Replace the placeholder GiftMesh on '{}' "
            "with the salmon-sushi mesh when ready."
            .format(LABEL_GIFT)
        )
        return True
    except Exception as exc:
        _error("FAILED SAFELY: {}".format(exc))
        _warn(
            "The currently open map is left in place. This avoids switching worlds while "
            "Python's exception traceback may still retain actors from that world."
        )
        raise


if __name__ == "__main__":
    run()
