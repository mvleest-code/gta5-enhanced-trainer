cmake_minimum_required(VERSION 3.24)

# Versie: VERSION bevat MAJOR.MINOR; de CI geeft het volledige nummer door
# met -DTRAINER_VERSION_OVERRIDE=MAJOR.MINOR.PATCH. Lokaal wordt het .0.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" _trainer_version)
string(STRIP "${_trainer_version}" _trainer_version)
if(_trainer_version MATCHES "^[0-9]+[.][0-9]+$")
  string(APPEND _trainer_version ".0")
endif()
if(TRAINER_VERSION_OVERRIDE)
  set(_trainer_version "${TRAINER_VERSION_OVERRIDE}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

project(GTA5EnhancedTrainer VERSION ${_trainer_version} LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "CustomTrainer must be built as x64.")
endif()
if(NOT MSVC)
  message(FATAL_ERROR "CustomTrainer requires the MSVC toolchain (Visual Studio 2022 / Build Tools).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(TRAINER_BUILD_TESTS "Build unit tests (no GTA needed)" ON)
option(TRAINER_BUILD_ASI "Build CustomTrainer.asi" ON)
set(SHV_SDK_DIR "${CMAKE_SOURCE_DIR}/third_party/ScriptHookV_SDK" CACHE PATH
    "Root of the official Script Hook V SDK (contains inc/main.h and lib/ScriptHookV.lib)")

set(TP ${CMAKE_SOURCE_DIR}/third_party)
foreach(dep imgui minhook json doctest)
  if(NOT EXISTS ${TP}/${dep}/.git AND NOT EXISTS ${TP}/${dep}/README.md AND NOT EXISTS ${TP}/${dep}/LICENSE.txt AND NOT EXISTS ${TP}/${dep}/LICENSE.MIT)
    message(FATAL_ERROR "Dependency third_party/${dep} missing. Run: git submodule update --init --recursive")
  endif()
endforeach()

add_compile_options(/W4 /permissive- /utf-8 /Zc:__cplusplus /MP)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

# ---------------------------------------------------------------- core (no game, no GPU)
add_library(trainer_core STATIC
  src/core/Logger.cpp
  src/core/Config.cpp
  src/core/CommandQueue.cpp
  src/core/MoneyMath.cpp
  src/core/Joaat.cpp
  src/core/Catalog.cpp
  src/core/TeleportMath.cpp
  src/game/SessionGuard.cpp
  src/game/Characters.cpp
  src/input/KeyEdgeDetector.cpp
  src/hud/HudLayout.cpp
  src/hud/HudProfile.cpp
)
target_include_directories(trainer_core PUBLIC src ${TP}/json/single_include)
target_compile_definitions(trainer_core PUBLIC TRAINER_VERSION="${PROJECT_VERSION}")

# ---------------------------------------------------------------- Dear ImGui (Win32 + DX12)
add_library(imgui STATIC
  ${TP}/imgui/imgui.cpp ${TP}/imgui/imgui_draw.cpp ${TP}/imgui/imgui_tables.cpp
  ${TP}/imgui/imgui_widgets.cpp ${TP}/imgui/imgui_demo.cpp
  ${TP}/imgui/backends/imgui_impl_win32.cpp ${TP}/imgui/backends/imgui_impl_dx12.cpp)
target_include_directories(imgui PUBLIC ${TP}/imgui ${TP}/imgui/backends)
target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
target_compile_options(imgui PRIVATE /W0)

# ---------------------------------------------------------------- MinHook
file(GLOB MINHOOK_SRC ${TP}/minhook/src/*.c ${TP}/minhook/src/hde/hde64.c)
add_library(minhook STATIC ${MINHOOK_SRC})
target_include_directories(minhook PUBLIC ${TP}/minhook/include)
target_compile_options(minhook PRIVATE /W0)

# ---------------------------------------------------------------- CustomTrainer.asi
if(TRAINER_BUILD_ASI)
  # ---------------------------------------------------------------- UI (ImGui, no natives) – testable in isolation
  add_library(trainer_ui STATIC
    src/ui/TrainerMenu.cpp
    src/ui/Theme.cpp
    src/hud/HudManager.cpp
    src/hud/HudEditor.cpp
    src/hud/widgets/Widgets.cpp
  )
  target_link_libraries(trainer_ui PUBLIC trainer_core imgui)

  if(EXISTS "${SHV_SDK_DIR}/lib/ScriptHookV.lib" AND EXISTS "${SHV_SDK_DIR}/inc/main.h")
    set(SHV_IMPORT_LIB "${SHV_SDK_DIR}/lib/ScriptHookV.lib")
    set(SHV_HAVE_SDK ON)
    message(STATUS "Script Hook V SDK: ${SHV_SDK_DIR} (official import library)")
  else()
    # No SDK present: build an import library from the documented SDK exports
    # (cmake/ScriptHookV.def). Prefer the official SDK – see third_party/README.md.
    set(SHV_IMPORT_LIB "${CMAKE_BINARY_DIR}/ScriptHookV_fromdef.lib")
    add_custom_command(OUTPUT ${SHV_IMPORT_LIB}
      COMMAND lib /nologo /machine:x64 /name:ScriptHookV.dll
              /def:${CMAKE_SOURCE_DIR}/cmake/ScriptHookV.def /out:${SHV_IMPORT_LIB}
      DEPENDS ${CMAKE_SOURCE_DIR}/cmake/ScriptHookV.def
      COMMENT "Generating ScriptHookV import library from .def (official SDK not found)")
    add_custom_target(shv_importlib DEPENDS ${SHV_IMPORT_LIB})
    set(SHV_HAVE_SDK OFF)
    message(WARNING "Official Script Hook V SDK not found at ${SHV_SDK_DIR}. "
                    "Using cmake/ScriptHookV.def. Download the SDK from https://www.dev-c.com/gtav/scripthookv/ "
                    "and extract it to third_party/ScriptHookV_SDK.")
  endif()

  add_library(CustomTrainer SHARED
    src/plugin/Entry.cpp
    src/plugin/Lifecycle.cpp
    src/core/App.cpp
    src/core/SettingsProfiles.cpp
    src/game/GameBridge.cpp
    src/game/Compatibility.cpp
    src/features/FeatureManager.cpp
    src/features/Player.cpp
    src/features/Money.cpp
    src/features/Weapons.cpp
    src/features/Vehicle.cpp
    src/features/World.cpp
    src/features/Teleport.cpp
    src/render/Dx12Renderer.cpp
    src/render/ImGuiLayer.cpp
    src/input/InputManager.cpp
  )
  if(SHV_HAVE_SDK)
    target_sources(CustomTrainer PRIVATE src/game/SdkSignatureCheck.cpp)
    target_include_directories(CustomTrainer PRIVATE ${SHV_SDK_DIR}/inc)
  else()
    add_dependencies(CustomTrainer shv_importlib)
  endif()
  set_target_properties(CustomTrainer PROPERTIES SUFFIX ".asi" OUTPUT_NAME "CustomTrainer")
  target_link_libraries(CustomTrainer PRIVATE trainer_ui minhook ${SHV_IMPORT_LIB}
                        d3d12 dxgi dxguid version)
  target_link_options(CustomTrainer PRIVATE /DEBUG /OPT:REF /OPT:ICF)
endif()

# ---------------------------------------------------------------- tests
if(TRAINER_BUILD_TESTS)
  enable_testing()
  add_executable(trainer_tests
    tests/main.cpp
    tests/test_money.cpp
    tests/test_config.cpp
    tests/test_key_edge.cpp
    tests/test_session_guard.cpp
    tests/test_command_queue.cpp
    tests/test_hud.cpp
    tests/test_joaat.cpp
    tests/test_teleport.cpp
  )
  target_link_libraries(trainer_tests PRIVATE trainer_core)
  target_include_directories(trainer_tests PRIVATE ${TP}/doctest)
  target_compile_definitions(trainer_tests PRIVATE TRAINER_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME trainer_tests COMMAND trainer_tests)
endif()
