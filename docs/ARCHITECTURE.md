# Architectuur

```mermaid
flowchart TD
  A[GTA5_Enhanced.exe] --> B[ASI-loader van Script Hook V]
  B --> C[CustomTrainer.asi DllMain: scriptRegister only]
  C --> D[Script Hook V script fiber: App::scriptMain]
  D --> E[SessionGuard + FeatureManager + GameBridge - natives]
  E --> G[atomic shared_ptr GameSnapshot]
  G --> H[Present hook: Dx12Renderer + ImGuiLayer]
  H --> I[TrainerMenu]
  H --> J[HudManager + HudEditor]
  I --> K[CommandQueue - bounded, mutex]
  K --> D
  L[WndProc subclass: INSERT edge, ESC, focus] --> H
```

## Threads

| Thread | Doet | Doet niet |
| --- | --- | --- |
| Script Hook V fiber (`scriptMain`) | Alle natives, session guard, features, snapshot bouwen, disk-I/O (config/profielen) | Rendering |
| Render thread (Present hook) | ImGui frame, menu, HUD, DX12 command list | Natives, disk-I/O |
| Window thread (WndProc) | Hotkey edge-detectie, input naar ImGui (onder ImGui-mutex), input blokkeren als menu open | Natives, rendering |

Communicatie: `GameSnapshot` (immutable, zonder game-pointers) via `std::atomic<std::shared_ptr>`; UI-acties via `CommandQueue` met status `pending → running → success/failed/cancelled`; persistentie via request-slots in `App` die de script-thread afhandelt.

## Modules

| Map | Inhoud | Afhankelijk van |
| --- | --- | --- |
| `src/core` | Logger, Config, CommandQueue, MoneyMath, Joaat, Catalog, TeleportMath, GameSnapshot, App | std, nlohmann/json |
| `src/game` | ShvApi (SDK-declaraties), NativeInvoker, Natives.generated, SessionGuard, Characters, Compatibility, GameBridge | Script Hook V |
| `src/features` | FeatureManager + Player/Money/Weapons/Vehicle/World/Teleport | game |
| `src/render` | Dx12Renderer (MinHook: Present, Present1, ResizeBuffers(1), ExecuteCommandLists), ImGuiLayer | D3D12, DXGI, ImGui |
| `src/input` | KeyEdgeDetector (pure), InputManager (WndProc) | Win32, ImGui |
| `src/ui` | TrainerMenu, Theme, UiContext | ImGui, core (geen natives) |
| `src/hud` | HudLayout/HudProfile (pure), HudManager, HudEditor, widgets (registry) | ImGui, core (geen natives, geen DirectX) |

Library-targets: `trainer_core` (getest zonder GTA), `trainer_ui`, `imgui`, `minhook`, `CustomTrainer` (ASI).

## Sessiestatus

`NotReady → StoryReady ⇄ Suspended → Shutdown`. Elk positief multiplayersignaal ⇒ `NotReady`. Terugkeer naar `StoryReady` vereist 1,5 s stabiel schone probes. Bij verlaten van `StoryReady`: queue wordt geleegd (cancelled), async jobs gestopt, tijdelijke effecten teruggezet, menu gesloten.

## DX12-overlay

1. Vtables worden uitgelezen via een tijdelijke verborgen D3D12-device/queue/swapchain (direct weer vrijgegeven; geen extra zichtbaar venster, er wordt niets gepresenteerd).
2. `ExecuteCommandLists`-hook onthoudt per thread de laatste DIRECT-queue; bij de eerste Present wordt de queue gekozen die op de Present-thread werkte en tot het swapchain-device behoort.
3. Per backbuffer: eigen command allocator, RTV en fence-waarde. Is de allocator nog in gebruik, dan wordt het overlay-frame overgeslagen (nooit blokkerend wachten in Present).
4. `ResizeBuffers(1)`: begrensde wacht (500 ms) op eigen GPU-werk, backbuffer-referenties loslaten, na resize opnieuw aanmaken; bij gewijzigd aantal buffers/format volledige herinitialisatie.
5. Device removed, exceptions (SEH) of init-fouten ⇒ overlay permanent uit, menu dicht, input vrij; de game loopt door.
6. Menu dicht en HUD uit ⇒ geen ImGui-frame en geen draws.
