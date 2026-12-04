# Native map

Alle gebruikte natives komen uit **één bron**: `scripts/natives_whitelist.txt` → `scripts/gen_natives.ps1` → `src/game/Natives.generated.hpp`. Hashes, parameters en return types zijn automatisch overgenomen uit de Gen9 NativeDB (`natives_gen9.json`, SHA256 `C58064F5F3B89A0ACD58FE3A3497E817311E965B0595776402886949249C5A5E`). Er staan geen handgeschreven hashes in de code. Het generator-script faalt als een native niet in de Gen9-data voorkomt.

De volledige tabel (namespace, naam, hash, signature, NativeDB-build) staat in **[NATIVE_MAP.generated.md](NATIVE_MAP.generated.md)**.

**In-game teststatus van alle natives: NOT TESTED** (Script Hook V ondersteunt de geïnstalleerde build nog niet).

## Gebruik en frequentie

| Feature | Natives | Frequentie | Cleanup |
| --- | --- | --- | --- |
| Session guard | `NETWORK_IS_SESSION_ACTIVE`, `NETWORK_IS_GAME_IN_PROGRESS`, `NETWORK_IS_IN_SESSION`, `GET_IS_LOADING_SCREEN_ACTIVE`, `IS_PLAYER_SWITCH_IN_PROGRESS`, `IS_PLAYER_PLAYING`, `DOES_ENTITY_EXIST`, `IS_SCREEN_FADED_OUT` | elke tick | — |
| God mode | `SET_ENTITY_INVINCIBLE` | elke tick (missies kunnen resetten) | `FALSE` op de ped die de trainer zette, ook na wissel |
| Unlimited stamina | `RESTORE_PLAYER_STAMINA` | elke tick | geen |
| Never wanted | `GET_PLAYER_WANTED_LEVEL`, `CLEAR_PLAYER_WANTED_LEVEL` | elke tick als > 0 | geen |
| Super jump | `SET_SUPER_JUMP_THIS_FRAME` | elke frame (per-frame native) | stopt vanzelf |
| Fast run | `SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER` (max 1.49) | bij wijziging / nieuwe player | terug naar 1.0 |
| Invisible | `SET_ENTITY_VISIBLE` | bij nieuwe ped | `TRUE` op eigen ped |
| Heal / armor | `GET_ENTITY_MAX_HEALTH`, `SET_ENTITY_HEALTH`, `GET_PLAYER_MAX_ARMOUR`, `SET_PED_ARMOUR`, readback | eenmalig | — |
| Money | `GET_ENTITY_MODEL` (character), `STAT_GET_INT`, `STAT_SET_INT(…, TRUE)`, readback | eenmalig | geen auto-save |
| Weapons | `IS_WEAPON_VALID`, `GIVE_WEAPON_TO_PED`, `SET_PED_AMMO`, `GET_SELECTED_PED_WEAPON` | eenmalig | — |
| Infinite ammo | `SET_PED_INFINITE_AMMO(ped, TRUE, weapon)` per nieuw geselecteerd wapen | bij wapenwissel | `FALSE` voor elk wapen dat de trainer zette |
| No reload | `SET_PED_INFINITE_AMMO_CLIP` | bij nieuwe ped | `FALSE` |
| Vehicle repair/wash | `SET_VEHICLE_FIXED`, `SET_VEHICLE_DEFORMATION_FIXED`, `SET_VEHICLE_DIRT_LEVEL` | eenmalig | — |
| Vehicle god mode | `SET_ENTITY_INVINCIBLE` op bestuurd voertuig | elke tick | `FALSE` bij uitstappen/uitzetten |
| Vehicle spawn | `IS_MODEL_IN_CDIMAGE`, `IS_MODEL_A_VEHICLE`, `REQUEST_MODEL`, `HAS_MODEL_LOADED` (max 5 s, niet-blokkerend), `CREATE_VEHICLE(…, isNetwork=FALSE)`, `SET_VEHICLE_ON_GROUND_PROPERLY`, `SET_PED_INTO_VEHICLE`, `SET_MODEL_AS_NO_LONGER_NEEDED` | state machine | `DELETE_VEHICLE` alleen voor zelf gespawnde voertuigen (max 10) |
| Teleport | `IS_WAYPOINT_ACTIVE`, `GET_FIRST_BLIP_INFO_ID(8)`, `GET_BLIP_INFO_ID_COORD`, `REQUEST_COLLISION_AT_COORD`, `GET_GROUND_Z_FOR_3D_COORD`, `SET_ENTITY_COORDS` | state machine, 5 s timeout | terug naar oorsprong bij falen |
| World | `SET_CLOCK_TIME`, `PAUSE_CLOCK`, `SET_TIME_SCALE`, `SET_WEATHER_TYPE_NOW_PERSIST`, `CLEAR_WEATHER_TYPE_PERSIST` | eenmalig / elke tick (time scale) | unpause, time scale 1.0 |
| Menu input | `DISABLE_ALL_CONTROL_ACTIONS(0/1/2)` | elke frame zolang menu open | stopt vanzelf |
| HUD data | `GET_ENTITY_SPEED`, `GET_ENTITY_COORDS/HEADING`, `GET_AMMO_IN_CLIP`, `GET_AMMO_IN_PED_WEAPON`, `GET_CLOCK_HOURS/MINUTES`, `GET_STREET_NAME_AT_COORD`, `GET_STREET_NAME_FROM_HASH_KEY`, `GET_NAME_OF_ZONE`, `GET_FILENAME_FOR_AUDIO_CONVERSATION` (GXT-label), `GET_DISPLAY_NAME_FROM_VEHICLE_MODEL` | snel ~30 Hz, traag ~3 Hz | — |

## Te verifiëren in-game

- **Cash-stats** `SP0/SP1/SP2_TOTAL_CASH` ↔ Michael/Franklin/Trevor (kandidaat-mapping uit de specificatie; personage via ped-model `player_zero/one/two`). Test: set → readback → originele GTA-saldo → character switch → handmatige save/reload op testsave (T06/T07).
- Het controlegroep-argument van `DISABLE_ALL_CONTROL_ACTIONS` (0 = player, 1 = camera, 2 = frontend) blokkeert ESC/pauzemenu.
- `GET_GROUND_Z_FOR_3D_COORD` met collision-streaming via verplaatsen van de entity.
