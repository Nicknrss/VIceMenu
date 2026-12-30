// Entrada do plugin: registra o script e o teclado no ViceHook.
#include "core/app.h"
#include "core/version.h"
#include "main.h"

namespace {

vicemenu::App* g_app;  // só existe dentro da fibra. O ViceHook destrói a fibra ao recarregar os plugins

enum class Frame { Ok, Error };

Frame runFrame() {
    try {
        if (!g_app) {
            g_app = new vicemenu::App();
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
        keyboardHandlerRegister(onKeyboard);
    } else if (reason == DLL_PROCESS_DETACH && !processEnding) {
        // g_app fica para trás de propósito: soltar o DirectWrite dentro do DllMain pode travar o jogo.
        keyboardHandlerUnregister(onKeyboard);
        scriptUnregister(module);
    }
    return TRUE;
}
