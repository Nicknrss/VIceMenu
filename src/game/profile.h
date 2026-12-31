// O perfil criminal (a honra) do Jason e da Lucia, cada um com o seu.
#pragma once

namespace vicemenu {

enum class Lead { Jason, Lucia };
enum class Tier { Game, Professional, Hardened, Violent, Psycho, Irredeemable, Count };  // Game: o jogo decide

class Profile {
public:
    static constexpr int kMinScore = -100, kMaxScore = 4;

    Tier held(Lead who) const { return held_[static_cast<int>(who)]; }
    void hold(Lead who, Tier tier);  // o nível escolhido fica até trocar
    float score(Lead who) const;
    void setScore(Lead who, float score);  // uma vez só; solta o nível preso
    Tier shown(Lead who) const;            // o que o jogo mostra agora
    void tick();

private:
    void write(Lead who) const;
    Tier held_[2] = {Tier::Game, Tier::Game};
};

}  // namespace vicemenu
