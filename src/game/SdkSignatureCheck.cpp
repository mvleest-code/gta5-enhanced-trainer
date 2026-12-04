// Compiled only when the official Script Hook V SDK is found (see CMakeLists.txt).
// Including both headers makes any signature mismatch an overload ambiguity or
// redeclaration error, and the static_asserts pin the exact function types.
#include <main.h>

#include "game/ShvApi.hpp"

#include <type_traits>

static_assert(std::is_same_v<decltype(&::scriptWait), void (*)(DWORD)>);
static_assert(std::is_same_v<decltype(static_cast<void (*)(HMODULE, void (*)())>(&::scriptRegister)), void (*)(HMODULE, void (*)())>);
static_assert(std::is_same_v<decltype(&::nativeInit), void (*)(UINT64)>);
static_assert(std::is_same_v<decltype(&::nativePush64), void (*)(UINT64)>);
static_assert(std::is_same_v<decltype(&::nativeCall), PUINT64 (*)()>);
static_assert(std::is_same_v<decltype(&::getGameVersion), eGameVersion (*)()>);
static_assert(sizeof(eGameVersion) == sizeof(int));
static_assert(VER_UNK == kShvVersionUnknown);
