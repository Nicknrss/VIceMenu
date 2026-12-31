// Como o menu lê, muda e trava o perfil segue o Bogdy Menu, de ByBogdy (MIT, ver third_party/bogdy-menu-LICENSE).
// As quatro natives e as faixas da nota vêm do Honor Editor, de noburu (MIT, https://github.com/noburuboer/gta6-honor-editor),
// que as conferiu no jogo 1.0.2.1. A nota vai de -100 a 10; com 3 pontos de ruptura, o perfil é irrecuperável.
#include "game/profile.h"

#include <cmath>

#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

constexpr int kBroken = 3;  // pontos de ruptura do irrecuperável
constexpr uint64_t kReadTier = 0x6FD083FFCF8D1155ull;
constexpr float kScores[] = {0, -26, -56, -85};

Hash id(Lead who) { return joaat(who == Lead::Jason ? "jason" : "lucia"); }
float readScore(Hash who) { return vh::invoke<float>(0xDBC5FD94E329B1B7ull, who); }
void writeScore(Hash who, float score) { vh::invoke<void>(0x4FA3A918D3A62600ull, who, score); }
int readBreaks(Hash who) { return vh::invoke<int>(0x8E7E5529D775CC9Full, who); }
void writeBreaks(Hash who, int count) { vh::invoke<void>(0xB99BA0E3611EFFBBull, who, count); }

}  // namespace

float Profile::score(Lead who) const {
    const float now = readScore(id(who));
    return std::isfinite(now) ? now : 0;
}

Tier Profile::shown(Lead who) const {
    if (readBreaks(id(who)) >= kBroken) return Tier::Irredeemable;
    // O perfil que o próprio jogo mostra; a nota só decide se ele não responder
    static const bool known = nativeExists(kReadTier) != FALSE;
    if (known) switch (vh::invoke<int>(kReadTier, id(who))) {
        case 7: return Tier::Professional;
        case 5: return Tier::Hardened;
        case 4: return Tier::Violent;
        case 2: return Tier::Psycho;
    }
    const float now = score(who);
    return now > -11 ? Tier::Professional : now > -41 ? Tier::Hardened : now > -71 ? Tier::Violent : Tier::Psycho;
}

bool Profile::set(Lead who, Tier tier) {
    if (tier == Tier::Irredeemable) {
        writeBreaks(id(who), kBroken);
    } else {
        // Primeiro a ruptura: enquanto ela vale, o jogo não mostra a nota nova.
        if (readBreaks(id(who)) != 0) writeBreaks(id(who), 0);
        writeScore(id(who), kScores[static_cast<int>(tier)]);
    }
    if (locked(who)) lock(who, true);
    return shown(who) == tier;
}

void Profile::setScore(Lead who, float score) {
    if (readBreaks(id(who)) >= kBroken) writeBreaks(id(who), 0);
    writeScore(id(who), score);
    if (locked(who)) lock(who, true);
}

void Profile::lock(Lead who, bool on) { locks_[static_cast<int>(who)] = {on, score(who), readBreaks(id(who))}; }

void Profile::tick(double now) {
    if (now < checkAt_) return;
    checkAt_ = now + 1;
    for (const Lead who : {Lead::Jason, Lead::Lucia}) {
        const Lock& kept = locks_[static_cast<int>(who)];
        if (!kept.on) continue;
        if (readBreaks(id(who)) != kept.breaks) writeBreaks(id(who), kept.breaks);
        if (std::fabs(readScore(id(who)) - kept.score) >= 0.5f) writeScore(id(who), kept.score);
    }
}

}  // namespace vicemenu
