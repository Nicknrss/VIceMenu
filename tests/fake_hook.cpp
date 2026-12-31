// Um ViceHook.dll de mentira, para rodar o VIceMenu.asi de verdade sem o jogo. Segue o que o SDK documenta: script em
// fibra, lista de desenho refeita a cada quadro e teclas avisadas só quando mudam.
#include "fake_hook.h"

#include <algorithm>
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
std::map<uint64_t, float> g_honor;
std::map<uint64_t, uint64_t> g_breaks;
int g_wanted, g_maxWanted = 5, g_trackersOff, g_weapons;
bool g_invincible, g_waypoint;
Vector3 g_place;
ULONGLONG g_groundAt;
bool g_noGround;
int g_water;
int64_t g_wallet = 150;
std::map<uint64_t, std::vector<uint32_t>> g_parts;
std::map<uint64_t, bool> g_objects;
std::vector<bool> g_keys(256);
uint32_t g_paint;
int g_explosions, g_savesHeld;
bool g_shooting;
float g_gravity = 9.8f;
std::vector<uint32_t> g_worn{11, 22, 33};
std::string g_plate;
float g_topSpeed = 100;
float asFloat(uint64_t cell) { float value; memcpy(&value, &cell, 4); return value; }
template <class T> void answer(T value) { memcpy(g_result, &value, sizeof(value)); }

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
        case 0xDBC5FD94E329B1B7ull: answer(g_honor[first]); break;                       // honra
        case 0x6FD083FFCF8D1155ull: g_result[0] = g_honor[first] > -11 ? 7 : g_honor[first] > -41 ? 5 : g_honor[first] > -71 ? 4 : 2; break;
        case 0x5D9D3FC0230C96F5ull: *reinterpret_cast<float*>(g_args[2]) = static_cast<float>(g_water); g_result[0] = g_water != 0; break;
        case 0x4FA3A918D3A62600ull: g_honor[first] = asFloat(g_args[1]); break;
        case 0x8E7E5529D775CC9Full: g_result[0] = g_breaks[first]; break;
        case 0xB99BA0E3611EFFBBull: g_breaks[first] = g_args[1]; break;
        case 0xF6740262543ACD06ull: g_result[0] = g_wanted; break;                       // GET_PLAYER_WANTED_LEVEL
        case 0x6D738559B1B46693ull: g_wanted = 0; break;                                 // CLEAR_PLAYER_WANTED_LEVEL
        case 0x88C97E5E37D82C5Full: g_wanted = std::min(static_cast<int>(g_args[2]), g_maxWanted); break;
        case 0x11DC91E6D75B42D3ull: g_maxWanted = static_cast<int>(first); break;        // SET_MAX_WANTED_LEVEL
        case 0x1D4867B52FB3052Eull: g_result[0] = g_maxWanted; break;
        case 0x3BD903475A3C78C9ull: if (first == g_player) g_invincible = g_args[2] != 0; break;
        case 0xBAF45734DD937C4Eull: g_trackersOff++; break;                              // remover peça
        case 0x3954A11BDFD4E440ull: g_result[0] = g_waypoint; break;
        case 0x3C0878C4D64CF2F8ull: answer(Vector3{500, 600, 0}); break;                 // _GET_WAYPOINT_COORDS
        case 0xF9F5FD94F97BC258ull: memcpy(&g_place, &g_args[2], sizeof(g_place)); break;  // SET_ENTITY_COORDS
        case 0xAD4630A3414E9FF6ull: g_result[0] = 1; break;                              // HAS_COLLISION_LOADED_AROUND_ENTITY
        case 0x9CE61954D5D63565ull:  // altura do chão: como no jogo, só responde de perto, e o prédio aparece depois da rua
            if (g_place.z > 200 || g_noGround) break;
            if (!g_groundAt) g_groundAt = GetTickCount64();
            *reinterpret_cast<float*>(g_args[2]) = GetTickCount64() - g_groundAt > 100 ? 42.f : 5.f;
            g_result[0] = 1;
            break;
        case 0x6C660BB25792A0F9ull: answer(g_place); break;  // GET_ENTITY_COORDS
        case 0x6DEF2C9A2589560Cull: g_result[0] = found != g_world.end() ? found->second.model : 0; break;  // GET_ENTITY_MODEL
        case 0xD225B15A307E896Eull: g_result[0] = found != g_world.end() && found->second.ped; break;  // IS_ENTITY_A_PED
        case 0x44C88ED01F49E127ull: g_seat = 0; break;                                  // sair do veículo
        case 0x32F80E5ECB9E97D7ull: g_result[0] = g_shooting; break;
        case 0x6256DACF8290A709ull: g_explosions++; break;
        case 0xC498B5E24B6DE1D7ull: g_result[0] = g_weapons > 0; break;
        case 0x6E7EEB7AAE3C48EAull: g_weapons--; break;
        case 0x770BD74372134FD0ull: g_result[0] = g_weapons > 0 && static_cast<uint32_t>(g_args[2]) == 0x63701876; break;
        case 0x42E65B68B32C7387ull: {                                                   // DELETE_ENTITY recebe um ponteiro
            const uint64_t gone = *reinterpret_cast<uint64_t*>(first);
            if (gone == g_seat) g_seat = 0;
            g_world.erase(gone);
            g_objects.erase(gone);
            break;
        }
    }
    return g_result;
}
static BOOL make(uint64_t model, bool ped, Entity* out) {
    for (int frame = 0; frame < 4; frame++) scriptWait(0);  // como no jogo, não é na hora
    if (g_refuse) return FALSE;
    out->a = g_nextThing++;
    g_world[out->a] = {model, ped, !ped};  // o jogo cria pessoas escondidas, e o ViceHook antes do 0.10.0 as deixa assim
    return TRUE;
}
VH_API BOOL spawnPed(uint64_t model, Vector3, float, Ped* out) { return make(model, true, out); }
VH_API BOOL spawnVehicle(uint64_t model, Vector3, float, Vehicle* out) {
    if (!make(model, false, out)) return FALSE;
    g_parts[out->a] = {1, 2, 3};
    return TRUE;
}
VH_API BOOL spawnObject(uint64_t model, Vector3, Object* out) {
    if (!make(model, true, out)) return FALSE;
    g_objects[out->a] = true;
    return TRUE;
}
VH_API int getVehicleParts(Vehicle vehicle, uint32_t* out, int cap) {
    const auto& parts = g_parts[vehicle.a];
    for (int i = 0; i < cap && i < static_cast<int>(parts.size()); i++) out[i] = parts[i];
    return static_cast<int>(parts.size());
}
VH_API BOOL addVehiclePart(Vehicle vehicle, uint32_t part) { return g_parts[vehicle.a].push_back(part), TRUE; }
VH_API BOOL removeVehiclePart(Vehicle vehicle, uint32_t part) {
    auto& parts = g_parts[vehicle.a];
    parts.erase(std::remove(parts.begin(), parts.end(), part), parts.end());
    g_trackersOff++;
    return TRUE;
}
VH_API BOOL vehiclePaintNearest(Vehicle, int slot, uint32_t rgb, uint32_t*, uint32_t*, float*) {
    if (slot == 1) g_paint = rgb;
    return TRUE;
}
VH_API uint32_t outfitSave(Ped) { return 7; }
VH_API BOOL outfitApply(Ped, uint32_t outfit) { return outfit == 7; }
VH_API void outfitRelease(uint32_t) {}
VH_API int worldGetNear(int kind, const Vector3*, float, Entity* out, int cap) {
    int count = 0;
    for (const auto& [id, thing] : g_world)
        if (thing.ped == (kind == VH_WORLD_PEDS) && !g_objects.count(id) && count++ < cap) out[count - 1].a = id;
    return count;
}
VH_API int raycast(const Vector3*, const Vector3* to, int, Entity, int, VhRayHit* hit) {
    hit->pos = *to;
    return 1;
}
VH_API BOOL worldToScreen(const Vector3*, float* x, float* y) { return *x = 0.6f, *y = 0.4f, TRUE; }
VH_API BOOL gravitySet(HMODULE, float strength) { return g_gravity = strength, TRUE; }
VH_API BOOL gravityReset(HMODULE) { return g_gravity = 9.8f, TRUE; }
VH_API uint32_t holdGameSaves(DWORD) { return g_savesHeld++, 0; }
VH_API BOOL gameInView() { return TRUE; }  // a janela do teste fica escondida, e o controle só vale com o jogo à vista
VH_API BOOL keyIsDown(int vk) { return g_keys[vk]; }
// Só um ViceHook mais novo que o do pacote tem estas três.
VH_API int64_t moneyGet(int which) { return which == 0 ? g_wallet : 0; }
VH_API BOOL moneyAdd(int which, int64_t amount) {
    if (which != 0 || g_wallet + amount < 0) return FALSE;
    g_wallet = std::min<int64_t>(g_wallet + amount, 20000);
    return TRUE;
}
// As roupas: a chave de cada peça começa pelo número dela
VH_API int pedWornKeys(Ped, VhWornKey* out, int cap) {
    for (int i = 0; i < cap && i < static_cast<int>(g_worn.size()); i++) {
        out[i] = {};
        out[i].item = g_worn[i];
        out[i].hasKey = 1;
        memcpy(out[i].key, &g_worn[i], 4);
    }
    return static_cast<int>(g_worn.size());
}
VH_API BOOL pedWornEquip(Ped, const uint8_t* key) {
    uint32_t item;
    memcpy(&item, key, 4);
    return g_worn.push_back(item), TRUE;
}
VH_API BOOL pedWornRemove(Ped, uint32_t item) { return g_worn.erase(std::remove(g_worn.begin(), g_worn.end(), item), g_worn.end()), TRUE; }
VH_API BOOL vehiclePlateSet(Vehicle, const char* text) { return g_plate = text, TRUE; }
VH_API BOOL vehicleHandlingGet(Vehicle, uint32_t field, float* value) { return *value = field == VH_HANDLING_TOP_SPEED ? g_topSpeed : 1.f, TRUE; }
VH_API BOOL vehicleHandlingSet(Vehicle, uint32_t field, float value) {
    if (field == VH_HANDLING_TOP_SPEED) g_topSpeed = value;
    return TRUE;
}
VH_API void vehicleHandlingReset(Vehicle) { g_topSpeed = 100; }
VH_API BOOL giveWeapon(Ped, uint32_t) { return g_weapons++, TRUE; }
VH_API BOOL nativeExists(uint64_t id) { return id != 0; }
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
    g_keys[vk & 255] = down != FALSE;
    for (KeyboardHandler handler : g_handlers) handler(vk, 1, 0, FALSE, FALSE, !down, !down);
}
// 0 se o jogador estiver escondido ou preso no lugar, o que seria um erro do menu.
extern "C" __declspec(dllexport) void simAltKey(int vk, BOOL down) {
    for (KeyboardHandler handler : g_handlers) handler(vk, 1, 0, FALSE, TRUE, !down, !down);
}
extern "C" __declspec(dllexport) unsigned long long simPlayerModel() {
    const Thing& me = g_world[g_player];
    return me.visible && !me.frozen ? me.model : 0;
}
extern "C" __declspec(dllexport) int simVehicles() {
    int count = 0;
    for (const auto& [id, thing] : g_world) count += !thing.ped;
    return count;
}
extern "C" __declspec(dllexport) int simPeople() { return static_cast<int>(g_world.size() - g_objects.size()) - simVehicles(); }
extern "C" __declspec(dllexport) void simSet(int what, int value) {
    if (what == kSimRefuse) g_refuse = value != 0;
    if (what == kSimStorySwap) g_player = value;
    if (what == kSimSeat) g_seat = value;
    if (what == kSimWorn) g_worn.resize(value);
    if (what == kSimWaypoint) g_waypoint = value != 0;
    if (what == kSimStars) g_wanted = value;
    if (what == kSimHeight) g_place.z = static_cast<float>(value);
    if (what == kSimWater) g_water = value;
    if (what == kSimNoGround) g_noGround = value != 0;
    if (what == kSimBreaksJason) g_breaks[0x257e5bac] = value;
    if (what == kSimShooting) g_shooting = value != 0;
    if (what == kSimHonorJason) g_honor[0x257e5bac] = static_cast<float>(value);
}
extern "C" __declspec(dllexport) int simGet(int what) {
    switch (what) {
        case kSimStars: return g_wanted;
        case kSimMaxStars: return g_maxWanted;
        case kSimHonorJason: return static_cast<int>(g_honor[0x257e5bac]);
        case kSimBreaksJason: return static_cast<int>(g_breaks[0x257e5bac]);
        case kSimHonorLucia: return static_cast<int>(g_honor[0x2fe5af54]);
        case kSimInvincible: return g_invincible;
        case kSimWallet: return static_cast<int>(g_wallet);
        case kSimTrackersOff: return g_trackersOff;
        case kSimWeapons: return g_weapons;
        case kSimHeight: return static_cast<int>(g_place.z);
        case kSimParts: return g_seat ? static_cast<int>(g_parts[g_seat].size()) : -1;
        case kSimPaint: return static_cast<int>(g_paint);
        case kSimObjects: return static_cast<int>(g_objects.size());
        case kSimPeopleShown: {
            int shown = 0;
            for (const auto& [id, thing] : g_world) shown += thing.ped && thing.visible;
            return shown;
        }
        case kSimExplosions: return g_explosions;
        case kSimGravity: return static_cast<int>(g_gravity * 10 + 0.5f);
        case kSimSavesHeld: return g_savesHeld;
        case kSimWorn: return static_cast<int>(g_worn.size());
        case kSimPlateLength: return static_cast<int>(g_plate.size());
        case kSimTopSpeed: return static_cast<int>(g_topSpeed + 0.5f);
    }
    return -1;
}
extern "C" __declspec(dllexport) int simCallCount() { return static_cast<int>(g_draw.size()); }
extern "C" __declspec(dllexport) unsigned simBlocked() { return g_blocked; }
extern "C" __declspec(dllexport) BOOL simHasText(const char* utf8) {
    for (const DrawCall& call : g_draw)
        if (call.kind == DrawCall::Text && call.text.find(utf8) != std::string::npos) return TRUE;
    return FALSE;
}
// A linha escolhida: no tema padrão, só o texto dela é branco puro.
extern "C" __declspec(dllexport) BOOL simSelected(const char* start) {
    for (const DrawCall& call : g_draw)
        if (call.kind == DrawCall::Text && call.color == 0xFFFFFFFF && call.text.rfind(start, 0) == 0) return TRUE;
    return FALSE;
}
extern "C" __declspec(dllexport) BOOL simSnapshot(const wchar_t* path, int w, int h) { return paintPng(g_draw, w, h, 1, path); }
// Só o que o menu desenhou, com fundo transparente: para as imagens do README
extern "C" __declspec(dllexport) BOOL simOverlay(const wchar_t* path, int w, int h) { return paintPng(g_draw, w, h, 0, path); }
