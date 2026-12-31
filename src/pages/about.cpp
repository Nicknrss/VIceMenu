#include "core/app.h"
#include "core/version.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

void defineAboutPage(App& app) {
    app.menu.define("about", {[] { return tr("about.title", "About"); }, [](Page& page) {
        page.info("VIceMenu", VICEMENU_VERSION, tr("about.menu.help", "Made by Nicknrss. Free software under the GPL-3.0 licence."));
        page.info("VIceStation", "github.com/Nicknrss", tr("about.station.help", "The launcher this menu belongs to."));
        page.header(tr("about.credits", "Third-party work"));
        page.info("ViceHook", "MIT", tr("about.hook.help", "Runs the menu inside the game. By Ethan Aldrich."));
        page.info("MinHook", "BSD 2-Clause", tr("about.minhook.help", "Part of ViceHook. By Tsuda Kageyu."));
        page.info("GTA VI NativeDB", "CC BY 4.0", tr("about.nativedb.help", "Names of the game's functions, from ScriptHook VI. Adapted for ViceHook."));
        page.info("gta6-hash-database", "MIT", tr("about.names.help", "Names of the characters and vehicles. By NotHGM."));
        page.info("Open GTA 6 Map, gtadb.org", "CC BY 4.0", tr("about.map.help", "Places of the VIce Codex guide, adapted."));
        page.info("Bogdy Menu, Kerosene", "MIT", tr("about.bogdy.help", "Teleport and honor were inspired by them. By ByBogdy and ACDevkit."));
        page.info("Honor Editor", "MIT", tr("about.honor.help", "How the game keeps the honor of Jason and Lucia. By noburu."));
    }});
}

}  // namespace vicemenu
