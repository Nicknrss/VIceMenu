// Uma página por arquivo. Cada uma só liga a interface às opções e às funções do jogo.
#pragma once
#include <string>

#include "config/cheats.h"

namespace vicemenu {

class App;
enum class VehicleResult;
enum class PeopleResult;
enum class TeleportResult;
enum class WorkResult;
class Page;

void definePages(App& app);

void defineMainPage(App& app);
void defineCharactersPage(App& app);
void defineVehiclesPage(App& app);
void defineSettingsPage(App& app);
void defineAboutPage(App& app);
void definePlayerPages(App& app);
void defineWeaponsPages(App& app);
void defineTeleportPages(App& app);
void defineWorldPage(App& app);
void defineWorkshopPages(App& app);  // e garagem
void definePeoplePages(App& app);    // e objetos, animações, roupas, piloto automático
void defineExtraPages(App& app);     // catálogos, visual, inspetor, VIce Codex, celular
void defineFunPages(App& app);       // câmera, efeitos e o que aparece na tela
void defineFinderPages(App& app);    // busca, favoritos e recentes

// Peças comuns
void cheat(App& app, Page& page, std::string label, std::string help, bool Cheats::*which);  // chave guardada
void tellOldHook(App& app);
void tellPeople(App& app, PeopleResult result, const std::string& done = {});
void tellTeleport(App& app, TeleportResult result);
void tellWork(App& app, WorkResult result, const std::string& done = {});
void pickWeather(App& app, int index);
void tellVehicle(App& app, VehicleResult result, const std::string& done);
std::string times(double value);    // "1.25x"
std::string percent(double value);  // "125%"

}  // namespace vicemenu
