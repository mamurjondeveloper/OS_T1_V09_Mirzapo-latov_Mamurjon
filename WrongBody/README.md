# WRONGBODY (Unreal Engine 5.4.4 — Source Code)

Multiplayer co-op party/action game built in **Unreal Engine 5.4.4** (C++ / UMG / OnlineSubsystem).

> Note: This repository contains the **C++ source code and project configuration only** (`Source/`, `Config/`, `WrongBody.uproject`). Binary and large `.uasset`/`.umap` content directories are excluded via `.gitignore`.

## Key Systems (`Source/WrongBody/`)
- **Core Gameplay & Body-Swap**: `WrongBodyGameMode`, `WrongBodyGameState`, `WrongBodyCharacter`, `WrongBodyPlayerController`, `WrongBodyCarryItem`, `WrongBodyPrepStation`, `WrongBodyOrderStation`, `WrongBodyItemSpawner`, `WrongBodyJumpPad`
- **Cast_V3 Character Selection & Customization**: `WrongBodyCastV3Catalog`, `WrongBodyCharSelectWidget`, `WrongBodyCharCustomWidget`, `WrongBodyShowcaseActor`
- **Multiplayer Lobby & Session Management**: `WrongBodyGameInstance`, `WrongBodyPlayerState`, `WrongBodyLobbyGameMode`, `WrongBodyLobbyGameState`, `WrongBodyLobbyWidget`
- **UI & Environment**: `WrongBodyMainMenuWidget`, `WrongBodyPauseMenuWidget`, `WrongBodyHUD`, `TropicalEnvironmentManager`, `TropicalCharacterEnvComponent`, `TropicalWindController`, `TropicalIslandBuilder`
- **Automated Tests**: `WrongBodyTests`
