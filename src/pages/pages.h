// Uma página por arquivo. Cada uma só liga a interface às opções e às funções do jogo.
#pragma once

namespace vicemenu {

class App;

void definePages(App& app);

void defineMainPage(App& app);
void defineCharactersPage(App& app);
void defineVehiclesPage(App& app);
void defineSettingsPage(App& app);
void defineAboutPage(App& app);

}  // namespace vicemenu
