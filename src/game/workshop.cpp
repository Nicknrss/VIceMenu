#include "game/workshop.h"

#include <algorithm>
#include <iterator>

#include "core/hook_extras.h"
#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

#include "game/part_lists.inc"

template <class T, size_t N>
constexpr Span<T> span(const T (&items)[N]) { return {items, N}; }

std::vector<uint32_t> partsOf(Vehicle vehicle);
Vehicle g_changed;             // o último mexido aqui
std::vector<uint32_t> g_before;  // e as peças que tinha

template <class Work>
WorkResult onVehicle(Work work) {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid()) return WorkResult::NoVehicle;
    if (!hookExtras().addVehiclePart || !hookExtras().removeVehiclePart) return WorkResult::OldHook;
    if (vehicle != g_changed) {
        g_changed = vehicle;
        g_before = partsOf(vehicle);
    }
    return work(vehicle) ? WorkResult::Done : WorkResult::Refused;
}

std::vector<uint32_t> partsOf(Vehicle vehicle) {
    std::vector<uint32_t> parts(1024);
    const int count = hookExtras().getVehicleParts ? hookExtras().getVehicleParts(vehicle, parts.data(), static_cast<int>(parts.size())) : 0;
    parts.resize(static_cast<size_t>(std::clamp(count, 0, static_cast<int>(parts.size()))));
    return parts;
}

// Tira do veículo qualquer peça da lista: sem nenhuma, vale a de fábrica.
void strip(Vehicle vehicle, Span<uint32_t> list) {
    for (const uint32_t part : partsOf(vehicle))
        if (std::find(list.begin(), list.end(), part) != list.end()) hookExtras().removeVehiclePart(vehicle, part);
}

WorkResult setLevel(Span<uint32_t> list, int index) {
    return onVehicle([&](Vehicle vehicle) {
        if (index >= 0) return hookExtras().addVehiclePart(vehicle, list[static_cast<size_t>(index)]) != FALSE;
        strip(vehicle, list);
        return true;
    });
}

}  // namespace

Span<PartModel> rims() { return span(kRims); }
Span<PartModel> tints() { return span(kTints); }
Span<PartModel> neons() { return span(kNeons); }

WorkResult paint(int slot, uint32_t rgb) {
    return onVehicle([&](Vehicle vehicle) {
        return hookExtras().vehiclePaintNearest && hookExtras().vehiclePaintNearest(vehicle, slot, rgb, nullptr, nullptr, nullptr);
    });
}

WorkResult fitPart(uint32_t part) {
    return onVehicle([&](Vehicle vehicle) { return hookExtras().addVehiclePart(vehicle, part) != FALSE; });
}

WorkResult setNeon(int index) {
    return onVehicle([&](Vehicle vehicle) {
        if (index >= 0) return hookExtras().addVehiclePart(vehicle, kNeons[index].part) != FALSE;
        for (const PartModel& neon : kNeons) hookExtras().removeVehiclePart(vehicle, neon.part);
        return true;
    });
}

// O catálogo repete os mesmos quatro motores onze vezes: bastam os quatro primeiros.
WorkResult setEngine(int level) { return setLevel(span(kEngines), level - 1); }
WorkResult setGearbox(int level) { return setLevel(span(kGearboxes), level - 1); }
// As peças 1 a 30 mudam a altura em -1 a -30 centímetros; as 31 a 60, em +1 a +30.
WorkResult setSuspension(int height) { return setLevel(span(kSuspensions), height == 0 ? -1 : height < 0 ? -height - 1 : 29 + height); }

WorkResult armour() {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid()) return WorkResult::NoVehicle;
    armourVehicle(vehicle);
    return WorkResult::Done;
}

WorkResult restoreStock() {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid() || vehicle != g_changed || g_before.empty()) return WorkResult::NoVehicle;
    dress(vehicle, SavedSet{0, 0, g_before});
    return WorkResult::Done;
}

std::optional<SavedSet> copyVehicle() {
    const Vehicle vehicle = currentVehicle();
    if (!vehicle.valid()) return std::nullopt;
    // GET_ENTITY_MODEL. O natives.h corta a chave em 32 bits, e a dos modelos tem 64.
    return SavedSet{0, vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, vehicle), partsOf(vehicle)};
}

void dress(Vehicle vehicle, const SavedSet& saved) {
    if (saved.ids.empty() || !hookExtras().addVehiclePart || !hookExtras().removeVehiclePart) return;
    const std::vector<uint32_t> now = partsOf(vehicle);
    const auto has = [](const std::vector<uint32_t>& list, uint32_t part) { return std::find(list.begin(), list.end(), part) != list.end(); };
    for (const uint32_t part : now)
        if (!has(saved.ids, part)) hookExtras().removeVehiclePart(vehicle, part);
    for (const uint32_t part : saved.ids)
        if (!has(now, part)) hookExtras().addVehiclePart(vehicle, part);
}

}  // namespace vicemenu
