# Dialogue System

Dialogue scripts are UTF-8 `.txt` files under the folder configured in **Project Settings → Game → Dialogue**. The default folder is `Content/Dialogues`. Each non-empty line is one entry:

```text
Perica: "Asking about something"
Endmin: "Answer the question"
```

Use `\"` for a quote and `\\` for a backslash inside dialogue text. Malformed files are rejected with a line-numbered error.

Files are identified by their path relative to the configured folder, with or without `.txt`:

```cpp
UDialogueSubsystem* Dialogue = GetGameInstance()->GetSubsystem<UDialogueSubsystem>();
Dialogue->OnDialogueEnded.AddDynamic(this, &AMyActor::HandleDialogueEnded);
Dialogue->PlayFile(TEXT("example"));
Dialogue->PlayFile(TEXT("story_1/a"));
```

In Blueprint, use **Get Game Instance Subsystem**, select `DialogueSubsystem`, bind **On Dialogue Ended** or **On Dialogue Failed**, and call **Play File**.

Only one dialogue can play at a time. A failed or busy call returns `false`. During playback, left mouse, Enter, Space, and the gamepad bottom face button reveal or advance text while other player input is blocked.

The default `Dialogues` folder is included in packaged builds as UFS content. If you change the dialogue root, also update **Project Settings → Packaging → Additional Non-Asset Directories to Package** to the same Content-relative folder.
