#include "core/app.h"

#include <windows.h>

#include <algorithm>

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

void App::onKey(int vk, bool up, bool alt) { input_.onKey(vk, up, alt, seconds()); }

void App::toggleMenu() {
    if (menu.isOpen()) menu.close();
    else menu.open("main");
}

void App::frame() {
    const double before = now_;
    now_ = seconds();
    const double dt = std::clamp(now_ - before, 0.0, 0.1);

    const bool wasOpen = menu.isOpen();
    if (input_.takeToggle()) toggleMenu();
    input_.update(now_);
    NavEvent event;
    while (input_.next(event)) menu.handle(event);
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
    view_.draw(canvas_, menu, look_, dt);
    notices.draw(canvas_, look_, dt);
}

void App::work() {
    if (seconds() >= watchAt_) {
        watchAt_ = seconds() + 0.5;
        character.watch();
    }
    jobs.run();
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
