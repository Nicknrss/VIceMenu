#include "game/places.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vicemenu {

std::vector<Place> readPlaces(std::string_view text) {
    std::vector<Place> out;
    while (!text.empty()) {
        const size_t end = text.find('\n');
        const std::string line(text.substr(0, end));
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        Place p{};
        if (sscanf_s(line.c_str(), "%d=%f %f %f %f", &p.number, &p.x, &p.y, &p.z, &p.heading) != 5) continue;
        if (p.number > 0 && std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(p.heading)) out.push_back(p);
    }
    return out;
}

std::string writePlaces(const std::vector<Place>& places) {
    std::string out;
    for (const Place& p : places) {
        char line[128];
        snprintf(line, sizeof(line), "%d=%.3f %.3f %.3f %.3f\n", p.number, p.x, p.y, p.z, p.heading);
        out += line;
    }
    return out;
}

int nextPlaceNumber(const std::vector<Place>& places) {
    int last = 0;
    for (const Place& p : places) last = std::max(last, p.number);
    return last + 1;
}

}  // namespace vicemenu
