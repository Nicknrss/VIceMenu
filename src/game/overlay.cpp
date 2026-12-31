#include "game/overlay.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/hook_extras.h"
#include "game/catalogs.h"
#include "game/effects.h"
#include "game/vehicles.h"
#include "natives.h"

namespace vicemenu {

namespace {
constexpr Color kWhite = 0xFFFFFFFF, kShade = 0x000000A0;

void shaded(Canvas& canvas, const std::string& text, float x, float y, float size, Color color, Align align) {
    canvas.text(text, x + 1, y + 1, size, kShade, align);
    canvas.text(text, x, y, size, color, align);
}
}  // namespace

void Overlay::draw(Canvas& canvas, const Cheats& want, const Look& look, double dt) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me)) return;
    const float w = canvas.width(), h = canvas.height(), unit = h / 1080 * look.scale;
    char text[96];
    if (want.markPeople) marks(canvas, VH_WORLD_PEDS, look);
    if (want.markVehicles) marks(canvas, VH_WORLD_VEHICLES, look);
    if (want.guide >= 0) guide(canvas, want.guide, look);
    if (want.radar) radar(canvas, look);
    if (want.crosshair) {
        const float x = std::round(w / 2), y = std::round(h / 2), arm = std::round(7 * unit), line = std::max(2.f, std::round(2 * unit));
        canvas.rect(x - arm, y - line / 2, arm * 2, line, kWhite);
        canvas.rect(x - line / 2, y - arm, line, arm * 2, kWhite);
    }
    if (want.speedometer) {
        const Vehicle vehicle = vehicleOf(me);
        if (vehicle.valid()) {
            const float speed = ENTITY::GET_ENTITY_SPEED(vehicle) * 3.6f;
            const float x = w - 40 * unit, y = h - 150 * unit;
            snprintf(text, sizeof(text), "%.0f", speed);
            shaded(canvas, text, x, y, 64 * unit, kWhite, Align::Right);
            shaded(canvas, "km/h", x, y + 72 * unit, 22 * unit, look.theme->accent, Align::Right);
        }
    }
    if (want.infoPanel) {
        if (dt > 0) fps_ = fps_ > 0 ? fps_ * 0.95 + 0.05 / dt : 1 / dt;
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
        float y = canvas.height() * 0.72f;  // abaixo dos avisos e do radar
        const auto line = [&] {
            shaded(canvas, text, w - 24 * unit, y, 20 * unit, kWhite, Align::Right);
            y += 26 * unit;
        };
        snprintf(text, sizeof(text), "%.0f FPS", fps_);
        line();
        snprintf(text, sizeof(text), "X %.1f   Y %.1f   Z %.1f", at.x, at.y, at.z);
        line();
        snprintf(text, sizeof(text), "%02d:%02d", clockHour(), CLOCK::GET_CLOCK_MINUTES());
        line();
    }
}

// O guia só tem a posição no mapa: a altura usada é a do jogador.
void Overlay::guide(Canvas& canvas, int kind, const Look& look) {
    if (!hookExtras().worldToScreen) return;
    const Vector3 from = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
    const float unit = canvas.height() / 1080 * look.scale;
    int shown = 0;
    for (const CodexPlace& place : codexPlaces()) {
        const float away = place.kind == kind ? std::hypot(place.x - from.x, place.y - from.y) : 1000.f;
        const Vector3 at{place.x, place.y, from.z + 1};
        float x = 0, y = 0;
        if (away > 400 || !hookExtras().worldToScreen(&at, &x, &y)) continue;
        const float dot = std::max(6.f, std::round(10 * unit));
        x = std::round(x * canvas.width());
        y = std::round(y * canvas.height());
        canvas.rect(x - dot / 2, y - dot / 2, dot, dot, look.theme->cool);
        shaded(canvas, std::string(place.name) + "  " + std::to_string(static_cast<int>(away)) + " m", x, y - 28 * unit, 17 * unit, kWhite, Align::Center);
        if (++shown == 20) return;
    }
}

void Overlay::radar(Canvas& canvas, const Look& look) {
    if (!hookExtras().worldGetNear) return;
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 from = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const float unit = canvas.height() / 1080 * look.scale, half = std::round(110 * unit), reach = 100;
    const float cx = std::round(canvas.width() - half - 32 * unit), cy = std::round(canvas.height() / 2);
    canvas.round(cx - half, cy - half, half * 2, half * 2, half, 0x0D0B1FB0);
    // O norte do radar é para onde a câmera olha.
    const float turn = CAM::GET_GAMEPLAY_CAM_ROT(2).z, c = std::cos(turn), s = std::sin(turn);
    for (const int kind : {VH_WORLD_VEHICLES, VH_WORLD_PEDS}) {
        Entity found[64];
        const int count = std::min(hookExtras().worldGetNear(kind, &from, reach, found, 64), 64);
        for (int i = 0; i < count; i++) {
            if (found[i] == me) continue;
            const Vector3 at = ENTITY::GET_ENTITY_COORDS(found[i], FALSE);
            const float x = at.x - from.x, y = at.y - from.y;
            if (x * x + y * y > reach * reach) continue;
            const float dot = std::max(3.f, std::round((kind == VH_WORLD_PEDS ? 5 : 8) * unit));
            canvas.rect(std::round(cx + (x * c + y * s) / reach * (half - dot) - dot / 2), std::round(cy - (y * c - x * s) / reach * (half - dot) - dot / 2), dot, dot,
                        kind == VH_WORLD_PEDS ? look.theme->accent : look.theme->cool);
        }
    }
    const float dot = std::max(4.f, std::round(8 * unit));
    canvas.rect(cx - dot / 2, cy - dot / 2, dot, dot, kWhite);
}

void Overlay::marks(Canvas& canvas, int kind, const Look& look) {
    if (!hookExtras().worldGetNear || !hookExtras().worldToScreen) return;
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 from = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    Entity found[48];
    const int count = std::min(hookExtras().worldGetNear(kind, &from, 120.f, found, 48), 48);
    const float unit = canvas.height() / 1080 * look.scale;
    for (int i = 0; i < count; i++) {
        if (found[i] == me || found[i] == vehicleOf(me)) continue;
        Vector3 at = ENTITY::GET_ENTITY_COORDS(found[i], FALSE);
        at.z += 1.1f;
        float x = 0, y = 0;
        if (!hookExtras().worldToScreen(&at, &x, &y)) continue;
        const float away = std::sqrt((at.x - from.x) * (at.x - from.x) + (at.y - from.y) * (at.y - from.y) + (at.z - from.z) * (at.z - from.z));
        const float dot = std::max(4.f, std::round(6 * unit));
        x = std::round(x * canvas.width());
        y = std::round(y * canvas.height());
        canvas.rect(x - dot / 2, y - dot / 2, dot, dot, look.theme->accent);
        char text[24];
        snprintf(text, sizeof(text), "%.0f m", away);
        shaded(canvas, text, x, y - 24 * unit, 16 * unit, kWhite, Align::Center);
    }
}

}  // namespace vicemenu
