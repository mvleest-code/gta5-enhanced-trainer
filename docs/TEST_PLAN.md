# Testplan

## Geautomatiseerd (zonder GTA) — `ctest --preset windows-release`

Laatste run: 2026-12-04, MSVC 14.44, Release + Debug: **PASS** (doctest, 47 testcases).

| Gebied | Bestand |
| --- | --- |
| Config: validatie per veld, corrupte JSON, backup van corrupt bestand, atomair opslaan, hotkeys | `tests/test_config.cpp` |
| Money: zero, negatief, overflow/int32-grens, eigen limiet, add/subtract/set, parsing, bevestigingsregel | `tests/test_money.cpp` |
| INSERT edge detector: 30× toggle, key repeat, focus-reset, andere toetsen, rebinding | `tests/test_key_edge.cpp` |
| SessionGuard: loading, onbekende state, gemockte multiplayer (elk signaal afzonderlijk), onondersteunde build, suspend/revalidatie, queue-drain bij suspend | `tests/test_session_guard.cpp` |
| CommandQueue: capaciteit/overflow, statuslevenscyclus, foutpropagatie, history-grens, 4 producers + 1 consumer | `tests/test_command_queue.cpp` |
| HUD: anchors, schaal op 720p/1080p/1440p/4K/ultrawide, clamping, inverse offset, grid, profiel round-trip, onbekende widgets, corrupt/te groot, voorbeeldprofiel uit spec, meegeleverde config-bestanden | `tests/test_hud.cpp` |
| Joaat + character-mapping | `tests/test_joaat.cpp` |
| Teleport: coördinaatvalidatie, ground probe succes/timeout/NaN, catalogus | `tests/test_teleport.cpp` |

Niet geautomatiseerd: DX12-renderer en WndProc (vereisen GPU/gamevenster). Een geslaagde compilatie bewijst niets over gedrag in GTA.

## Handmatig in GTA V Enhanced (testsave)

Voorwaarde: officiële Script Hook V die de geïnstalleerde build ondersteunt. Per test vastleggen: gamebuild, Script Hook V-versie, GPU/driver, HDR/DLSS-FG aan/uit, resultaat, logregel, reproductiestappen.

| ID | Test | Verwacht | Resultaat |
| --- | --- | --- | --- |
| T01 | Start via Steam, laad Story Mode | Log: `CustomTrainer 0.1.0 starting`, build, `session: StoryReady`, `render hooks installed`, `overlay initialised` | NOT TESTED |
| T02 | INSERT 30× + ingedrukt houden | Eén toggle per druk, geen hangende cursor | NOT TESTED |
| T03 | Klik/scroll/typ, ESC | Geen schieten/camera; ESC sluit menu zonder pauzemenu | NOT TESTED |
| T04 | Alt+Tab, resize, borderless/fullscreen, resolutie wisselen | Geen crash/zwart beeld; overlay herstelt of schakelt uit | NOT TESTED |
| T05 | Heal, armor, god mode, never wanted | State verandert; uitzetten herstelt | NOT TESTED |
| T06 | Geld set/add/subtract | Readback = GTA-saldo; overflow geweigerd | NOT TESTED |
| T07 | Personage wisselen + save/reload | Juist saldo per personage, geen writes tijdens switch | NOT TESTED |
| T08 | Wapens/ammo, voertuig spawn (ook ongeldig model), repair | Timeout bij fout, geen freeze | NOT TESTED |
| T09 | Teleport (waypoint, preset, coords), tijd, weer | Veilige grond of terugzetten | NOT TESTED |
| T10 | HUD aan, menu dicht, te voet/voertuig | HUD zichtbaar, juiste waarden, geen inputcapture | NOT TESTED |
| T11 | HUD-editor slepen, opslaan/laden, andere resolutie | Layout bewaard en binnen beeld | NOT TESTED |
| T12 | Pauze, cutscene, missie, dood/respawn, save laden | Suspend-beleid gevolgd, geen stale writes | NOT TESTED |
| T13 | Corrupte `config.json` / profiel | Defaults + backup + logregel, geen crash | NOT TESTED |
| T14 | 30–60 min spelen | Geen crash, geen groeiend geheugen, geen stuck input | NOT TESTED |
| T15 | Baseline vs. menu/HUD aan (zelfde scène) | Gemiddelde + p95 frametime gedocumenteerd | NOT TESTED |
| T16 | Normale exit + `uninstall.ps1` | Geen hang; Script Hook V/loader intact; config bewaard | NOT TESTED |

## Stappenplan zodra Script Hook V jouw build ondersteunt

1. `git pull`; SDK uitpakken in `third_party/ScriptHookV_SDK/`; `.\scripts\build.ps1`.
2. Officiële runtime + loader installeren volgens de README van die release.
3. `.\scripts\install.ps1 -WhatIf`, daarna zonder `-WhatIf`.
4. Testsave laden, T01 → T16 doorlopen, resultaten in deze tabel invullen.
5. Build pas na een geslaagde T01–T16 toevoegen aan `kTestedBuilds` in `src/game/Compatibility.hpp`.
