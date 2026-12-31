// Modos de arma, voo, câmeras e efeitos no mundo. Numa fibra só deles, porque alguns criam coisas e esperam o jogo.
#pragma once
#include <vector>

#include "config/cheats.h"
#include "main.h"

namespace vicemenu {

enum class GunMode { Normal, Explosive, Push, Lift, Freeze, Fire, Delete, TeleportTo, Vehicle, Money, Count };
enum class Disaster { None, Meteors, Tornado, Earthquake, BlackHole, Zombies, CarRain, Riot, Panic, PeopleRain, Count };
enum class CameraMode { Normal, FirstPerson, Fly, Free, Cinema, Count };

class Powers {
public:
    // `typing`: o menu está aberto, e as teclas são dele.
    void tick(const Cheats& want, double now, double dt, bool typing);
    int made() const { return static_cast<int>(made_.size()); }

private:
    void gun(GunMode mode, double now, double dt);
    void camera(CameraMode mode, double now, double dt, bool typing);
    void leaveCamera(CameraMode mode);
    void disaster(Disaster kind, double now);
    void keep(Entity entity, double until);
    void clear(double now, bool all);
    void tricks(const Cheats& want, double now, bool typing);

    struct Made { Entity entity; double until; };
    std::vector<Made> made_;
    std::vector<Ped> zombies_;
    Entity held_, flying_;
    double nextShot_ = 0, nextEvent_ = 0, cutAt_ = 0;
    CameraMode cameraMode_ = CameraMode::Normal;
    Disaster disaster_ = Disaster::None;
    Vector3 cameraAt_, centre_;
    int camera_ = 0;
    double gravity_ = 9.8;
    bool night_ = false, heat_ = false, aimSet_ = false, copsOff_ = false;
    Ped rival_;
    int rivalHealth_ = 0, ownHealth_ = 0;
    Ped sturdy_;
    double airSince_ = 0, fieldAt_ = 0, slowAt_ = 0, hopAt_ = 0, wind_ = -1;
    int64_t wallet_ = -1, bank_ = -1;
};

}  // namespace vicemenu
