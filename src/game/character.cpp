// O caminho vem da documentação do ViceHook (docs/research/player-model.md): SET_PLAYER_MODEL não faz nada nesta versão do jogo;
// o que funciona é criar a pessoa e passar o jogador para ela, como o próprio jogo faz ao alternar Jason e Lucia.
#include "game/character.h"

#include <windows.h>

#include <cstdio>

#include "natives.h"

namespace vicemenu {

namespace {

// O ViceHook descarrega o .asi ao recarregar os plugins. As referências ficam no ambiente do processo, que sobrevive.
constexpr wchar_t kMemory[] = L"VICEMENU_CHARACTER";

bool exists(Entity entity) { return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity); }

// Fora de cena, mas vivo: escondido, sem colisão e parado.
void park(Ped ped, bool parked) {
    ENTITY::SET_ENTITY_VISIBLE(ped, !parked);
    ENTITY::SET_ENTITY_COLLISION(ped, !parked, TRUE, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(ped, parked);
    ENTITY::SET_ENTITY_INVINCIBLE(ped, parked);
}

void remove(Ped ped) {
    if (!exists(ped)) return;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(ped, TRUE, TRUE);
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&ped));
}

bool play(Ped ped) {
    // CHANGE_PLAYER_PED, sem nome na NativeDB. Os argumentos são os que o jogo usa.
    _UNNAMED::_0x0AB768C90340657C(PLAYER::GET_PLAYER_INDEX(), ped, FALSE, TRUE, FALSE);
    for (int frame = 0; frame < 10; frame++) {
        if (PLAYER::PLAYER_PED_ID() == ped) return true;
        scriptWait(0);
    }
    return PLAYER::PLAYER_PED_ID() == ped;
}

}  // namespace

Character::Character() {
    wchar_t text[80] = {};
    GetEnvironmentVariableW(kMemory, text, 80);
    if (swscanf_s(text, L"%llx %llx %llx %llx", &own_.a, &own_.b, &model_.a, &model_.b) != 4) own_ = model_ = {};
}

void Character::remember() {
    wchar_t text[80];
    swprintf_s(text, L"%llx %llx %llx %llx", own_.a, own_.b, model_.a, model_.b);
    SetEnvironmentVariableW(kMemory, text);
}

void Character::forget() {
    own_ = model_ = {};
    SetEnvironmentVariableW(kMemory, nullptr);
}

SwapResult Character::become(uint64_t model) {
    watch();
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return SwapResult::NoPlayer;
    if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return SwapResult::InVehicle;

    const Vector3 place = ENTITY::GET_ENTITY_COORDS(me, TRUE);
    const float heading = ENTITY::GET_ENTITY_HEADING(me);
    park(me, true);
    Ped next;
    const bool made = spawnPed(model, place, heading, &next);
    // O jogo cria pessoas escondidas, e só o ViceHook 0.10.0 em diante as mostra. Sem isto, o jogador ficava invisível.
    if (made) ENTITY::SET_ENTITY_VISIBLE(next, TRUE);
    // Criar leva alguns quadros: nesse meio-tempo o jogo pode ter trocado o jogador.
    if (!made || PLAYER::PLAYER_PED_ID() != me || !play(next)) {
        if (made) remove(next);
        if (exists(me)) park(me, false);
        return made ? SwapResult::NotSwapped : SwapResult::Refused;
    }
    if (own_.valid()) remove(me);  // era outro modelo; o personagem original continua guardado
    else own_ = me;
    model_ = next;
    remember();
    ENTITY::SET_ENTITY_VISIBLE(next, TRUE);  // de novo, já como jogador
    return SwapResult::Done;
}

SwapResult Character::goBack() {
    watch();
    if (!own_.valid()) return SwapResult::Done;
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!exists(own_)) return SwapResult::OwnGone;
    if (!exists(me) || ENTITY::IS_ENTITY_DEAD(me)) return SwapResult::NoPlayer;
    if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return SwapResult::InVehicle;

    const Vector3 place = ENTITY::GET_ENTITY_COORDS(me, TRUE);
    const float heading = ENTITY::GET_ENTITY_HEADING(me);
    park(me, true);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(own_, place, FALSE, FALSE, FALSE, 0);
    ENTITY::SET_ENTITY_HEADING(own_, heading);
    park(own_, false);
    if (!play(own_)) {
        park(own_, true);
        park(me, false);
        return SwapResult::NotSwapped;
    }
    remove(me);
    forget();
    return SwapResult::Done;
}

void Character::watch() {
    if (!own_.valid()) return;
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || me == model_) return;
    // O jogo pôs o jogador em outra pessoa. O modelo não serve mais; o original fica por conta do jogo.
    remove(model_);
    if (me == own_) park(own_, false);
    forget();
}

}  // namespace vicemenu
