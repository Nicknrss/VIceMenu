#include "game/models.h"

#include <cstring>
#include <iterator>

namespace vicemenu {

namespace {
#include "game/model_lists.inc"

uint64_t rotate(uint64_t v, int by) { return (v << by) | (v >> (64 - by)); }

uint64_t finish(uint64_t v) {
    v = (v ^ (v >> 33)) * 0xff51afd7ed558ccdull;
    v = (v ^ (v >> 33)) * 0xc4ceb9fe1a85ec53ull;
    return v ^ (v >> 33);
}
}  // namespace

Span<VehicleModel> vehicleModels() { return {kVehicles, std::size(kVehicles)}; }
Span<PersonModel> knownPeople() { return {kKnownPeople, std::size(kKnownPeople)}; }
Span<PersonModel> storyPeople() { return {kStoryPeople, std::size(kStoryPeople)}; }
Span<const char*> streetPeople() { return {kStreetPeople, std::size(kStreetPeople)}; }

uint64_t modelKey(std::string_view name) {
    constexpr uint64_t c1 = 0x87c37b91114253d5ull, c2 = 0x4cf5ad432745937full;
    auto mix1 = [](uint64_t k) { return rotate(k * c1, 31) * c2; };
    auto mix2 = [](uint64_t k) { return rotate(k * c2, 33) * c1; };
    uint64_t h1 = 0, h2 = 0;
    // O último bloco, completado com zeros, segue as mesmas contas sem a mistura final.
    for (size_t at = 0; at < name.size(); at += 16) {
        char block[16] = {};
        const size_t size = name.size() - at < 16 ? name.size() - at : 16;
        for (size_t i = 0; i < size; i++) block[i] = name[at + i] >= 'A' && name[at + i] <= 'Z' ? name[at + i] + 32 : name[at + i];
        uint64_t k[2];
        std::memcpy(k, block, 16);
        h1 ^= mix1(k[0]);
        h2 ^= size == 16 ? 0 : mix2(k[1]);
        if (size < 16) break;
        h1 = (rotate(h1, 27) + h2) * 5 + 0x52dce729;
        h2 ^= mix2(k[1]);
        h2 = (rotate(h2, 31) + h1) * 5 + 0x38495ab5;
    }
    h1 ^= name.size();
    h2 ^= name.size();
    h1 += h2;
    h2 += h1;
    return finish(h1) + finish(h2);
}

}  // namespace vicemenu
