// Entrada do plugin: registra o script e o teclado no ViceHook.
#include "core/app.h"
#include "core/hook_extras.h"
#include "core/version.h"
#include "main.h"

namespace {

vicemenu::App* g_app;  // só existe dentro da fibra. O ViceHook destrói a fibra ao recarregar os plugins

enum class Frame { Ok, Error };

// Antes de os plugins serem recarregados: nenhuma thread pode sobrar rodando código daqui.
void onUnload() {
    if (g_app) g_app->remote.stop();
}

Frame runFrame() {
    try {
        if (!g_app) {
            g_app = new vicemenu::App();
            if (vicemenu::hookExtras().unloadHandlerRegister) vicemenu::hookExtras().unloadHandlerRegister(vicemenu::thisModule(), onUnload);
            // O VIceStation procura exatamente esta linha.
            vicemenu::log("v" VICEMENU_VERSION " ready");
        }
        g_app->frame();
        return Frame::Ok;
    } catch (const std::exception& error) {
        vicemenu::log(std::string("frame error: ") + error.what());
    } catch (...) {
        vicemenu::log("frame error");
    }
    return Frame::Error;
}

// Sem objetos C++ aqui: __try não convive com destrutores.
Frame runFrameGuarded() {
    __try {
        return runFrame();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        logLine("[VIceMenu] frame fault");
        return Frame::Error;
    }
}

// O que espera o jogo criar algo. Um erro aqui não derruba o menu.
void runWork() {
    try {
        g_app->work();
        return;
    } catch (const std::exception& error) {
        vicemenu::log(std::string("job error: ") + error.what());
    } catch (...) {
        vicemenu::log("job error");
    }
}

void runWorkGuarded() {
    __try {
        runWork();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        logLine("[VIceMenu] job fault");
    }
}

void runEffects() {
    try {
        g_app->sustain();
    } catch (...) {
        vicemenu::log("effects error");
    }
}

bool runEffectsGuarded() {
    __try {
        runEffects();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        logLine("[VIceMenu] effects fault");
        return false;
    }
}

void effectsMain() {
    int faults = 0;
    for (;;) {
        if (g_app) faults = runEffectsGuarded() ? 0 : faults + 1;
        if (faults >= 5) {
            logLine("[VIceMenu] too many faults: what was turned on in the menu no longer holds until the plugins are reloaded");
            for (;;) scriptWait(60000);
        }
        scriptWait(faults ? 1000 : 0);
    }
}

void runPowers() {
    try {
        g_app->empower();
    } catch (...) {
        vicemenu::log("powers error");
    }
}

bool runPowersGuarded() {
    __try {
        runPowers();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        logLine("[VIceMenu] powers fault");
        return false;
    }
}

void powersMain() {
    int faults = 0;
    for (;;) {
        if (g_app) faults = runPowersGuarded() ? 0 : faults + 1;
        if (faults >= 5) {
            logLine("[VIceMenu] too many faults: cameras, weapon modes and effects are off until the plugins are reloaded");
            for (;;) scriptWait(60000);
        }
        scriptWait(faults ? 1000 : 0);
    }
}

void workerMain() {
    for (;;) {
        if (g_app) {
            runWorkGuarded();
            g_app->jobs.done();
        }
        scriptWait(0);
    }
}

void scriptMain() {
    int errors = 0;
    for (;;) {
        errors = runFrameGuarded() == Frame::Ok ? 0 : errors + 1;
        if (errors >= 5) {
            logLine("[VIceMenu] too many errors in a row: the menu is off until the plugins are reloaded");
            for (;;) scriptWait(60000);
        }
        scriptWait(errors ? 1000 : 0);
    }
}

void onKeyboard(DWORD key, WORD, BYTE, BOOL, BOOL withAlt, BOOL, BOOL isUpNow) {
    if (g_app) g_app->onKey(static_cast<int>(key), isUpNow != FALSE, withAlt != FALSE);
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void* processEnding) {
    if (reason == DLL_PROCESS_ATTACH) {
        scriptRegister(module, scriptMain);
        scriptRegister(module, workerMain);
        scriptRegister(module, effectsMain);
        scriptRegister(module, powersMain);
        keyboardHandlerRegister(onKeyboard);
    } else if (reason == DLL_PROCESS_DETACH && !processEnding) {
        // g_app fica para trás de propósito: soltar o DirectWrite dentro do DllMain pode travar o jogo.
        keyboardHandlerUnregister(onKeyboard);
        scriptUnregister(module);
    }
    return TRUE;
}
