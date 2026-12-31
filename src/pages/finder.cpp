// Busca, favoritos e usados há pouco: os itens são os das outras páginas, e funcionam aqui mesmo.
#include "core/app.h"
#include "i18n/texts.h"
#include "pages/pages.h"
#include "ui/find.h"

namespace vicemenu {

namespace {

int g_letter;
std::vector<std::string> letters() {
    std::vector<std::string> out;
    for (char c = 'A'; c <= 'Z'; c++) out.emplace_back(1, c);
    for (char c = '0'; c <= '9'; c++) out.emplace_back(1, c);
    return out;
}

void borrow(App& app, Page& page, const std::vector<App::Mark>& marks) {
    std::vector<Item> found = app.menu.collect([&](const std::string& from, const Item& item) {
        for (const App::Mark& mark : marks)
            if (mark.page == from && textOfKey(mark.key) == item.label) return true;
        return false;
    }, 200);
    for (const App::Mark& mark : marks)
        for (const Item& item : found)
            if (item.from == mark.page && item.label == textOfKey(mark.key)) {
                page.borrow(item);
                break;
            }
}

}  // namespace

void defineFinderPages(App& app) {
    app.menu.define("search", {[] { return tr("search.title", "Search"); }, [&app](Page& page) {
        page.info(tr("search.typed", "Looking for"), app.query.empty() ? "..." : app.query, tr("search.help", "Type on the keyboard, or pick letters below with the controller."));
        page.list(tr("search.letter", "Letter"), {}, letters(), [] { return g_letter; }, [](int index) { g_letter = index; });
        page.action(tr("search.add", "Add the letter"), {}, [&app] {
            app.query += letters()[static_cast<size_t>(g_letter)];
            app.menu.refresh();
        });
        page.action(tr("search.clear", "Clear"), {}, [&app] {
            app.query.clear();
            app.menu.refresh();
        });
        if (app.query.size() < 2) return;
        page.header(tr("search.results", "Results"));
        const std::string wanted = plain(app.query);
        for (Item& item : app.menu.collect([&](const std::string&, const Item& i) { return matches(i.label, wanted); }, 60)) page.borrow(std::move(item));
    }});
    app.menu.define("favorites", {[] { return tr("favorites.title", "Favorites"); }, [&app](Page& page) {
        page.info(tr("favorites.how", "How to add"), "F", tr("favorites.help", "Press F on any item to add or remove it. On the controller, use the button below."));
        if (!app.recent.empty()) {
            const App::Mark last = app.recent.front();
            page.action(tr("favorites.last", "Add or remove the last one I used"), textOfKey(last.key), [&app, last] {
                for (const Item& item : app.menu.collect([&](const std::string& from, const Item& i) { return from == last.page && i.label == textOfKey(last.key); }, 1))
                    app.menu.onMark(last.page, item);
            });
        }
        borrow(app, page, app.favorites);
    }});
    app.menu.define("recent", {[] { return tr("recent.title", "Used recently"); }, [&app](Page& page) {
        borrow(app, page, app.recent);
        if (page.items.empty()) page.info(tr("recent.none", "Nothing yet"), {});
    }});
}

}  // namespace vicemenu
