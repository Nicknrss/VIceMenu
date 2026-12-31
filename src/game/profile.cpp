// As quatro natives e as faixas da nota vêm do Honor Editor, de noburu (MIT, https://github.com/noburuboer/gta6-honor-editor),
// que as conferiu no jogo 1.0.2.1. A nota vai de -100 a 4; com 3 pontos de ruptura, o perfil é irrecuperável.
#include "game/profile.h"

#include <cmath>

#include "game/weapons.h"
#include "natives.h"

namespace vicemenu {

namespace {

struct Level { float score; int breaks; };
constexpr Level kLevels[] = {{0, 0}, {4, 0}, {-25, 0}, {-55, 0}, {-85, 0}, {-100, 3}};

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

void Profile::setScore(Lead who, float score) {
    held_[static_cast<int>(who)] = Tier::Game;
    if (readBreaks(id(who)) >= 3) writeBreaks(id(who), 0);  // senão a nota nova não apareceria
    writeScore(id(who), score);
}

Tier Profile::shown(Lead who) const {
    if (readBreaks(id(who)) >= 3) return Tier::Irredeemable;
    const float now = score(who);
    return now >= -10 ? Tier::Professional : now >= -40 ? Tier::Hardened : now >= -70 ? Tier::Violent : Tier::Psycho;
}

void Profile::hold(Lead who, Tier tier) {
    held_[static_cast<int>(who)] = tier;
    write(who);
}

void Profile::write(Lead who) const {
    const Tier tier = held(who);
    if (tier == Tier::Game) return;
    const Level& level = kLevels[static_cast<int>(tier)];
    if (std::fabs(readScore(id(who)) - level.score) > 0.001f) writeScore(id(who), level.score);
    if (readBreaks(id(who)) != level.breaks) writeBreaks(id(who), level.breaks);
}

void Profile::tick() {
    write(Lead::Jason);
    write(Lead::Lucia);
}

}  // namespace vicemenu
