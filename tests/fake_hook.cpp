// Um ViceHook.dll de mentira, para rodar o VIceMenu.asi de verdade sem o jogo. Segue o que o SDK documenta: script em
// fibra, lista de desenho refeita a cada quadro e teclas avisadas só quando mudam.
#include "fake_hook.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "main.h"
#include "painter.h"
#include "ui/text_metrics.h"

namespace {

struct Script { HMODULE module; void (*main)(); void* fiber = nullptr; ULONGLONG wakeAt = 0; };
std::vector<Script*> g_scripts;
std::vector<KeyboardHandler> g_handlers;
std::vector<DrawCall> g_draw;
std::vector<std::string> g_textures;
Script* g_current;
void* g_mainFiber;
uint32_t g_blocked;
uint64_t g_result[16];

// O bastante do jogo para trocar de personagem e criar veículos.
struct Thing { uint64_t model; bool ped, visible = true, frozen = false; };
std::map<uint64_t, Thing> g_world{{1, {0x6B13B6B43F959856ull, true}}, {2, {0xFBF1DAE41545B75Dull, true}}};
uint64_t g_player = 1, g_nextThing = 10, g_seat, g_native;
std::vector<uint64_t> g_args;
bool g_refuse;

std::filesystem::path folder() {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(GetModuleHandleW(L"ViceHook.dll"), path, MAX_PATH);
    return std::filesystem::path(path).parent_path();
}

void WINAPI entry(void* script) {
    static_cast<Script*>(script)->main();
    for (;;) SwitchToFiber(g_mainFiber);
}

}  // namespace

VH_API void scriptRegister(HMODULE module, void (*main)()) { g_scripts.push_back(new Script{module, main}); }
VH_API void scriptUnregister(HMODULE module) {
    for (size_t i = g_scripts.size(); i-- > 0;) {
        if (g_scripts[i]->module != module) continue;
        if (g_scripts[i]->fiber) DeleteFiber(g_scripts[i]->fiber);
        delete g_scripts[i];
        g_scripts.erase(g_scripts.begin() + i);
    }
}
VH_API void scriptWait(DWORD ms) {
    g_current->wakeAt = GetTickCount64() + ms;
    SwitchToFiber(g_mainFiber);
}
VH_API void nativeInit(uint64_t id) {
    g_native = id;
    g_args.clear();
}
VH_API void nativePush64(uint64_t cell) { g_args.push_back(cell); }
VH_API uint64_t* nativeCall() {
    memset(g_result, 0, sizeof(g_result));
    const uint64_t first = g_args.empty() ? 0 : g_args[0];
    const auto found = g_world.find(first);
    switch (g_native) {
        case 0x6471F11FF69D8A77ull: g_result[0] = g_player; break;                      // PLAYER_PED_ID
        case 0xD1F0E9882BD42914ull: g_result[0] = found != g_world.end(); break;        // DOES_ENTITY_EXIST
        case 0xE2DA35F466854298ull: g_result[0] = first == g_player && g_seat; break;   // IS_PED_IN_ANY_VEHICLE
        case 0xE5D157829F6B52FEull: g_result[0] = g_seat; break;                        // GET_VEHICLE_PED_IS_USING
        case 0x61E3F9C208A4F29Dull: g_seat = g_args[2]; break;                          // SET_PED_INTO_VEHICLE
        case 0x0AB768C90340657Cull: g_player = g_args[1]; g_result[0] = 1; break;       // CHANGE_PLAYER_PED
        case 0x37B27ED0E86B4B03ull: if (found != g_world.end()) found->second.visible = g_args[2] != 0; break;
        case 0x294E68AB82610485ull: if (found != g_world.end()) found->second.frozen = g_args[2] != 0; break;
        case 0x42E65B68B32C7387ull: {                                                   // DELETE_ENTITY recebe um ponteiro
            const uint64_t gone = *reinterpret_cast<uint64_t*>(first);
            if (gone == g_seat) g_seat = 0;
            g_world.erase(gone);
            break;
        }
    }
    return g_result;
}
static BOOL make(uint64_t model, bool ped, Entity* out) {
    for (int frame = 0; frame < 4; frame++) scriptWait(0);  // como no jogo, não é na hora
    if (g_refuse) return FALSE;
    out->a = g_nextThing++;
    g_world[out->a] = {model, ped};
    return TRUE;
}
VH_API BOOL spawnPed(uint64_t model, Vector3, float, Ped* out) { return make(model, true, out); }
VH_API BOOL spawnVehicle(uint64_t model, Vector3, float, Vehicle* out) { return make(model, false, out); }
VH_API BOOL nativeExists(uint64_t) { return FALSE; }
VH_API void keyboardHandlerRegister(KeyboardHandler handler) { g_handlers.push_back(handler); }
VH_API void keyboardHandlerUnregister(KeyboardHandler handler) {
    for (size_t i = g_handlers.size(); i-- > 0;)
        if (g_handlers[i] == handler) g_handlers.erase(g_handlers.begin() + i);
}
VH_API void blockGameInput(uint32_t what) { g_blocked |= what; }
VH_API void drawRect(float x, float y, float w, float h, uint32_t rgba) {
    if (rgba & 0xFF) g_draw.push_back({DrawCall::Rect, x, y, w, h, rgba, 0, 1, {}});
}
VH_API void drawText(const char* utf8, float x, float y, float size, uint32_t rgba, int align) {
    if (rgba & 0xFF) g_draw.push_back({DrawCall::Text, x, y, 0, size, rgba, align, 1, utf8});
}
VH_API int createTexture(const char* path) {
    if (GetFileAttributesW(vicemenu::widen(path).c_str()) == INVALID_FILE_ATTRIBUTES) return -1;
    g_textures.push_back(path);
    return static_cast<int>(g_textures.size()) - 1;
}
VH_API void drawImage(int texture, float x, float y, float w, float h, float opacity) {
    if (texture >= 0) g_draw.push_back({DrawCall::Image, x, y, w, h, 0, 0, opacity, g_textures[texture]});
}
VH_API void showNotification(const char*) {}
VH_API uint32_t getGameVersion() { return 1794606036; }
VH_API uint32_t getHookVersion() { return 0x000302; }
VH_API void* getGameBase() { return nullptr; }
VH_API void logLine(const char* utf8) {
    if (FILE* file = _wfsopen((folder() / L"ViceHook.log").c_str(), L"ab", _SH_DENYNO)) {
        fprintf(file, "%s\n", utf8);
        fclose(file);
    }
}

extern "C" __declspec(dllexport) void simFrame() {
    if (!g_mainFiber) g_mainFiber = ConvertThreadToFiber(nullptr);
    g_draw.clear();
    g_blocked = 0;
    for (Script* script : g_scripts) {
        if (GetTickCount64() < script->wakeAt) continue;
        if (!script->fiber) script->fiber = CreateFiber(1 << 20, entry, script);
        g_current = script;
        SwitchToFiber(script->fiber);
    }
}
extern "C" __declspec(dllexport) void simKey(int vk, BOOL down) {
    for (KeyboardHandler handler : g_handlers) handler(vk, 1, 0, FALSE, FALSE, !down, !down);
}
// 0 se o jogador estiver escondido ou preso no lugar, o que seria um erro do menu.
extern "C" __declspec(dllexport) unsigned long long simPlayerModel() {
    const Thing& me = g_world[g_player];
    return me.visible && !me.frozen ? me.model : 0;
}
extern "C" __declspec(dllexport) int simVehicles() {
    int count = 0;
    for (const auto& [id, thing] : g_world) count += !thing.ped;
    return count;
}
extern "C" __declspec(dllexport) int simPeople() { return static_cast<int>(g_world.size()) - simVehicles(); }
extern "C" __declspec(dllexport) void simSet(int what, int value) {
    if (what == kSimRefuse) g_refuse = value != 0;
    if (what == kSimStorySwap) g_player = value;
    if (what == kSimSeat) g_seat = value;
}
extern "C" __declspec(dllexport) int simCallCount() { return static_cast<int>(g_draw.size()); }
extern "C" __declspec(dllexport) unsigned simBlocked() { return g_blocked; }
extern "C" __declspec(dllexport) BOOL simHasText(const char* utf8) {
    for (const DrawCall& call : g_draw)
        if (call.kind == DrawCall::Text && call.text.find(utf8) != std::string::npos) return TRUE;
    return FALSE;
}
extern "C" __declspec(dllexport) BOOL simSnapshot(const wchar_t* path, int w, int h) { return paintPng(g_draw, w, h, 1, path); }
