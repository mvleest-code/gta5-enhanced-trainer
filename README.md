# CustomTrainer — GTA V Enhanced (Story Mode)

Een ASI-trainer met een muisgestuurde Dear ImGui-overlay (INSERT) en een losse, configureerbare HUD voor **GTA V Enhanced, uitsluitend Story Mode**. Geen GTA Online, geen anti-cheat-omzeiling, geen wijziging van game-bestanden.

> **Status: gebouwd, NOT TESTED in-game.** Zie [docs/IMPLEMENTATION_STATUS.md](docs/IMPLEMENTATION_STATUS.md). De officiële Script Hook V ondersteunt build `1.0.1158.13`; de geïnstalleerde game is `1.0.1158.16` (zie [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md)).

## Bouwen

Vereist: Windows 10/11 x64, Visual Studio 2022 (of Build Tools) met *Desktop development with C++*, CMake ≥ 3.24, Git.

```powershell
git submodule update --init --recursive
.\scripts\build.ps1                 # Release + unit tests (laadt de MSVC-omgeving zelf)
```

Of handmatig vanuit een *x64 Native Tools*-prompt:

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
ctest --preset windows-release --output-on-failure
```

Output: `build/windows-x64/Release/CustomTrainer.asi` (+ `.pdb`).

### Script Hook V SDK (aanbevolen)

Download de SDK van <https://www.dev-c.com/gtav/scripthookv/> en pak hem uit naar `third_party/ScriptHookV_SDK/` (zodat `inc/main.h` en `lib/ScriptHookV.lib` bestaan). De build linkt dan tegen de officiële import-library en controleert bij het compileren dat de eigen declaraties (`src/game/ShvApi.hpp`) exact overeenkomen met `main.h`. Zonder SDK wordt een import-library gemaakt uit `cmake/ScriptHookV.def` (zelfde exports).

## Installeren

1. Maak een back-up van je Story Mode-saves; gebruik een **aparte testsave**.
2. Installeer de **officiële** Script Hook V-runtime + ASI-loader voor jouw exacte Enhanced-build volgens de README van die release. Is jouw build niet ondersteund: stop. Niet downgraden, geen patchchecks omzeilen.
3. Zet BattlEye uit voor Story Mode zoals Rockstar documenteert.
4. `.\scripts\install.ps1 -WhatIf` (droge run), daarna `.\scripts\install.ps1`.
   Het script controleert build, Script Hook V-exports en loader, maakt back-ups en schrijft een manifest.
5. Start via Steam → Story Mode → controleer `CustomTrainer\logs\trainer.log` → druk **INSERT**.

Verwijderen: `.\scripts\uninstall.ps1 -GamePath "<gamefolder>"` (config/profielen blijven bewaard; Script Hook V en loaders worden nooit aangeraakt). Terug naar GTA Online: alle mods verwijderen en BattlEye weer aanzetten.

## Bediening

| Toets | Actie |
| --- | --- |
| INSERT (instelbaar) | Menu open/dicht (één toggle per druk) |
| ESC | Popup sluiten, anders menu sluiten (pauzemenu opent niet) |
| Muis | Menu en HUD-editor; game krijgt geen input zolang het menu open is |

Menu: Dashboard · Player · Money · Weapons · Vehicles · Teleport · World · HUD Editor · Settings · Diagnostics.

## Mappen in de game

```text
Grand Theft Auto V Enhanced/
├── CustomTrainer.asi
└── CustomTrainer/
    ├── config.json
    ├── profiles/Default.json
    ├── logs/trainer.log
    └── install-manifest.json
```

Zie ook [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/NATIVE_MAP.md](docs/NATIVE_MAP.md), [docs/TEST_PLAN.md](docs/TEST_PLAN.md) en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
