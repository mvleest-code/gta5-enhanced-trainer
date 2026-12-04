// ASI entry point. Follows the official Script Hook V SDK sample: register the
// script in DllMain and do nothing else there (no I/O, no threads, no GPU).
#include "core/App.hpp"
#include "game/ShvApi.hpp"

void ScriptMain(); // Lifecycle.cpp

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(module);
        trainer::App::get().attach(module);
        scriptRegister(module, ScriptMain);
        break;
    case DLL_PROCESS_DETACH:
        if (reserved == nullptr) scriptUnregister(module); // FreeLibrary, not process exit
        trainer::App::get().detach(reserved != nullptr);
        break;
    default:
        break;
    }
    return TRUE;
}
