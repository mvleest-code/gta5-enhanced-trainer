#pragma once
// Declarations of the Script Hook V runtime exports used by CustomTrainer.
// They mirror the official SDK header inc/main.h exactly (same names, types and
// therefore the same MSVC-mangled symbols listed in cmake/ScriptHookV.def).
// When the official SDK is present, src/game/SdkSignatureCheck.cpp verifies at
// compile time that these declarations match the SDK's.
#include <windows.h>

enum eGameVersion : int; // defined by the SDK; only used as an opaque int here
inline constexpr int kShvVersionUnknown = -1; // VER_UNK in the SDK

__declspec(dllimport) void scriptWait(DWORD time);
__declspec(dllimport) void scriptRegister(HMODULE module, void (*LP_SCRIPT_MAIN)());
__declspec(dllimport) void scriptUnregister(HMODULE module);
__declspec(dllimport) void nativeInit(UINT64 hash);
__declspec(dllimport) void nativePush64(UINT64 val);
__declspec(dllimport) PUINT64 nativeCall();
__declspec(dllimport) eGameVersion getGameVersion();
