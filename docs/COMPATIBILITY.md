# Compatibility report

Datum: 2026-12-04. Buildmachine = testmachine van de gebruiker.

## Game

| Item | Waarde | Bron |
| --- | --- | --- |
| Editie | GTA V **Enhanced** (Steam) | `GTA5_Enhanced.exe` aanwezig |
| Geïnstalleerde build | **1.0.1158.16** | PE FileVersion van `GTA5_Enhanced.exe` (4-11-2026) |
| Pad | `C:\Program Files (x86)\Steam\steamapps\common\Grand Theft Auto V Enhanced` | Steam libraryfolders.vdf |
| Script Hook V geïnstalleerd | **nee** | geen `ScriptHookV.dll` in gamemap |
| ASI-loader geïnstalleerd | **nee** | geen `dinput8.dll` / `xinput1_4.dll` |

## Script Hook V

| Item | Waarde |
| --- | --- |
| Laatste officiële release | 15 juli 2026, `v3889.0 / 1158.13` (dev-c.com, geraadpleegd 2026-12-04) |
| Ondersteunde patches | `1.0.3889.0 / 1.0.1158.13` |
| SDK | `ScriptHookV_SDK_1.0.617.1a.zip` — downloaden vanaf deze machine werd door de site (mod_security) geweigerd; handmatig plaatsen |
| Meegeleverde loader | `dinput8.dll` (volgens de downloadpagina) |

**Mismatch:** geïnstalleerde build `1.0.1158.16` staat **niet** in de ondersteunde lijst (`1.0.1158.13`). Conform de specificatie: niet downgraden, patchchecks niet omzeilen. Wacht op een Script Hook V-release die 1158.16 ondersteunt. De trainer zelf weigert te werken als Script Hook V de build als onbekend (`VER_UNK = -1`) rapporteert.

## Toolchain (build geslaagd)

| Item | Versie |
| --- | --- |
| Visual Studio Build Tools | 2022, 17.14.45 |
| MSVC | 14.44.35207 |
| Windows SDK | 10.0.26100.0 |
| CMake | 4.4.4 |
| Ninja | meegeleverd met VS |

## Dependencies

Zie [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

## Bekende risico's per onderdeel

| Onderdeel | Risico | Status |
| --- | --- | --- |
| Command queue capture | De DX12-queue wordt gekozen als laatste DIRECT-queue (zelfde device) die op de Present-thread werk indiende. Bij een verkeerde keuze: artefacten of device removed. | NOT TESTED |
| NVIDIA Streamline / DLSS Frame Generation | GTA Enhanced laadt `sl.interposer.dll`. Overlay rendert op de echte swapchain vóór Present; bij frame generation kan de UI mee-geïnterpoleerd worden of flikkeren. | NOT TESTED |
| HDR (`R10G10B10A2` / `R16G16B16A16_FLOAT`) | ImGui rendert in SDR-kleurwaarden; kleuren kunnen afwijken. | NOT TESTED |
| Muisinvoer | GTA kan de cursor centreren / raw input gebruiken. ImGui leest `WM_MOUSEMOVE`; controls worden via `DISABLE_ALL_CONTROL_ACTIONS` geblokkeerd. | NOT TESTED |
| Gen9 natives via Script Hook V | Hashes uit Gen9 NativeDB; Script Hook V vertaalt naar Enhanced. | NOT TESTED |
