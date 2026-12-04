# GTA V Enhanced — Custom Trainer & HUD

> Ontwikkelspecificatie en uitvoeringsinstructie voor Codex, OpenCode, Claude Code of een andere coding agent. Dit document beschrijft een te bouwen project; het is geen reeds gecompileerde of in GTA geteste trainer.

## 1. Opdracht

Bouw een zelfstandige, stabiele en modulaire **GTA V Enhanced Story Mode-trainer voor Windows x64 (Steam)**. De trainer wordt bij het starten van GTA V automatisch geladen als ASI-plugin via de bestaande Script Hook V-runtime. Bouw een echte, muisgestuurde in-game overlay met Dear ImGui, vergelijkbaar met het REFramework-menu in Resident Evil. De toets **INSERT (`VK_INSERT`, 0x2D)** opent en sluit uitsluitend het trainermenu. De custom HUD moet onafhankelijk daarvan zichtbaar kunnen blijven.

De eindgebruiker hoeft geen externe injector, Python-runtime, webserver, terminal of afzonderlijke trainerapplicatie te starten. Ontwikkel nieuwe broncode; gebruik externe projecten als gedocumenteerde referentie of als expliciet gelicentieerde dependency, niet als ongedocumenteerde kopie.

### Scope

- GTA V Enhanced, niet Legacy, voor Windows 10/11 x64; Steam-installatie als primaire testomgeving.
- Uitsluitend Story Mode. Geen GTA Online, FiveM, multiplayer, online geld, anti-cheatmanipulatie of online services.
- Gebruik de officiële Script Hook V-runtime en SDK. Gebruik alleen de door Rockstar aangeboden Story Mode-instelling voor BattlEye. Geen anti-cheatbypass.
- Geen wijziging van game-executables, originele assets of RPF-archieven voor de eerste release.
- Eigen instellingen, logs, presets en HUD-assets in een aparte directory. Geen netwerktelemetrie.
- Alle functies standaard uit, behalve een optioneel expliciet gekozen HUD. Een inkomende sessie mag geen geld of savegame-inhoud automatisch wijzigen.

## 2. Werkwijze voor de coding agent

1. Inspecteer de bestaande repository en behoud bestaande bruikbare architectuur. Is deze leeg, maak dan de structuur uit hoofdstuk 4.
2. Verifieer de actuele gamebuild, SDK, runtime, native signatures en licenties voordat je code integreert. Gebruik Enhanced/Gen9-data; neem geen Legacy-offsets over.
3. Maak `docs/COMPATIBILITY.md`, `docs/NATIVE_MAP.md` en `docs/IMPLEMENTATION_STATUS.md` aan. Leg per dependency exacte versie, bron, licentie, teststatus en eventuele beperkingen vast.
4. Implementeer in de volgorde van hoofdstuk 13. Bouw en test na iedere fase; los fouten op voor je verdergaat. Werk zelfstandig waar de lokale omgeving dit toelaat.
5. Geen lege stubs die doen alsof ze werken, fictieve native hashes, hardcoded absolute geheugenadressen of verzonnen testresultaten. Onbevestigde functies blijven uitgeschakeld met een zichtbare reden.
6. Als GTA niet op de buildmachine beschikbaar is: bouw waar mogelijk, voer unit- en mocktests uit, lever een reproduceerbaar lokaal testplan en markeer de game-integratie als **NOT TESTED**. Claim pas dat de trainer werkt na een echte Enhanced-test.
7. Voeg geen automatische downloads van willekeurige DLL's, injectors of executables toe. Gebruik officiële releases, gecontroleerde broncode en vastgezette dependencyversies.

## 3. Technologie en bronnen

| Component | Keuze | Doel |
| --- | --- | --- |
| Taal | C++20, MSVC x64 | ASI-plugin en directe game-integratie |
| Build | CMake ≥ 3.24, Visual Studio 2022 of compatibele MSVC-toolchain | Reproduceerbare Debug/Release-builds |
| Game bridge | Officiële Script Hook V SDK/runtime | Native gamefuncties en script lifecycle |
| GUI | Dear ImGui, Win32 + DX12 backend | Menu, invoer, HUD-editor en rendering |
| Graphics | D3D12 / DXGI | Enhanced-renderer; geen DX11-only backend |
| Config | nlohmann/json | Geversioneerde instellingen en presets |
| Logging | spdlog of kleine eigen thread-safe logger | Roterende lokale logs |
| Tests | CTest + lichte C++ testframeworkdependency | Tests zonder GTA-process |

### Primaire referenties

- [Script Hook V — officiële download en SDK](https://www.dev-c.com/gtav/scripthookv/). Controleer de ondersteunde patches en volg de README van het gedownloade pakket. De op 4 december 2026 geraadpleegde pagina vermeldt release 15 juli 2026, inclusief Enhanced `1.0.1158.13`. Dit is geen bevestiging van de momenteel lokaal geïnstalleerde Steam-build.
- [Enhanced NativeDB](https://alloc8or.re/gta5/nativedb/enhanced/) — functienamen, parameters, hashes en documentatie.
- [NativeDB GitHub](https://github.com/alloc8or/gta5-nativedb-data) / [Gen9 JSON](https://github.com/alloc8or/gta5-nativedb-data/blob/master/natives_gen9.json) — lokale bron voor native lookup en optionele wrappergeneratie. Controleer gebruiksvoorwaarden vóór redistributie.
- [Dear ImGui](https://github.com/ocornut/imgui) en [Win32/DX12-voorbeeld](https://github.com/ocornut/imgui/tree/master/examples/example_win32_directx12) — basis voor graphics en input; het standalone voorbeeld creëert een eigen device/swapchain en mag dus niet ongewijzigd in GTA worden gebruikt.
- [Enhanced Native Trainer](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer) — referentie voor Enhanced-nativegedrag en singleplayerfuncties.
- [ScriptHookVDotNetEnhanced](https://github.com/Chiheb-Bacha/ScriptHookVDotNetEnhanced) — referentie voor game wrappers en geldimplementatie; niet nodig als runtime bij deze C++-architectuur.
- [ScriptHookVdx12](https://github.com/shifuguru/ScriptHookVdx12) — experimentele referentie voor een DX12/ImGui-overlay. Dit is een alternatieve script hook, geen gegarandeerde drop-in uitbreiding van de officiële SDK. Niet als runtime combineren of gebruiken zonder review en licentieverificatie.
- [ReShade add-on API](https://crosire.github.io/reshade-docs/) — mogelijke alternatieve rendererintegratie als een directe DX12-integratie niet betrouwbaar blijkt. Alleen na expliciete keuze; niet standaard verplicht stellen.
- [Rockstar BattlEye FAQ](https://support.rockstargames.com/articles/1nenwhZlVrJY6CTFeSS2Fx/grand-theft-auto-online-battleye-faq) — officiële Story Mode-instelling.

Maak `THIRD_PARTY_NOTICES.md`. Neem geen SDK-binaries, fonts, afbeeldingen of broncode in publieke releases op als de licentie dat niet toestaat. Gebruik geen broncode zonder aantoonbare toestemming. Leg versie of commit SHA van gebruikte dependencies vast; download een nieuwe versie niet automatisch tijdens elke build.

## 4. Projectstructuur

```text
GTA5EnhancedTrainer/
├── AGENTS.md
├── README.md
├── CMakeLists.txt
├── CMakePresets.json
├── .gitignore
├── THIRD_PARTY_NOTICES.md
├── cmake/
├── third_party/
│   └── README.md
├── src/
│   ├── plugin/
│   │   ├── Entry.cpp
│   │   └── Lifecycle.cpp
│   ├── core/
│   │   ├── App.cpp
│   │   ├── Config.cpp
│   │   ├── Logger.cpp
│   │   ├── CommandQueue.cpp
│   │   └── GameSnapshot.hpp
│   ├── game/
│   │   ├── GameBridge.cpp
│   │   ├── NativeApi.cpp
│   │   ├── SessionGuard.cpp
│   │   └── Compatibility.cpp
│   ├── features/
│   │   ├── Player.cpp
│   │   ├── Money.cpp
│   │   ├── Weapons.cpp
│   │   ├── Vehicle.cpp
│   │   ├── World.cpp
│   │   └── Teleport.cpp
│   ├── render/
│   │   ├── IRenderer.hpp
│   │   ├── Dx12Renderer.cpp
│   │   └── ImGuiLayer.cpp
│   ├── input/
│   │   └── InputManager.cpp
│   ├── ui/
│   │   ├── TrainerMenu.cpp
│   │   ├── Theme.cpp
│   │   └── panels/
│   └── hud/
│       ├── HudManager.cpp
│       ├── HudEditor.cpp
│       ├── IHudWidget.hpp
│       └── widgets/
├── assets/
│   ├── fonts/
│   └── icons/
├── config/
│   ├── defaults.json
│   └── hud.default.json
├── scripts/
│   ├── build.ps1
│   ├── install.ps1
│   └── uninstall.ps1
├── tests/
└── docs/
    ├── ARCHITECTURE.md
    ├── COMPATIBILITY.md
    ├── NATIVE_MAP.md
    ├── TEST_PLAN.md
    └── IMPLEMENTATION_STATUS.md
```

Splits interfaces en implementatie waar nodig. Namen zijn richtinggevend, de modulaire scheiding is verplicht. Houd de HUD onafhankelijk van menu, gameplaylogica en DirectX-specifieke objecten.

## 5. Runtimearchitectuur

```mermaid
flowchart TD
  A[Steam / GTA V Enhanced] --> B[Officiële ASI-loader]
  B --> C[CustomTrainer.asi]
  C --> D[Script Hook V SDK]
  D --> E[Game thread / native calls]
  E --> F[Feature managers]
  F --> G[Immutable GameSnapshot]
  G --> H[DX12 / Dear ImGui renderlaag]
  H --> I[Trainer menu]
  H --> J[Custom HUD]
  I --> K[Thread-safe command queue]
  K --> E
  L[Input manager / INSERT] --> I
  M[Session guard] --> E
  M --> H
```

### Lifecycle en threading

- Registreer de script-entrypoint via de SDK. Volg het officiële SDK-voorbeeld voor attach/detach. Geen zware initialisatie, GPU-waits, disk-I/O of thread-joins in `DllMain`.
- Gebruik de door Script Hook V beheerde scriptcontext voor game natives. Laat de game-loop coöperatief yielden volgens de SDK, bijvoorbeeld met `WAIT(0)` indien beschikbaar.
- Gebruik afzonderlijke `onTick()`-logica voor continue features en `execute()` voor eenmalige commando's. Geen onbeperkte pollingloops of blokkerende model-loads.
- Alle UI-acties gaan als getypeerde commando's naar een begrensde thread-safe queue. De renderthread voert geen game natives uit.
- Publiceer read-only snapshots naar de renderthread. Geen pointers naar gameobjecten in snapshots. Kopieer stringdata en simpele waarden; gebruik synchronisatie zonder langdurige locks tijdens renderen.
- Voor iedere schrijfoperatie: controleer opnieuw Story Mode, actieve speler, entity-handle, gamebuild en benodigde state. Verwijder queued commands bij overgang naar ongeldige state.
- Maak shutdown idempotent: stop nieuwe acties, herstel eigen tijdelijke wijzigingen waar veilig, verwijder callbacks en input hooks, wacht buiten loader lock tot callbacks klaar zijn, ruim GPU-resources pas op na veilige synchronisatie. Ondersteun normale game-exit; hot-unload is geen MVP-eis.

### Sessiebeveiliging

- Default state is `NotReady`; geen features of overlay in splash screens, loading, onbekende sessies of multiplayer.
- Controleer de toepasselijke `NETWORK`-natives tegen Gen9 NativeDB (bijvoorbeeld `NETWORK_IS_SESSION_ACTIVE`, `NETWORK_IS_GAME_IN_PROGRESS`) plus geldige lokale speler en loading-status. Vertrouw niet op één negatieve netwerkcheck.
- State machine: `NotReady -> StoryReady -> Suspended -> Shutdown`. Alleen `StoryReady` staat gameplaycommando's toe. Hervatten na een loading screen vereist hernieuwde validatie.
- De officiële Script Hook V-runtime heeft eigen multiplayerbeperkingen. Verwijder of omzeil die niet; probeer niet met de trainer naar Online te gaan om de guard te testen. Test geblokkeerde sessies met mocks.

## 6. DirectX 12-overlay (kritiek onderdeel)

### 6.1 Integratie

1. Maak eerst een minimale ASI die in Story Mode laadt en de native loop logt. Verifieer daarna afzonderlijk dat renderintegratie in Enhanced mogelijk is.
2. Onderzoek de daadwerkelijk beschikbare SDK-callbacks. Ga er niet van uit dat de oude `presentCallbackRegister` dezelfde DX12-contracten biedt als een Legacy/DX11-voorbeeld of dat de callback een command queue levert.
3. Gebruik een aantoonbaar werkende, gelicentieerde in-process DX12/DXGI-integratielaag die samengaat met de officiële runtime. Indien een eigen graphics hook nodig is, beperk deze tot rendering en input, niet gamecode of beveiligingssystemen. Gebruik geen tweede native invoker of script hook ter vervanging van de officiële runtime.
4. Identificeer de echte game-swapchain, bijbehorende `ID3D12Device`, **de juiste graphics command queue**, game-HWND, backbuffer-count en RTV-format. `IDXGISwapChain::GetDevice` alleen levert niet de command queue. Maak geen willekeurige nieuwe queue en gebruik geen DX11 device cast.
5. Initialiseer de officiële ImGui Win32/DX12-backends met parameters uit de vastgezette versie. Ondersteun DX12-descriptorallocatie, frames-in-flight en de echte swapchainformaten. Maak geen extra desktopvenster of eigen game-swapchain.
6. Indien een stabiele directe integratie niet haalbaar blijkt: documenteer het concrete probleem en bied een expliciete alternatieve renderer aan, bijvoorbeeld via ReShade's add-on API. Verifieer dan afzonderlijk INSERT-bediening, inputcapture, altijd-zichtbare HUD en compatibiliteit. Een menu dat alleen binnen ReShade's eigen instellingenvenster verschijnt voldoet niet automatisch aan de eisen.

### 6.2 Rendervereisten

- Teken menu en HUD eenmaal per geldige gameplay-frame. Negeer hulp-swapchains, dubbele callbacks en ongeldige presentatiecontexten.
- Gebruik per-frame command allocator en fence bookkeeping, RTV's per backbuffer en passende shader-visible descriptors. Reset allocators pas nadat de betreffende GPU-work voltooid is.
- Respecteer resource barriers (`PRESENT -> RENDER_TARGET -> PRESENT`) waar dit overeenkomt met de geverifieerde present-context. Gebruik correcte queue-ordering en laat de originele presentatie exact eenmaal doorlopen.
- Ondersteun resize, Alt+Tab, focusverlies, fullscreen/borderless, device loss en herinitialisatie. Ruim backbufferreferenties tijdig op rond resize en herstel renderresources veilig.
- Geen GPU-wait op elke frame als standaardoplossing. Vermijd onbegrensde waits en deadlocks; sla een overlayframe over bij ongeldige resources.
- Test HDR aan/uit indien beschikbaar, 1080p/1440p/4K en ultrawide. Schaal GUI en HUD met viewport en DPI; de HUD mag niet buiten het zicht vallen.
- HUD en menu hebben afzonderlijke zichtbaarheid. Bij beide uit: geen extra UI-draws. Bij rendererfout: log fout één keer per state, menu dicht en input vrij; normale gameplay blijft waar mogelijk bruikbaar.

## 7. INSERT en inputbeheer

- **INSERT**: toggle trainer menu, één keer per key press (edge-trigger). Houd `VK_INSERT` ingedrukt: niet herhaaldelijk toggelen. Initialiseer verborgen.
- **ESC**: sluit menu of annuleert huidig dialoogvenster. Dit mag GTA's pauzemenu niet tegelijkertijd openen als de trainer input bezit.
- Menu open: zichtbare cursor, muis/scroll/toetsen naar ImGui. Blokkeer relevante gameplaycontrols via ondersteunde game natives op de scriptthread, zolang capture actief is. Geen schieten, bewegen of camera draaien door klikken in het menu.
- Menu dicht: muis en toetsen direct terug naar GTA, geen invisible input capture. Alleen de HUD mag blijven tekenen zonder input te onderscheppen.
- Gebruik één bron van waarheid voor INSERT-events. Voorkom dubbel toggelen via zowel Win32 als SDK keyboard callback. Verifieer key-repeat, focus en keyboardlayout. Ondersteun configureerbare alternatieve hotkey in Settings.
- ImGui Win32 inputintegratie moet de originele window-procedure voor niet-geconsumeerde berichten correct blijven aanroepen. `WantCaptureMouse` en `WantCaptureKeyboard` zijn signalen, geen vervanging voor game-control suppressie.
- Bij Alt+Tab, focusverlies, session-suspend, exception of rendererfout: release capture, wis oude key-state, herstel cursorstatus. Bij terugkeer niet ongevraagd opnieuw openen.
- Geen globale keyboard hooks of inputlogging buiten GTA. Log hoogstens de toggleactie in debugmodus.

## 8. In-game interface

Maak een eigen, moderne, donkere interface met links een navigatiekolom en rechts de geselecteerde pagina. Geen standaard GTA-native lijst als definitieve UI. Resizable, verplaatsbaar, scrollbaar en met keyboard- en muisbediening. Startgrootte circa 900 × 600 logische pixels, automatisch begrensd tot viewport.

```text
┌─────────────────────────────────────────────────────────────┐
│ CUSTOM TRAINER       GTA V ENHANCED · STORY MODE        [×] │
├───────────────┬─────────────────────────────────────────────┤
│ Dashboard     │ PLAYER                         Michael      │
│ Player        │ God mode                      [ OFF ]       │
│ Money         │ Unlimited stamina             [ OFF ]       │
│ Weapons       │ Never wanted                  [ OFF ]       │
│ Vehicles      │ Health         [==========]        100%     │
│ Teleport      │ Armor          [=====     ]         50%     │
│ World         │                                             │
│ HUD Editor    │ [ Heal player ]     [ Restore defaults ]    │
│ Settings      │                                             │
│ Diagnostics   │ Last action: —                              │
├───────────────┴─────────────────────────────────────────────┤
│ INSERT: sluiten       HUD: OFF       Build: runtime value   │
└─────────────────────────────────────────────────────────────┘
```

- Dashboard: huidige speler, build/runtime, positie, saldo, voertuig, status van renderer en session guard.
- Controls: checkboxes/toggles voor continue features; buttons voor eenmalige acties; gevalideerde numerieke velden; sliders met reset; zoekfunctie bij voertuigen en wapens; tooltips.
- Toon een `pending`-status bij queued commands, daarna `success` of een concrete fout. Toon nooit succes voordat de game-thread het resultaat heeft bevestigd.
- Geef bij functies die niet beschikbaar zijn op de actuele build een uitgeschakelde control met uitleg. Voeg geen decoratieve nepknoppen toe.
- Actieve features duidelijk zichtbaar; "Disable all / Restore defaults" herstelt alleen door de trainer gewijzigde tijdelijke effecten, niet ongevraagd geld, wapens, savegames of spawned assets.

## 9. Trainerfunctionaliteit

Onderstaande namen zijn **kandidaten voor native wrappers**, geen gegarandeerde signatures. Zoek de exacte parameters, hashes, return types en Enhanced-ondersteuning op. Documenteer elke gebruikte native in `docs/NATIVE_MAP.md` (namespace, naam, hash, signature, bron, build en teststatus). Gebruik de officieel beschikbare SDK-wrapper indien passend; genereer anders een kleine getypeerde wrapper uit geverifieerde data. Geen blinde native calls vanuit de GUI.

| Module | Feature | Native-kandidaten / aanpak | Prioriteit |
| --- | --- | --- | --- |
| Player | Health uitlezen, volledig herstellen, armor | `GET_ENTITY_HEALTH`, `GET_ENTITY_MAX_HEALTH`, `SET_ENTITY_HEALTH`, `SET_PED_ARMOUR` | MVP |
| Player | God mode, stamina, wanted level wissen/vasthouden | `SET_ENTITY_INVINCIBLE`, `RESTORE_PLAYER_STAMINA`, `SET_PLAYER_WANTED_LEVEL`, `SET_PLAYER_WANTED_LEVEL_NOW` | MVP |
| Money | Huidig saldo, set/add/subtract voor story-personage | `STAT_GET_INT`, `STAT_SET_INT`; character-stat mapping verifiëren | MVP |
| Weapons | Geef wapen, geef ammo, infinite ammo en no reload | `GIVE_WEAPON_TO_PED`, `SET_PED_AMMO`, `SET_PED_INFINITE_AMMO`, `SET_PED_INFINITE_AMMO_CLIP` | MVP |
| Vehicle | Repair, wash, vehicle god mode | `SET_VEHICLE_FIXED`, `SET_VEHICLE_DEFORMATION_FIXED`, `SET_VEHICLE_DIRT_LEVEL`, `SET_ENTITY_INVINCIBLE` | MVP |
| Vehicle | Spawn model, kleur, kenteken, optioneel in voertuig plaatsen | `REQUEST_MODEL`, `HAS_MODEL_LOADED`, `CREATE_VEHICLE`, `SET_PED_INTO_VEHICLE`, `SET_MODEL_AS_NO_LONGER_NEEDED` | MVP |
| World | Tijd en weer aanpassen | `SET_CLOCK_TIME`, `SET_WEATHER_TYPE_NOW_PERSIST` | MVP |
| Teleport | Naar waypoint, presetlocatie en eigen coördinaten | Waypoint-blip, `REQUEST_COLLISION_AT_COORD`, `GET_GROUND_Z_FOR_3D_COORD`, `SET_ENTITY_COORDS` | MVP |
| Player | Super jump, run speed, invisibility | `SET_SUPER_JUMP_THIS_FRAME`, `SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER`, `SET_ENTITY_VISIBLE` | Fase 2 |
| Vehicle | Performance-upgrades, boost, custom handling | Geverifieerde `VEHICLE`-natives; herstel tijdelijke effecten | Fase 2 |
| World | Time freeze, slow motion, gravity, NPC-spawner | Alleen gedocumenteerde en op Enhanced geteste natives | Fase 2 |
| Utility | Eigen locaties, vehicle presets, screenshots-vriendelijke HUD | Lokaal JSON en renderer | Fase 2 |
| Advanced | Freecam, noclip, object placement, uitgebreid NPC-beheer | Afzonderlijk ontwerp met collision/camera cleanup | Optioneel |

### Geldmodule

Kandidaat-stat keys voor singleplayer:

| Personage | Stat key |
| --- | --- |
| Michael | `SP0_TOTAL_CASH` |
| Franklin | `SP1_TOTAL_CASH` |
| Trevor | `SP2_TOTAL_CASH` |

- Verifieer deze mapping en de benodigde stat calls op Enhanced. Inspecteer de `Player.Money`-implementatie uit ScriptHookVDotNetEnhanced als referentie, inclusief eventuele aanvullende scriptstate of updates. Neem niet aan dat alleen een stat schrijven voldoende is.
- Detecteer het huidige story-personage via geldige game-informatie (bijvoorbeeld geverifieerde ped model-hash); blokkeer bij onbekend model, custom ped of character switch. Laat in MVP alleen het actieve story-personage bewerken. Andere personages pas na aantoonbaar betrouwbare tests.
- Toon actueel saldo, nieuw bedrag, Add, Subtract en Set; quick buttons voor +$10.000, +$100.000 en +$1.000.000. Default max $2.147.483.647 als technische int32-bovengrens, niet als bewezen geldige gamegrens. Stel een lagere geverifieerde limiet in als tests dit vereisen.
- Reken intern in int64, valideer niet-negatieve bedragen en begrens/werp overflow af vóór native-aanroep. Reject ongeldige invoer; geen wraparound. Vraag bevestiging bij saldo overschrijven of uitzonderlijk grote wijzigingen.
- Lees de waarde na schrijven terug, verifieer in de originele GTA-interface en controleer na character switch en handmatige save/reload op een aparte testsave. Geen auto-save; wijzigingen kunnen via de normale game-save permanent worden.

### Continue features en entitybeheer

- Houd per feature bij wat je zelf hebt gewijzigd. Herstel alleen veilige, bekende vorige state; zet niet blind alle flags op `false` als een missie of andere mod dezelfde state beheert.
- Rebind features gecontroleerd bij respawn, character switch of voertuigwissel. Geen bewerkingen op oude handles. Behoud menu-instellingen alleen indien passend; defaults zijn niet-destructief.
- Sommige natives werken per frame (bijv. super jump), andere eenmalig. Documenteer de gewenste frequentie en cleanup. Voer geen onnodige calls uit.
- Spawn alleen geldige modellen: typecheck, request, bounded loading state machine (bijv. 5 seconden timeout), spawn en modelrelease. Geen busy-wait. Houd spawned entities beperkt en bied expliciete cleanup. Verwijder nooit willekeurige bestaande voertuigen.
- Teleport: valideer eindige coördinaten, laad collision met timeout, zoek veilige ground height. Verplaats speler of bezet voertuig bewust, niet beide apart. Bij fout geen teleport uitvoeren of herstel naar laatst bekende veilige positie indien al verplaatst. Vermijd missiespecifieke scripts/overgangen standaard.

## 10. Custom HUD — uitbreidingsfundament

De HUD is een **afzonderlijk overlaysysteem**, geen menu-tab die alleen zichtbaar is zolang het menu open staat. Begin met een functionele basis; maak het ontwerp uitbreidbaar naar een volledig eigen HUD (eventueel later vervanging van onderdelen van GTA's HUD).

### 10.1 Eerste widgets

| Widget | Gegevens / gedrag |
| --- | --- |
| Health & armor | Actuele en maximale waarden; normaliseer health op basis van geverifieerde gamebetekenis |
| Cash | Actueel saldo actieve story-character; optioneel delta-indicator |
| Wanted level | 0–5 sterren |
| Speedometer | Snelheid in km/h (`GET_ENTITY_SPEED` in m/s × 3,6, na verificatie); optioneel mph |
| Vehicle info | Naam, motorstatus; alleen zichtbaar in voertuig |
| Weapon & ammo | Huidig wapen, magazine/reserve indien betrouwbaar uitleesbaar |
| Clock | In-game tijd |
| Location | Straat, wijk, heading indien beschikbaar |
| Performance | FPS en frametime, met rolling average; geen fictieve meetwaarden |
| Trainer status | Alleen actieve features, optioneel |

RPM, brandstof, navigatie, minimap, gear en damage-indicators zijn uitbreiding. Alleen implementeren met betrouwbare data; als geen echte brandstofwaarde beschikbaar is, geen fictieve stock GTA-brandstofmeter tonen. Laat ontbrekende data weg of markeer als niet beschikbaar.

### 10.2 HUD-architectuur

```mermaid
flowchart LR
  A[GameSnapshot] --> B[HudManager]
  C[HUD Profile JSON] --> B
  B --> D[Health widget]
  B --> E[Speed widget]
  B --> F[Cash widget]
  B --> G[Other widgets]
  D --> H[ImGui draw lists]
  E --> H
  F --> H
  G --> H
  I[HudEditor] --> C
```

Definieer `IHudWidget` met een stabiele `id`, defaults, een `render(snapshot, layout, theme)`-contract en optioneel `validateConfig`. Het widget rendercontract krijgt alleen read-only data; geen native calls. Gebruik een registry/factory zodat nieuwe widgets niet de centrale renderer hoeven te wijzigen.

`GameSnapshot` bevat onder andere timestamp/generatie, geldige state, character, health/maxHealth, armor, cash, wantedLevel, position, heading, inVehicle, speedMs, voertuiggegevens, weapon/ammo en gameclock. Gebruik `std::optional` of expliciete validiteitsflags voor onbeschikbare waarden. Versnel UI niet door ongeldige entity-pointers op te slaan.

### 10.3 HUD-editor

- Per widget: enable/disable, drag & drop, positie, anchor, schaal, opacity, kleur, fontgrootte, zichtbaarheid en z-order.
- Anchors: top-left, top-right, center, bottom-left, bottom-right. Gebruik genormaliseerde viewportposities of anchor + logische offset; geen vast 1920×1080-pixelcanvas.
- Grid snapping, safe area, reset per widget, reset hele layout en preview met duidelijk gelabelde demo-data indien geen gamewaarde beschikbaar is.
- Edit mode uitsluitend toegankelijk vanuit het trainermenu; bij sluiten worden alle widgets non-interactive. Zonder edit mode is de HUD click-through via de gedeelde in-game inputpolicy.
- Profielen: save/load/duplicate, export/import naar lokale JSON, validatie en schema-migratie. Onbekende widgets overslaan en loggen zonder crash.
- Originele GTA-HUD standaard behouden. Voeg later afzonderlijke toggles voor vanilla HUD-componenten toe via geverifieerde HUD-natives, alleen als eigen HUD functioneert. Bij uitschakelen, suspend of rendererfout terug naar de vorige veilige status. Een per-frame hide-call niet laten doorlopen buiten de gewenste state.
- Hide in cutscenes, pause menu en loading screens als defaults; optioneel foto/cinematic mode. Test compatibiliteit met missies en tutorials.

### 10.4 Voorbeeld HUD-profiel

```json
{
  "schemaVersion": 1,
  "name": "Default",
  "enabled": false,
  "hideDuringCutscenes": true,
  "hideDuringPause": true,
  "hideDuringLoading": true,
  "replaceVanillaHud": false,
  "widgets": [
    {"id":"health_armor","enabled":true,"anchor":"bottom-left","offset":[24,-30],"scale":1.0,"opacity":0.9,"zIndex":10},
    {"id":"cash","enabled":true,"anchor":"top-right","offset":[-24,24],"scale":1.0,"opacity":1.0,"zIndex":20},
    {"id":"speedometer","enabled":true,"anchor":"bottom-right","offset":[-32,-32],"scale":1.2,"opacity":0.95,"zIndex":30,"visibility":"in_vehicle","unit":"km/h"}
  ]
}
```

Definieer offsets t.o.v. het bijbehorende schermanker en klem de uiteindelijke widgetrect binnen safe area. De layout hierboven is een startprofiel, niet een definitief grafisch ontwerp. Gebruik het bestand als daadwerkelijk geladen default-config, niet alleen als documentatievoorbeeld.

## 11. Configuratie, logging, performance

### Configuratie

Runtime directory: `<GTA-installatie>/CustomTrainer/`. Maak deze relatief aan het geladen pluginpad, niet aan de process working directory.

```json
{
  "schemaVersion": 1,
  "menu": {"toggleKey":"INSERT","width":900,"height":600,"uiScale":1.0},
  "hud": {"enabled":false,"profile":"Default"},
  "gameplay": {"restoreOnDisable":true,"suspendDuringMissions":true},
  "logging": {"level":"info","maxFileSizeMB":5,"maxFiles":3}
}
```

- Valideer types, ranges, strings en schema. Bij corrupte config: veilig defaults laden, originele file bewaren, fout loggen. Schrijf atomair via tijdelijk bestand en rename/replace. Save debounced of expliciet, niet per frame.
- Houd een consistente bron van waarheid voor HUD enable-status (config is de globale schakelaar, profiel is layout; definieer effectieve zichtbaarheid als beide aan of vereenvoudig naar één schakelaar). Geen tegenstrijdige states in UI.
- Beperk import tot lokale JSON, bestandsgrootte en aantallen widgets. Geen uitvoerbare scripts, URL's of willekeurige filepaths via config.
- Persisteer menu-layout en HUD-profielen; activeer gameplay cheats niet automatisch uit oude config in een nieuwe sessie.

### Logging en diagnostics

Log pluginversie, game executable/build, SDK/runtime-versie indien betrouwbaar detecteerbaar, renderer-init, swapchainformat, featurefouten, state changes en clean shutdown. Geen gevoelige gegevens. Rate-limit foutmeldingen en roteer logs.

Diagnostics-tab: session guard, native bridge, renderer, current build, command-queue lengte, HUD widgets, last error, FPS en gemeten frametime. Niet alleen "connected" tonen als een component niet getest is.

### Performance

- Game tick: alleen noodzakelijke per-frame acties. Snapshot snelle waarden (bijv. snelheid) ca. 20–30 Hz en langzame waarden (geld/straat) ca. 2–5 Hz; interpoleer uitsluitend visuele waarden waar zinvol.
- Geen disk-I/O in rendercallback; geen allocaties per widget per frame waar eenvoudig vermijdbaar. Cache fonts/textures en modeldata.
- Meet baseline zonder trainer, trainer met menu/HUD uit, HUD actief en menu actief op dezelfde scène. Rapporteer hardware, graphics settings, gemiddelde en p95 frametime. Streef naar < 1 ms extra CPU-frametime bij eenvoudige HUD en geen structurele stutter; dit is een testdoel, geen garantie.

## 12. Build, installatie en distributie

### Buildomgeving

Windows x64 met MSVC Desktop development with C++, Windows SDK (D3D12), CMake en Git. Download de officiële SDK, plaats deze lokaal of configureer een expliciet SDK-root pad. De coding agent moet CMake presets, dependency-pins en foutmeldingen bij ontbrekende SDK aanmaken. De game hoeft niet geïnstalleerd te zijn voor core unit tests.

Verplicht buildcontract (aanmaken in repository):

```powershell
cmake --preset windows-x64
cmake --build --preset windows-release
ctest --preset windows-release --output-on-failure
```

De presets zijn onderdeel van de te bouwen code, niet al aanwezig. Configureer SDK root via een gevalideerde lokale omgevingsvariabele of CMake-cache. Bouw een `SHARED` x64 target met outputnaam `CustomTrainer` en suffix `.asi`, link de officiële SDK-importlibrary en relevante Windows/graphics libraries volgens de vastgezette backend. Produceer ook PDB's voor lokale debugging. Maak een afzonderlijk core/test target zonder game-runtime.

### Installatie

1. Maak een backup van Story Mode-savegames en bestaande mods. Gebruik een aparte testsave.
2. Open Steam → Bibliotheek → GTA V Enhanced → Beheren → Lokale bestanden bekijken. Verifieer `GTA5_Enhanced.exe` en file version via Properties → Details (of PowerShell).
3. Vergelijk met de ondersteunde Enhanced-patches op de officiële Script Hook V-pagina. Stop bij mismatch; niet downgraden of patchchecks omzeilen.
4. Installeer de bij deze Enhanced-build passende officiële Script Hook V-runtime en bijbehorende ASI-loader volgens de release-README. De officiële pagina noemt `dinput8.dll`; sommige Enhanced-installatiehandleidingen noemen `xinput1_4.dll`. Laat de actuele, officiële release bepalen welke loader nodig is. Installeer niet blind beide en overschrijf geen bestaande proxy-DLL.
5. Gebruik de door Rockstar gedocumenteerde optie om BattlEye voor Story Mode uit te schakelen. Start vervolgens via Steam en kies uitsluitend Story Mode.
6. Kopieer `CustomTrainer.asi` en de `CustomTrainer/`-directory naast `GTA5_Enhanced.exe`. Verwijder geen andere mods zonder toestemming. Installeer voor de eerste tests geen voorbeeldtrainer (`NativeTrainer.asi`) om hotkeyconflicten te vermijden.
7. Start Steam, laad Story Mode, controleer het logbestand, druk INSERT. Verifieer het menu en zet een onschuldige eerste functie aan/uit. Test saldo alleen op testsave.

```text
Grand Theft Auto V Enhanced/
├── GTA5_Enhanced.exe
├── ScriptHookV.dll
├── [ASI-loader uit de compatibele officiële distributie]
├── CustomTrainer.asi
└── CustomTrainer/
    ├── config.json
    ├── profiles/
    │   └── Default.json
    ├── assets/
    └── logs/
        └── trainer.log
```

`install.ps1` moet een gamepad accepteren, build/checks uitvoeren, bestaande files detecteren, eigen bestanden back-uppen en `-WhatIf` ondersteunen. `uninstall.ps1` verwijdert alleen bestanden die het eigen installatiemanifest vermeldt, behoudt gebruikersconfig standaard en verwijdert geen gedeelde Script Hook V/runtime-loader zonder expliciete toestemming. Stop GTA vooraf. Voor terugkeer naar GTA Online: sluit het spel, verwijder of schakel alle modbestanden uit volgens de officiële modinstallatie-instructies en herstel de normale BattlEye-instelling; gebruik een schone gameconfig.

Release ZIP: eigen ASI, defaults, eigen assets, README, teststatus, changelog, third-party notices en SHA256-checksum. Geen game-executable of SDK/runtime redistribueren zonder licentierecht. Gebruiker haalt de officiële runtime zelf op.

## 13. Implementatiefasen en exit criteria

| Fase | Werk | Exit criteria |
| --- | --- | --- |
| 0 | Repo, dependencies, licenties, builddetectie, CMake | x64 build en core tests groen; compatibiliteitsrapport |
| 1 | ASI lifecycle, session guard, logging, read-only snapshot | Start in echte Enhanced Story Mode zonder crash; juiste character/health in log |
| 2 | DX12 proof of concept, ImGui, INSERT, inputbeheer | Menu verschijnt in game; één toggle per press; geen stuck input; Alt+Tab/resize werkt |
| 3 | Command queue, Player, Money, Weapons | Native calls uitsluitend scriptcontext; set/readback geld en tijdelijke features getest |
| 4 | Vehicle, World, Teleport | Timeouts, entityvalidatie, cleanup en presets getest |
| 5 | HUD widgets, editor, profielen | HUD blijft zichtbaar met menu dicht; layout persistent; geen inputcapture buiten editor |
| 6 | Hardening, performance, documentatie, install/uninstall | Alle acceptatietests uitgevoerd, bekende beperkingen vastgelegd, release ZIP |
| 7 | Optionele uitbreidingen | Alleen na stabiele MVP; afzonderlijke testcriteria |

Blokkeert fase 2 op echte DX12-integratie, lever wel de werkende onderdelen van fase 1 en eventueel unit-geteste feature/HUD-code. Presenteer een native GTA-menufallback, externe desktopoverlay of ReShade-settingsvenster niet als vervanging die automatisch voldoet aan fase 2.

## 14. Tests en Definition of Done

### Geautomatiseerd (zonder GTA)

- Config validatie, migratie, corrupte JSON en atomair opslaan.
- Money arithmetic: zero, negative input, overflow, max-limit, add/subtract/set.
- INSERT edge detector: key repeat, loslaten, focus reset en dubbel-eventpreventie.
- SessionGuard: loading, onbekende state en gemockte multiplayer blokkeren commando's; queue drain bij suspend.
- Feature state machines, model-load/teleport timeout, handle invalidation, cleanup bij wissels.
- Command queue thread safety, overflow policy, snapshot consistency, foutpropagatie.
- HUD anchors en clamping op verschillende resoluties, profiel round-trip, onbekende widgets.
- Renderer lifecycle state tests met mocks waar haalbaar; geen claim dat GPU-code daarmee in GTA bewezen is.

### Handmatige acceptatie (echte GTA V Enhanced, lokale testsave)

| ID | Test | Verwacht resultaat |
| --- | --- | --- |
| T01 | Start via Steam en laad Story Mode | Plugin initialiseert eenmaal; geen crash; build wordt gelogd |
| T02 | INSERT 30 keer openen/sluiten, toets vasthouden | Eén toggle per afzonderlijke press; geen stuck cursor |
| T03 | Klik, scroll, type; sluit via ESC | Geen ongewenste gameplay-input; normale bediening direct terug |
| T04 | Alt+Tab, resize, borderless/fullscreen, resolutiewissel | Geen crash/black screen; render herstelt of schakelt veilig uit |
| T05 | Heal, armor, god mode, never wanted | Werkelijke in-game state verandert; tijdelijke toggles herstellen waar veilig |
| T06 | Geld instellen/toevoegen/aftrekken op testsave | Originele GTA-saldo en readback gelijk; overflow geweigerd |
| T07 | Michael/Franklin/Trevor wisselen en save/reload | Correct character-saldo, geen automatische writes of stale handles |
| T08 | Wapen/ammo, voertuig spawn en repair | Geldige modellen; timeout bij fout; geen freeze |
| T09 | Teleport, tijd en weer | Correcte state; veilige ground/collision checks |
| T10 | HUD aan, menu dicht, te voet en voertuig | HUD onafhankelijk zichtbaar; correcte waarden; geen inputcapture |
| T11 | HUD-editor, save/load, nieuwe resolutie | Layout blijft bruikbaar en opgeslagen; zichtbaarheid juist |
| T12 | Pause, cutscene, missie, death/respawn, save laden | Features en HUD volgen suspend-policy; geen stale writes |
| T13 | Corrupte config en ongeldige commando's | Veilige defaults en bruikbare logging; geen crash |
| T14 | 30–60 minuten spelen met wisselende features | Geen reproduceerbare crash, groeiende resources of stuck input |
| T15 | Baseline vs menu/HUD aan | Gemeten overhead gedocumenteerd |
| T16 | Normale game-exit en uninstall | Geen hang; originele/shared files intact; config behouden |

Leg per test vast: gamebuild, runtime, GPU/driver, resultaat `PASS / FAIL / NOT TESTED`, logreferentie en reproduceerstappen. Bij build/update mismatch test uitsluitend de veilige weigering; probeer geen onondersteunde hooks af te dwingen.

**Definition of Done:** een echte x64 `CustomTrainer.asi` laadt automatisch op de geteste Enhanced-build; INSERT opent/sluit een interactieve ImGui-overlay; de MVP-trainerfuncties werken op een testsave; de HUD kan onafhankelijk renderen en configureren; de installatie, de-installatie en testresultaten zijn reproduceerbaar gedocumenteerd. Geen openstaande kritieke crashes, input-locks of onveilige session state. Zonder echte game-test geen "production ready"-claim.

## 15. Eindoplevering van de coding agent

Lever de volledige repository op, inclusief eigen broncode, vastgezette dependencies, buildscripts, tests, documentatie, `CustomTrainer.asi` en distributie-ZIP indien de toolchain een geslaagde build toelaat. Geef een korte samenvatting van daadwerkelijk geïmplementeerde functies, exacte build/testomgeving, openstaande issues, installatiecommando's en het eerstvolgende werkpunt.

Voer het werk nu uit in de beschikbare repository. Stop niet bij een architectuurvoorstel. Indien de omgeving niet geschikt is om Windows-code te compileren of GTA te starten, lever alle haalbare broncode en tests op, vermeld de precieze blocker en geef de gebruiker de exacte stappen om de resterende tests op Windows uit te voeren. Maak geen releaseclaim op basis van alleen een mock, een GUI-screenshot of een geslaagde compilatie.
