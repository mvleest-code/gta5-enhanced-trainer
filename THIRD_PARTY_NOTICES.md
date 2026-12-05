# Third-party notices

| Component | Versie / commit | Bron | Licentie | Gebruik | In release? |
| --- | --- | --- | --- | --- | --- |
| Dear ImGui | v1.93.1 / `1ddd7ee13d12cf2663ca175141e38398fab39711` | github.com/ocornut/imgui | MIT | Menu, HUD, Win32 + DX12 backends | statisch gelinkt in ASI |
| MinHook | v1.3.4 / `c3fcafdc10146beb5919319d0683e44e3c30d537` | github.com/TsudaKageyu/minhook | BSD-2-Clause | Render-only hooks (Present/Resize/ExecuteCommandLists) | statisch gelinkt in ASI |
| nlohmann/json | v3.12.0 / `55f93686c01528224f448c19128836e7df245f72` | github.com/nlohmann/json | MIT | Config en HUD-profielen | header-only, in ASI |
| doctest | v2.5.3 / `2d0a9359a60c51affe2a9bebb1be1dca47868151` | github.com/doctest/doctest | MIT | Unit tests | nee |
| Script Hook V SDK | 1.0.617.1a (optioneel lokaal) | dev-c.com/gtav/scripthookv | eigen voorwaarden (Alexander Blade) | headers/import-lib bij build | **nee**, niet geredistribueerd |
| Script Hook V runtime | door gebruiker zelf geïnstalleerd | dev-c.com | eigen voorwaarden | runtime | **nee** |
| GTA V data dumps | `vehicles.json` @ `b8f9dfae…`, `weapons.json` @ `b65684e0…` | github.com/DurtyFree/gta-v-data-dumps | geen expliciete licentie gevonden — niet geredistribueerd | bron voor `VehicleCatalog.inc` en `WeaponUpgradeCatalog.inc` (modelnamen, componentnamen, weergavenamen) | alleen afgeleide identifiers/namen |
| GTA V NativeDB data | `natives_gen9.json` SHA256 `C58064F5…5A5E` (gedownload 2026-12-04) | github.com/alloc8or/gta5-nativedb-data | geen expliciete licentie gevonden — niet geredistribueerd | bron voor `Natives.generated.hpp` (namen, hashes, signatures) | alleen afgeleide hashes/signatures |
| Segoe UI font | systeemfont Windows | Microsoft | Windows-licentie | runtime geladen uit `C:\Windows\Fonts` | **nee** |

Licentieteksten staan in de submodules onder `third_party/`. Neem ze op in een release-ZIP.
