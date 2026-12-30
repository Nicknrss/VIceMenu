// Os personagens e veículos que o menu oferece. Não depende do jogo nem do ViceHook.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vicemenu {

template <class T>
struct Span {
    const T* first;
    size_t count;
    const T* begin() const { return first; }
    const T* end() const { return first + count; }
    size_t size() const { return count; }
    const T& operator[](size_t i) const { return first[i]; }
};

enum class VehicleGroup { Super, Sports, Muscle, Coupes, Sedans, Suvs, Pickups, Vans, Bikes, Utility, Trucks, Emergency, Military, Aircraft, Watercraft, Trailers, Count };

struct VehicleModel { int group; const char* model; const char* name; const char* make; };
struct PersonModel { const char* model; const char* name; };

Span<VehicleModel> vehicleModels();          // em ordem de grupo e de nome
Span<PersonModel> knownPeople();             // os que todo mundo procura
Span<PersonModel> storyPeople();             // o resto da história, de A a Z
Span<const char*> streetPeople();            // pedestres, sem nome próprio

// A chave de 64 bits do jogo: a metade baixa do MurmurHash3 x64_128, semente 0, do nome em minúsculas.
uint64_t modelKey(std::string_view name);

}  // namespace vicemenu
