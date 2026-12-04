#include "core/App.hpp"

// Runs on the Script Hook V script fiber. All game natives are called from here.
void ScriptMain() { trainer::App::get().scriptMain(); }
