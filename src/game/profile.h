// O perfil criminal (a honra) do Jason e da Lucia, cada um com o seu.
#pragma once

namespace vicemenu {

enum class Lead { Jason, Lucia };
enum class Tier { Professional, Hardened, Violent, Psycho, Irredeemable, Count };

class Profile {
public:
    static constexpr int kMinScore = -100, kMaxScore = 10;

    Tier shown(Lead who) const;       // o que o jogo tem agora
    bool set(Lead who, Tier tier);    // na hora; false se o jogo não aceitou
    float score(Lead who) const;
    void setScore(Lead who, float score);
    bool locked(Lead who) const { return locks_[static_cast<int>(who)].on; }
    void lock(Lead who, bool on);     // no que o personagem tem agora; uma mudança feita aqui passa a ser a travada
    void tick(double now);

private:
    struct Lock { bool on = false; float score = 0; int breaks = 0; };
    Lock locks_[2];
    double checkAt_ = 0;
};

}  // namespace vicemenu
