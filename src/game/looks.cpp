#include "game/looks.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "core/hook_extras.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {
std::vector<VhWornKey> keysOf(Ped ped) {
    std::vector<VhWornKey> pieces(128);
    const int count = hookExtras().pedWornKeys ? hookExtras().pedWornKeys(ped, pieces.data(), static_cast<int>(pieces.size())) : 0;
    pieces.resize(static_cast<size_t>(std::clamp(count, 0, static_cast<int>(pieces.size()))));
    return pieces;
}
}  // namespace

std::vector<WornPiece> wornPieces(Ped ped) {
    std::vector<WornPiece> out;
    for (const VhWornKey& piece : keysOf(ped)) out.push_back({piece.item, piece.category});
    return out;
}

bool takeOff(Ped ped, uint32_t item) { return hookExtras().pedWornRemove && hookExtras().pedWornRemove(ped, item); }

std::optional<SavedSet> copyLook(Ped ped) {
    SavedSet look{0, vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, ped), {}};  // GET_ENTITY_MODEL, com os 64 bits
    for (const VhWornKey& piece : keysOf(ped)) {
        if (!piece.hasKey) continue;
        uint32_t words[3];
        memcpy(words, piece.key, sizeof(words));
        look.ids.insert(look.ids.end(), words, words + 3);
    }
    if (look.ids.empty()) return std::nullopt;
    return look;
}

int wearLook(Ped ped, const SavedSet& look) {
    if (!hookExtras().pedWornEquip || !hookExtras().pedWornRemove) return -1;
    std::vector<uint32_t> wanted;  // a chave começa pelo item
    for (size_t i = 0; i + 2 < look.ids.size(); i += 3) wanted.push_back(look.ids[i]);
    std::vector<uint32_t> now;
    for (const VhWornKey& piece : keysOf(ped)) {
        if (std::find(wanted.begin(), wanted.end(), piece.item) != wanted.end()) now.push_back(piece.item);
        else hookExtras().pedWornRemove(ped, piece.item);
    }
    int worn = 0;
    for (size_t i = 0; i + 2 < look.ids.size(); i += 3) {
        uint8_t key[12];
        memcpy(key, &look.ids[i], sizeof(key));
        worn += std::find(now.begin(), now.end(), look.ids[i]) != now.end() || hookExtras().pedWornEquip(ped, key);
    }
    return worn;
}

bool playClip(Ped ped, const char* folderAndClip) {
    const std::string text = folderAndClip;
    const size_t bar = text.find('|');
    const uint32_t ids[] = {joaat(text.substr(0, bar)), joaat(text.substr(bar + 1))};
    const int folder = static_cast<int>(ids[0]);
    STREAMING::REQUEST_ANIM_DICT(folder);
    for (int i = 0; i < 30 && !STREAMING::HAS_ANIM_DICT_LOADED(folder); i++) scriptWait(100);
    if (!STREAMING::HAS_ANIM_DICT_LOADED(folder)) return false;
    // O bloco de opções que os scripts do jogo passam a PLAY_ENTITY_SCRIPTED_ANIM; as posições vêm do ViceHook (MIT).
    alignas(16) uint8_t block[0x100] = {};
    const auto put = [&block](int at, const void* value, size_t bytes) { memcpy(block + 8 + at, value, bytes); };
    const float one = 1, blend = 0.125f, off = -1;
    const int32_t forever = -1;
    const uint64_t flags[] = {1, 1, 0x8000};
    put(0, ids, sizeof(ids));
    put(12, &one, 4);
    put(16, &one, 4);
    put(24, &blend, 4);
    put(28, &blend, 4);
    put(32, &forever, 4);
    put(48, flags, sizeof(flags));
    put(72, &off, 4);
    TASK::CLEAR_PED_TASKS(ped, TRUE, FALSE);
    TASK::PLAY_ENTITY_SCRIPTED_ANIM(ped, reinterpret_cast<Any>(block));
    return true;
}

}  // namespace vicemenu
