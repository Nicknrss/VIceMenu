#include "core/app.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <ctime>
#include <utility>

#include "core/files.h"
#include "core/hook_extras.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

double seconds() {
    LARGE_INTEGER frequency, ticks;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&ticks);
    return static_cast<double>(ticks.QuadPart) / static_cast<double>(frequency.QuadPart);
}

App::App() : dir_(dataDirectory()), file_(dir_ / L"settings.ini"), canvas_(dir_), now_(seconds()) {
    settings = file_.load();
    if (!settings.menuKey) settings.menuKey = defaultMenuKey(gameExeName());
    input_.setShortcut(settings.shortcut);
    input_.setMenuKey(settings.menuKey);
    if (!loadLanguage(dir_ / L"lang", settings.language)) log("language file not found: " + settings.language + ", using English");
    std::string saved;
    readFile(dir_ / L"places.ini", saved);
    places = readPlaces(saved);
    saved.clear();
    for (const SetFile& file : setFiles()) {
        saved.clear();
        readFile(dir_ / file.name, saved);
        *file.list = readSets(saved);
    }
    saved.clear();
    readFile(dir_ / L"favorites.txt", saved);
    for (size_t at = 0; at < saved.size();) {
        const size_t end = std::min(saved.find('\n', at), saved.size());
        const std::string line(trim(std::string_view(saved).substr(at, end - at)));
        const size_t bar = line.find('|');
        if (bar != std::string::npos) favorites.push_back({line.substr(0, bar), line.substr(bar + 1)});
        at = end + 1;
    }
    menu.onUse = [this](const std::string& page, const Item& item) {
        if (item.kind == ItemKind::Link) return;
        const Mark mark{page, keyOfText(item.label)};
        const auto same = [&](const Mark& m) { return m.page == mark.page && m.key == mark.key; };
        recent.erase(std::remove_if(recent.begin(), recent.end(), same), recent.end());
        recent.insert(recent.begin(), mark);
        if (recent.size() > 15) recent.pop_back();
    };
    menu.onMark = [this](const std::string& page, const Item& item) {
        const Mark mark{page, keyOfText(item.label)};
        const auto at = std::find_if(favorites.begin(), favorites.end(), [&](const Mark& m) { return m.page == mark.page && m.key == mark.key; });
        const bool adding = at == favorites.end();
        if (adding) favorites.push_back(mark);
        else favorites.erase(at);
        saveFavorites();
        notices.push(NoticeKind::Done, fillIn(adding ? tr("favorites.added", "{0} is now a favorite.") : tr("favorites.removed", "{0} is no longer a favorite."), item.label));
        if (menu.pageId() == "favorites") menu.refresh();
    };
    IniFile station;
    if (readFile(dir_ / L"vicestation.ini", saved = {}) == ReadResult::Ok) station = IniFile::parse(saved);
    stationStamp_ = station.get("stamp").value_or("");
    refreshLook();
    menu.onError = [this](const std::string& item, const std::string& error) {
        log("error in \"" + item + "\": " + error);
        notices.push(NoticeKind::Error, fillIn(tr("notice.failed", "\"{0}\" didn't work. The details are in ViceHook.log."), item));
    };
    definePages(*this);
    log("menu key " + menuKeyName(settings.menuKey) + ", pad " + settings.shortcut.text() + ", language " + settings.language);
    notices.push(NoticeKind::Info, fillIn(tr("notice.ready", "VIceMenu is ready. Open it with {0} or, on the controller, {1}."),
                                        menuKeyName(settings.menuKey), settings.shortcut.text()));
}

void App::onKey(int vk, bool up, bool alt) {
    if (!up && alt && vk >= '1' && vk <= '9' && !menu.isOpen()) {
        favoriteKey_ = vk - '1';  // quem usa é o próximo quadro
        return;
    }
    if (!up && !alt && typeKey(vk)) return;
    input_.onKey(vk, up, alt, seconds());
}

std::string* App::typedText() {
    const std::string page = menu.pageId();
    return page == "search" ? &query : page == "plate" ? &plate : page == "byname" ? &modelText : nullptr;
}

bool App::typeKey(int vk) {
    std::string* const typed = menu.isOpen() ? typedText() : nullptr;
    if (!typed || vk == settings.menuKey || padButtonOf(vk)) return false;
    if (vk == VK_BACK) {
        if (typed->empty()) return false;  // sem nada escrito, volta
        do typed->pop_back();
        while (!typed->empty() && (static_cast<unsigned char>(typed->back()) & 0xC0) == 0x80);
        // o que sobrou pode terminar no primeiro byte de uma letra acentuada
        if (!typed->empty() && static_cast<unsigned char>(typed->back()) >= 0xC0) typed->pop_back();
    } else {
        char text[16] = {};
        if (typed == &modelText && vk == VK_OEM_MINUS) text[0] = '_';
        else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || vk == VK_SPACE || vk >= VK_OEM_1) {
            if (!hookExtras().keyToText || hookExtras().keyToText(static_cast<DWORD>(vk), text, sizeof(text)) <= 0) {
                if (vk >= VK_OEM_1) return false;
                text[0] = static_cast<char>(vk);
            }
        }
        if (!text[0] || typed->size() > (typed == &modelText ? 63u : 40u)) return false;
        if (typed == &plate) {
            const char c = text[0];
            if (plate.size() >= 8 || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ')) return true;
            text[0] = static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c);
        }
        if (typed == &modelText) {  // os nomes do jogo: minúsculas, números e _, que aqui sai também do espaço e do hífen
            const char c = text[0];
            if (c == ' ' || c == '-') text[0] = '_';
            else if (c >= 'A' && c <= 'Z') text[0] = static_cast<char>(c + 32);
            else if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return true;
        }
        *typed += text;
    }
    menu.refresh();
    return true;
}

void App::followStation() {
    if (now_ < stationAt_) return;
    stationAt_ = now_ + 1;
    std::string text;
    if (readFile(dir_ / L"vicestation.ini", text) != ReadResult::Ok) return;
    const IniFile ini = IniFile::parse(text);
    const std::string stamp = ini.get("stamp").value_or("");
    if (stamp.empty() || stamp == stationStamp_) return;
    stationStamp_ = stamp;
    if (const auto pad = Shortcut::parse(ini.get("menu_pad").value_or(""))) setShortcut(*pad);
}

void App::setShortcut(Shortcut shortcut) {
    settings.shortcut = shortcut;
    input_.setShortcut(shortcut);
    save("menu_pad", shortcut.text());
}

void App::setMenuKey(int vk) {
    settings.menuKey = vk;
    input_.setMenuKey(vk);
    save("vm.menu_key", menuKeyName(vk));
}

void App::resetOptions() {
    const Settings fresh;
    settings.cheats = fresh.cheats;
    for (const CheatKey& cheat : kCheatKeys) save(cheat.key, "0");
    settings.size = fresh.size;
    settings.rightSide = fresh.rightSide;
    settings.theme = fresh.theme;
    settings.animations = fresh.animations;
    settings.spawnInside = fresh.spawnInside;
    settings.spawnReplace = fresh.spawnReplace;
    settings.spawnClean = fresh.spawnClean;
    settings.teleportAbove = fresh.teleportAbove;
    save("vm.teleport_above", "0");
    save("vm.size", std::to_string(fresh.size));
    save("vm.side", "left");
    save("vm.theme", fresh.theme);
    for (const char* key : {"vm.animations", "vm.spawn_inside", "vm.spawn_replace", "vm.spawn_clean"}) save(key, "1");
    refreshLook();
}

std::vector<App::SetFile> App::setFiles() {
    return {{L"garage.ini", &garage}, {L"loadouts.ini", &loadouts}, {L"looks.ini", &looks}, {L"people.ini", &cast}, {L"builds.ini", &scenery}, {L"moments.ini", &moments}};
}

void App::saveSets() {
    bool good = true;
    for (const SetFile& file : setFiles()) good = writeFileAtomic(dir_ / file.name, writeSets(*file.list)) && good;
    if (!good) notices.push(NoticeKind::Error, tr("notice.save", "Your settings couldn't be saved. They hold until the game closes."));
}

void App::saveFavorites() {
    std::string text;
    for (const Mark& mark : favorites) text += mark.page + "|" + mark.key + "\n";
    if (!writeFileAtomic(dir_ / L"favorites.txt", text))
        notices.push(NoticeKind::Error, tr("notice.save", "Your settings couldn't be saved. They hold until the game closes."));
}

void App::toggleMenu() {
    if (menu.isOpen()) menu.close();
    else menu.open("main");
}

void App::frame() {
    const double before = now_;
    now_ = seconds();
    const double dt = std::clamp(now_ - before, 0.0, 0.1);

    followStation();
    const bool wasOpen = menu.isOpen();
    if (input_.takeToggle()) toggleMenu();
    input_.update(now_);
    NavEvent event;
    while (input_.next(event)) menu.handle(event);
    if (favoriteKey_ >= 0) runFavorite(std::exchange(favoriteKey_, -1));
    serveRemote();
    menu.applyRefresh();
    if (wasOpen && !menu.isOpen()) {
        input_.clear();
        releaseUntil_ = now_ + 2;
    }
    if (menu.isOpen() || (now_ < releaseUntil_ && input_.menuKeysHeld())) blockGameControls();
    else releaseUntil_ = 0;

    if (file_.due(now_) || (file_.pending() && wasOpen && !menu.isOpen())) {
        if (!file_.save()) {
            file_.discard();
            log("could not write settings.ini");
            notices.push(NoticeKind::Error, tr("notice.save", "Your settings couldn't be saved. They hold until the game closes."));
        }
    }

    canvas_.beginFrame();
    look_.pad = input_.usingPad();
    const bool clean = settings.cheats.cleanScreen && !menu.isOpen();
    if (!clean) overlay_.draw(canvas_, settings.cheats, look_, dt);
    view_.draw(canvas_, menu, look_, dt);
    if (menu.isOpen() && menu.pageId() == "remote" && remote.running()) drawQr();
    if (!clean) notices.draw(canvas_, look_, dt);
    shareLive();
}

void App::runFavorite(int index) {
    if (index >= static_cast<int>(favorites.size())) return;
    const Mark mark = favorites[static_cast<size_t>(index)];
    for (const Item& item : menu.collect([&](const std::string& from, const Item& i) { return from == mark.page && i.label == textOfKey(mark.key); }, 1)) {
        if (item.kind == ItemKind::Action) item.run();
        else if (item.kind == ItemKind::Toggle) {
            item.setOn(!item.isOn());
            notices.push(NoticeKind::Info, item.label + ": " + item.valueText());
        }
    }
}

// O celular vê a mesma página que está aberta aqui, e cada toque dele vira um comando do menu.
void App::serveRemote() {
    if (!remote.running()) return;
    for (const RemoteCommand& command : remote.take()) {
        if (command.what == "toggle") toggleMenu();
        else if (command.what == "back") menu.handle({Nav::Back, 0});
        else if (command.what == "use") menu.pick(command.page, command.item, Nav::Accept);
        else if (command.what == "less") menu.pick(command.page, command.item, Nav::Left);
        else if (command.what == "more") menu.pick(command.page, command.item, Nav::Right);
    }
    if (now_ < remoteAt_) return;
    remoteAt_ = now_ + 0.25;
    if (!menu.isOpen()) return remote.show("{}");
    constexpr int kWindow = 300;  // numa lista enorme, só o trecho em volta do cursor
    const int all = static_cast<int>(menu.items().size()), first = std::clamp(menu.cursor() - kWindow / 2, 0, std::max(0, all - kWindow));
    std::string json = "{\"title\":" + jsonText(menu.title()) + ",\"page\":" + std::to_string(menu.pageSerial()) + ",\"cursor\":" + std::to_string(menu.cursor()) +
                       ",\"first\":" + std::to_string(first) + ",\"items\":[";
    for (int i = first; i < std::min(all, first + kWindow); i++) {
        const Item& item = menu.items()[static_cast<size_t>(i)];
        const char* kind = "a";
        if (item.kind == ItemKind::Header) kind = "h";
        else if (item.kind == ItemKind::Info) kind = "i";
        else if (item.kind == ItemKind::List || item.kind == ItemKind::Number) kind = "n";
        std::string value = item.kind == ItemKind::Link ? "\xE2\x80\xBA" : item.valueText();
        if (item.kind == ItemKind::Toggle) value = item.isOn() ? "\xE2\x97\x8F" : "\xE2\x97\x8B";
        json += std::string(i > first ? "," : "") + "{\"k\":\"" + kind + "\",\"l\":" + jsonText(item.label) + ",\"v\":" + jsonText(value) + "}";
    }
    remote.show(json + "]}");
}

void App::drawQr() {
    if (qrText_ != remote.address()) {
        qrText_ = remote.address();
        if (!makeQr(qrText_, qr_)) return;
    }
    // Pontos inteiros, com a margem de quatro que o padrão pede
    const float dot = std::max(4.f, std::floor(canvas_.height() / 100)), side = dot * (kQrSize + 8);
    const float x = std::floor((canvas_.width() - side) / 2), y = std::floor((canvas_.height() - side) / 2);
    canvas_.rect(x, y, side, side, 0xFFFFFFFF);
    for (int row = 0; row < kQrSize; row++)
        for (int column = 0; column < kQrSize;) {
            int run = 0;
            while (column + run < kQrSize && qr_[row][column + run]) run++;
            if (run) canvas_.rect(x + dot * (4 + column), y + dot * (4 + row), dot * run, dot, 0x000000FF);
            column += run + 1;
        }
}

// Para o VIce Codex seguir o jogador no mapa. Um arquivo neste PC, só com a opção ligada.
void App::shareLive() {
    if (now_ < liveAt_) return;
    liveAt_ = now_ + 1;
    const auto path = dir_ / L"live.json";
    if (!settings.shareLive) {
        if (liveShared_) {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
            liveShared_ = false;
        }
        return;
    }
    const auto here = teleport.here();
    if (!here) return;
    char text[200];
    snprintf(text, sizeof(text), "{\"format\":1,\"time\":%lld,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"heading\":%.3f}\n", static_cast<long long>(_time64(nullptr)), here->x, here->y, here->z, here->heading);
    liveShared_ = writeFileAtomic(path, text) || liveShared_;
}

std::string App::missingFunctions() const { return missingHookFunctions(); }

void App::work() {
    if (seconds() >= watchAt_) {
        watchAt_ = seconds() + 0.5;
        character.watch();
        // O salvamento automático com outro personagem abriria o save com a pessoa errada.
        if (character.changed() && hookExtras().holdGameSaves) hookExtras().holdGameSaves(2000);
    }
    people.tick(seconds());
    teleport.above = static_cast<float>(settings.teleportAbove);
    jobs.run();
}

void App::sustain() {
    effects_.tick(settings.cheats, seconds(), character.changed());
    settings.cheats.wantedOnce = -1;
    vehicles.watch(seconds());
    profile.tick(seconds());
    if (teleport.fell()) jobs.start([this] {
        log("teleport: went through the ground, putting back on top");
        tellTeleport(*this, teleport.rescue());
    });
}

void App::empower() {
    const double before = powersAt_;
    powersAt_ = seconds();
    powers_.tick(settings.cheats, powersAt_, std::clamp(powersAt_ - before, 0.0, 0.1), menu.isOpen());
}

bool App::savePlaces() { return writeFileAtomic(dir_ / L"places.ini", writePlaces(places)); }

void App::setCheat(bool Cheats::*which, bool on) {
    settings.cheats.*which = on;
    for (const CheatKey& cheat : kCheatKeys)
        if (cheat.value == which) save(cheat.key, on ? "1" : "0");
}

void App::save(const char* key, const std::string& value) { file_.set(key, value, now_); }

void App::setLanguage(int index) {
    settings.language = languages()[index].code;
    if (!loadLanguage(dir_ / L"lang", settings.language)) log("language file not found: " + settings.language);
    save("language", settings.language);
    refreshLook();
    menu.refresh();
}

void App::setTheme(int index) {
    settings.theme = themes()[index].id;
    save("vm.theme", settings.theme);
    refreshLook();
}

void App::refreshLook() {
    look_.theme = &themes()[themeIndex(settings.theme)];
    look_.scale = settings.size / 100.f;
    look_.rightSide = settings.rightSide;
    look_.animations = settings.animations;
    look_.select = tr("hint.select", "Select");
    look_.change = tr("hint.change", "Change");
    look_.back = tr("hint.back", "Back");
    look_.close = tr("hint.close", "Close");
}

}  // namespace vicemenu
