# third_party

Vastgezette git-submodules (zie `THIRD_PARTY_NOTICES.md` voor versies/commits):

- `imgui/` – Dear ImGui v1.93.1
- `minhook/` – MinHook v1.3.4
- `json/` – nlohmann/json v3.12.0
- `doctest/` – doctest v2.5.3

Niet in git (zelf plaatsen):

- `ScriptHookV_SDK/` – officiële SDK van <https://www.dev-c.com/gtav/scripthookv/> (map met `inc/main.h` en `lib/ScriptHookV.lib`). Optioneel maar aanbevolen.
- `nativedb/natives_gen9.json` – van <https://github.com/alloc8or/gta5-nativedb-data>; alleen nodig om `scripts/gen_natives.ps1` opnieuw te draaien.

Builds downloaden niets automatisch. Updaten gaat bewust: `git -C third_party/<dep> checkout <tag>` en `THIRD_PARTY_NOTICES.md` bijwerken.
