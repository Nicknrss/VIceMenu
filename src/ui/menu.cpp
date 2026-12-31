#include "ui/menu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>

namespace vicemenu {

std::string Item::valueText() const {
    switch (kind) {
        case ItemKind::List: {
            const int at = index ? index() : -1;
            return at >= 0 && at < static_cast<int>(options.size()) ? options[at] : std::string("-");
        }
        case ItemKind::Number: {
            const double value = number ? number() : 0;
            if (format) return format(value);
            char text[32];
            snprintf(text, sizeof(text), step == std::floor(step) ? "%.0f" : "%.2f", value);
            return text;
        }
        case ItemKind::Info: return live ? live() : info;
        default: return {};
    }
}

Item& Page::add(ItemKind kind, std::string label, std::string help) {
    Item& item = items.emplace_back();
    item.kind = kind;
    item.label = std::move(label);
    item.help = std::move(help);
    return item;
}

void Page::header(std::string label) { add(ItemKind::Header, std::move(label), {}); }

void Page::action(std::string label, std::string help, std::function<void()> run) {
    add(ItemKind::Action, std::move(label), std::move(help)).run = std::move(run);
}

void Page::toggle(std::string label, std::string help, std::function<bool()> get, std::function<void(bool)> set) {
    Item& item = add(ItemKind::Toggle, std::move(label), std::move(help));
    item.isOn = std::move(get);
    item.setOn = std::move(set);
}

void Page::list(std::string label, std::string help, std::vector<std::string> options, std::function<int()> get,
                std::function<void(int)> set) {
    Item& item = add(ItemKind::List, std::move(label), std::move(help));
    item.options = std::move(options);
    item.index = std::move(get);
    item.setIndex = std::move(set);
}

void Page::number(std::string label, std::string help, double min, double max, double step, std::function<double()> get,
                  std::function<void(double)> set, std::function<std::string(double)> format) {
    Item& item = add(ItemKind::Number, std::move(label), std::move(help));
    item.min = min;
    item.max = max;
    item.step = step;
    item.number = std::move(get);
    item.setNumber = std::move(set);
    item.format = std::move(format);
}

void Page::link(std::string label, std::string help, std::string target, Picture icon) {
    Item& item = add(ItemKind::Link, std::move(label), std::move(help));
    item.target = std::move(target);
    item.icon = icon;
}

void Page::info(std::string label, std::string value, std::string help) {
    add(ItemKind::Info, std::move(label), std::move(help)).info = std::move(value);
}

void Menu::open(const std::string& root) {
    stack_.clear();
    open_ = true;
    show(root);
}

void Menu::close() {
    rememberCursor();
    stack_.clear();
    open_ = false;
}

const Item* Menu::current() const { return cursor_ < 0 ? nullptr : &page_.items[cursor_]; }

void Menu::rememberCursor() {
    if (!stack_.empty()) cursors_[stack_.back()] = cursor_;
}

void Menu::show(const std::string& id) {
    stack_.push_back(id);
    const auto known = cursors_.find(id);
    cursor_ = known == cursors_.end() ? 0 : known->second;
    scroll_ = 0;
    serial_++;
    build();
}

void Menu::build() {
    refresh_ = false;
    page_ = Page{};
    title_.clear();
    const auto def = defs_.find(stack_.back());
    if (def != defs_.end()) {
        title_ = def->second.title();
        try {
            def->second.build(page_);
        } catch (const std::exception& error) {
            if (onError) onError(title_, error.what());
        }
    }
    // O cursor fica no mesmo lugar, ou no selecionável mais próximo se a lista mudou.
    const int count = static_cast<int>(page_.items.size());
    const int wanted = std::clamp(cursor_, 0, std::max(count - 1, 0));
    cursor_ = -1;
    for (int away = 0; away < count && cursor_ < 0; away++)
        for (int at : {wanted + away, wanted - away})
            if (cursor_ < 0 && at >= 0 && at < count && page_.items[at].selectable()) cursor_ = at;
    keepCursorVisible();
}

std::vector<Item> Menu::collect(const std::function<bool(const std::string&, const Item&)>& wanted, size_t most) const {
    std::vector<Item> out;
    for (const auto& [id, def] : defs_) {
        if (id == "search" || id == "favorites" || id == "recent") continue;  // elas mesmas usam esta função
        Page page;
        def.build(page);
        for (Item& item : page.items) {
            if (out.size() >= most) return out;
            if (!item.selectable() || item.kind == ItemKind::Info || !wanted(id, item)) continue;
            item.from = id;
            item.icon = Picture::Count;
            if (item.help.empty()) item.help = def.title();
            out.push_back(std::move(item));
        }
    }
    return out;
}

void Menu::applyRefresh() {
    if (refresh_ && open_) build();
}

void Menu::move(int direction, bool wrap) {
    const int count = static_cast<int>(page_.items.size());
    if (cursor_ < 0) return;
    for (int at = cursor_ + direction;; at += direction) {
        if (at < 0 || at >= count) {
            if (!wrap) return;
            at = at < 0 ? count - 1 : 0;
        }
        if (page_.items[at].selectable()) {
            cursor_ = at;
            break;
        }
    }
    keepCursorVisible();
}

void Menu::change(Item& item, int direction, int repeat) {
    if (item.kind == ItemKind::Toggle && repeat == 0) {
        item.setOn(!item.isOn());
    } else if (item.kind == ItemKind::List && !item.options.empty()) {
        const int count = static_cast<int>(item.options.size());
        item.setIndex(((item.index() + direction) % count + count) % count);
    } else if (item.kind == ItemKind::Number) {
        // Segurando por mais tempo, os passos crescem.
        const double step = item.step * (repeat > 60 ? 10 : repeat > 25 ? 5 : 1);
        const double before = item.number();
        const double after = std::clamp(before + direction * step, item.min, item.max);
        if (after != before) item.setNumber(after);
    }
}

void Menu::accept(Item& item) {
    switch (item.kind) {
        case ItemKind::List:
            if (!item.run) return change(item, 1, 0);
            [[fallthrough]];
        case ItemKind::Action: {
            const std::function<void()> run = item.run;  // a ação pode trocar de página e destruir o item
            run();
            break;
        }
        case ItemKind::Toggle: change(item, 1, 0); break;
        case ItemKind::Link: {
            const std::string target = item.target;  // o item deixa de existir quando a página troca
            rememberCursor();
            show(target);
            break;
        }
        default: break;
    }
}

void Menu::back() {
    if (stack_.size() <= 1) return close();
    rememberCursor();
    stack_.pop_back();
    const std::string previous = stack_.back();
    stack_.pop_back();
    show(previous);
}

void Menu::pick(unsigned page, int item, Nav nav) {
    if (!open_ || page != serial_ || item < 0 || item >= static_cast<int>(page_.items.size()) || !page_.items[item].selectable()) return;
    cursor_ = item;
    keepCursorVisible();
    handle({nav, 0});
}

void Menu::handle(const NavEvent& event) {
    if (!open_) return;
    if (event.nav == Nav::Back) return back();
    if (event.nav == Nav::Up) return move(-1, event.repeat == 0);
    if (event.nav == Nav::Down) return move(1, event.repeat == 0);
    if (cursor_ < 0) return;
    Item& item = page_.items[cursor_];
    const std::string label = item.label;
    if (event.nav == Nav::Mark) {
        if (onMark && item.kind != ItemKind::Info) onMark(item.from.empty() ? stack_.back() : item.from, item);
        return applyRefresh();
    }
    try {
        if (onUse && item.kind != ItemKind::Info) onUse(item.from.empty() ? stack_.back() : item.from, item);
        if (event.nav == Nav::Accept) accept(item);
        else change(item, event.nav == Nav::Left ? -1 : 1, event.repeat);
    } catch (const std::exception& error) {
        if (onError) onError(label, error.what());
    }
    applyRefresh();
}

void Menu::setVisibleRows(int rows) {
    rows_ = std::max(rows, 1);
    keepCursorVisible();
}

void Menu::keepCursorVisible() {
    const int count = static_cast<int>(page_.items.size());
    if (cursor_ >= 0) {
        // Sempre que dá, uma linha a mais aparece além do cursor: mostra que a lista continua.
        const int margin = rows_ >= 4 ? 1 : 0;
        scroll_ = std::min(scroll_, cursor_ - margin);
        scroll_ = std::max(scroll_, cursor_ + margin - rows_ + 1);
    }
    scroll_ = std::clamp(scroll_, 0, std::max(count - rows_, 0));
}

int Menu::position() const {
    int at = 0;
    for (int i = 0; i <= cursor_; i++) at += page_.items[i].selectable();
    return at;
}

int Menu::selectableCount() const {
    return static_cast<int>(std::count_if(page_.items.begin(), page_.items.end(), [](const Item& i) { return i.selectable(); }));
}

}  // namespace vicemenu
