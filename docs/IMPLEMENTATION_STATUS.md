# Implementation status

Stand: 2026-12-04 — versie 0.1.0.

**Samenvatting:** `CustomTrainer.asi` compileert en linkt (MSVC x64, Release + Debug), en alle unit tests slagen. **Niets is in GTA getest.** De geïnstalleerde game (1.0.1158.16) wordt niet ondersteund door de huidige officiële Script Hook V (1.0.1158.13). Dit is daarom geen werkende of productierijpe trainer zolang T01–T16 niet in-game slagen.

| Fase | Onderdeel | Code | Build | Unit tests | In-game |
| --- | --- | --- | --- | --- | --- |
| 0 | CMake/presets, dependencies vastgezet, licenties, compat-rapport | ✔ | ✔ | ✔ | n.v.t. |
| 1 | ASI lifecycle (DllMain → scriptRegister), session guard, logging, snapshot | ✔ | ✔ | ✔ guard | NOT TESTED |
| 2 | DX12-hooks, ImGui Win32/DX12, INSERT edge-trigger, inputbeheer | ✔ | ✔ | ✔ edge detector | NOT TESTED |
| 3 | Command queue, Player, Money, Weapons | ✔ | ✔ | ✔ queue/money | NOT TESTED |
| 4 | Vehicle (spawn-state machine), World, Teleport (ground probe) | ✔ | ✔ | ✔ probe/catalog | NOT TESTED |
| 5 | HUD (10 widgets, registry), editor (slepen, anchors, grid), profielen | ✔ | ✔ | ✔ layout/profiel | NOT TESTED |
| 6 | Install/uninstall (manifest, -WhatIf, export-check), docs | ✔ | — | dry-run ✔ | NOT TESTED |
| 6 | Release-ZIP, performance-meting | ✘ | — | — | — |
| 7 | Optioneel (freecam, noclip, vanilla-HUD-toggles, eigen locaties) | ✘ | — | — | — |

## Bewust uitgeschakeld / niet geïmplementeerd

- `replaceVanillaHud` (veld bestaat in het profiel, wordt genegeerd): pas na een werkende eigen HUD in-game.
- Geld van niet-actieve personages: alleen het actieve story-personage wordt bewerkt.
- Fase 2-features uit de spec die nog ontbreken: performance-upgrades/boost/handling, gravity, NPC-spawner, eigen locaties/voertuigpresets.
- Hot-unload van de ASI: minimale cleanup, geen MVP-eis.

## Afwijkingen van de specificatie

- **Script Hook V import-library:** zonder lokale SDK wordt `ScriptHookV.lib` gemaakt uit `cmake/ScriptHookV.def` (7 exports, dezelfde namen als de SDK). Met de SDK in `third_party/ScriptHookV_SDK` linkt de build tegen de officiële lib en controleert `SdkSignatureCheck.cpp` de signatures. `install.ps1` controleert de exports van de geïnstalleerde `ScriptHookV.dll` met `dumpbin`.
- **Vtable-detectie** gebeurt via een tijdelijke, verborgen D3D12-swapchain (gangbare techniek). Deze wordt direct vrijgegeven; er wordt niets mee gepresenteerd.
- **Queue-keuze** is een heuristiek (zie COMPATIBILITY.md), omdat DXGI de queue van een swapchain niet prijsgeeft.
- De trainer blijft standaard actief tijdens Story Mode-missies. Zet `suspendDuringMissions` aan via Settings om commando's en continue functies tijdens missies te pauzeren.

## Volgende werkpunt

Wachten op Script Hook V-ondersteuning voor 1.0.1158.16. Daarna: SDK plaatsen, opnieuw bouwen, en T01 (laden + log) en T02 (overlay + INSERT) als eerste uitvoeren. De queue-keuze en Streamline/DLSS-FG-interactie zijn de grootste open risico's.
