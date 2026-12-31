// Páginas, itens e navegação. Não desenha nada (ui/view.h) e não conhece o jogo: cada item leva as funções que
// leem e mudam o valor dele.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "input/input.h"
#include "ui/canvas.h"

namespace vicemenu {

enum class ItemKind { Action, Toggle, List, Number, Link, Info, Header };

struct Item {
    ItemKind kind = ItemKind::Action;
    std::string label, help;

    std::function<void()> run;                       // Action; numa List, o Enter faz isto em vez de passar à próxima
    std::function<bool()> isOn;                      // Toggle
    std::function<void(bool)> setOn;
    std::vector<std::string> options;                // List
    std::function<int()> index;
    std::function<void(int)> setIndex;
    double min = 0, max = 0, step = 1;               // Number
    std::function<double()> number;
    std::function<void(double)> setNumber;
    std::function<std::string(double)> format;
    std::string target;                              // Link: id da página
    Picture icon = Picture::Count;                   // Link; Count é sem ícone
    std::string info;                                // Info
    std::function<std::string()> live;               // Info que muda sozinha; no lugar de `info`
    std::string from;                                // a página de onde veio, quando é mostrada em outra (busca, favoritos)

    bool selectable() const { return kind != ItemKind::Header; }
    std::string valueText() const;  // o que aparece à direita; vazio se não houver
};

class Page {
public:
    void header(std::string label);
    void action(std::string label, std::string help, std::function<void()> run);
    void toggle(std::string label, std::string help, std::function<bool()> get, std::function<void(bool)> set);
    void list(std::string label, std::string help, std::vector<std::string> options, std::function<int()> get,
              std::function<void(int)> set);
    void number(std::string label, std::string help, double min, double max, double step, std::function<double()> get,
                std::function<void(double)> set, std::function<std::string(double)> format = {});
    void link(std::string label, std::string help, std::string target, Picture icon = Picture::Count);
    void info(std::string label, std::string value, std::string help = {});

    void borrow(Item item) { items.push_back(std::move(item)); }

    std::vector<Item> items;

private:
    Item& add(ItemKind kind, std::string label, std::string help);
};

struct PageDef {
    std::function<std::string()> title;
    std::function<void(Page&)> build;  // chamada ao abrir a página e a cada refresh()
};

class Menu {
public:
    void define(const std::string& id, PageDef def) { defs_[id] = std::move(def); }
    // Uma função de item que lança uma exceção cai aqui, e o menu continua.
    std::function<void(const std::string& item, const std::string& error)> onError;

    void open(const std::string& root);
    void close();
    bool isOpen() const { return open_; }
    void handle(const NavEvent& event);
    void pick(unsigned page, int item, Nav nav);  // do celular: só se a página ainda for a mesma
    std::function<void(const std::string& page, const Item& item)> onMark;
    std::function<void(const std::string& page, const Item& item)> onUse;  // antes de cada comando num item
    // Os itens de todas as páginas que `wanted` aceitar, na ordem das páginas.
    std::vector<Item> collect(const std::function<bool(const std::string& page, const Item& item)>& wanted, size_t most) const;
    std::string pageId() const { return stack_.empty() ? std::string() : stack_.back(); }
    // Remonta a página depois do comando em curso (troca de idioma, lista que mudou).
    void refresh() { refresh_ = true; }
    void applyRefresh();

    const std::string& title() const { return title_; }
    const std::vector<Item>& items() const { return page_.items; }
    int cursor() const { return cursor_; }  // -1 numa página sem nada selecionável
    const Item* current() const;
    int depth() const { return static_cast<int>(stack_.size()); }
    unsigned pageSerial() const { return serial_; }  // muda a cada troca de página

    int scroll() const { return scroll_; }
    void setVisibleRows(int rows);
    int position() const;  // 1, 2, 3... entre os selecionáveis
    int selectableCount() const;

private:
    void show(const std::string& id);
    void build();
    void move(int direction, bool wrap);
    void change(Item& item, int direction, int repeat);
    void accept(Item& item);
    void back();
    void rememberCursor();
    void keepCursorVisible();

    std::map<std::string, PageDef> defs_;
    std::unordered_map<std::string, int> cursors_;  // onde o jogador estava em cada página
    std::vector<std::string> stack_;
    Page page_;
    std::string title_;
    int cursor_ = -1, scroll_ = 0, rows_ = 10;
    unsigned serial_ = 0;
    bool open_ = false, refresh_ = false;
};

}  // namespace vicemenu
