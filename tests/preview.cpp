// Imagens do visual, com uma página de exemplo que mostra todos os tipos de item. Os valores são inventados: nenhuma
// destas funções existe ainda no menu.
//   preview <pasta de saída> <header.png>
#include <iostream>

#include "app/window_view.h"
#include "i18n/texts.h"
#include "record_canvas.h"
#include "ui/view.h"

using namespace vicemenu;

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::filesystem::path out = argv[1];
    std::filesystem::create_directories(out);

    bool god = true, wanted = false;
    double health = 200, speed = 1.0;
    int weather = 2;
    Menu menu;
    menu.define("player", {[] { return std::string("Jogador"); }, [&](Page& p) {
        p.header("Proteção");
        p.toggle("Invencível", "Nada tira a sua vida. As missões continuam normais.", [&] { return god; }, [&](bool v) { god = v; });
        p.toggle("Nunca procurado", "A polícia não abre perseguição.", [&] { return wanted; }, [&](bool v) { wanted = v; });
        p.number("Vida", "Quanto você aguenta. O normal é 200.", 0, 500, 10, [&] { return health; }, [&](double v) { health = v; });
        p.action("Encher vida e colete", "Volta tudo ao máximo na hora.", [] {});
        p.header("Movimento");
        p.number("Velocidade", "Multiplica a corrida a pé. Valores altos podem atravessar paredes finas.", 0.5, 5, 0.25,
                 [&] { return speed; }, [&](double v) { speed = v; });
        p.list("Clima", "Muda na hora e fica até você trocar.", {"Limpo", "Nublado", "Pôr do sol"}, [&] { return weather; }, [&](int v) { weather = v; });
        p.link("Roupas e conjuntos", "Peças, conjuntos salvos e cabelo.", "player");
        p.info("Personagem", "Lucia");
        p.action("Invisível", "Os outros não veem você.", [] {});
        p.action("Super pulo", "", [] {});
        p.action("Fôlego infinito", "", [] {});
    }});

    menu.define("main", {[] { return std::string("Menu principal"); }, [](Page& p) {
        p.link("Jogador", "Vida, colete, velocidade e aparência.", "player", Picture::Player);
        p.link("Procurado", "Tirar, definir e travar o nível.", "player", Picture::Wanted);
        p.link("Veículos", "Criar, consertar e guardar os seus carros, motos e barcos.", "player", Picture::Vehicle);
        p.link("Armas", "Dar, tirar, munição e conjuntos salvos.", "player", Picture::Weapon);
        p.link("Teleporte", "Ponto marcado, lugares conhecidos e os que você salvou.", "player", Picture::Teleport);
        p.link("Mundo", "Hora, clima, trânsito e pedestres.", "player", Picture::World);
        p.link("Música", "Estação que está tocando e pular a faixa.", "player", Picture::Music);
        p.link("Configurações", "Tamanho, posição, tema e idioma do menu.", "player", Picture::Settings);
        p.link("Sobre", "Versão, créditos e licenças.", "player", Picture::About);
    }});

    struct Shot { const char* file; int w, h, scene, down; const char* theme; int size; bool right, pad; const char* page = "player"; };
    const Shot shots[] = {
        {"visual-principal.png", 1920, 1080, 1, 2, "sunset", 100, false, true, "main"},
        {"visual-1080p.png", 1920, 1080, 1, 0, "sunset", 100, false, true},
        {"visual-numero-dia.png", 1920, 1080, 2, 4, "sunset", 100, false, false},
        {"visual-tv-direita.png", 1920, 1080, 1, 5, "sunset", 130, true, true},
        {"visual-contraste.png", 1920, 1080, 2, 1, "contrast", 100, false, true},
        {"visual-720p.png", 1280, 720, 1, 2, "sunset", 100, false, true},
    };
    for (const Shot& shot : shots) {
        RecordCanvas canvas(static_cast<float>(shot.w), static_cast<float>(shot.h), argv[2]);
        MenuView view;
        Notices notices;
        Look look;
        look.theme = &themes()[themeIndex(shot.theme)];
        look.scale = shot.size / 100.f;
        look.rightSide = shot.right;
        look.animations = false;
        look.pad = shot.pad;
        look.select = "Selecionar";
        look.change = "Mudar";
        look.back = "Voltar";
        look.close = "Fechar";
        menu.open(shot.page);
        while (menu.position() > 1) menu.handle({Nav::Up});
        for (int i = 0; i < shot.down; i++) menu.handle({Nav::Down});
        notices.push(NoticeKind::Info, "VIceMenu pronto. Abra com F4 ou, no controle, RB+Down.");
        notices.push(NoticeKind::Done, "Conjunto “Noite na praia” salvo.");
        view.draw(canvas, menu, look, 0);
        notices.draw(canvas, look, 1);
        if (!paintPng(canvas.calls, shot.w, shot.h, shot.scene, out / shot.file)) {
            std::cout << "falhou: " << shot.file << "\n";
            return 1;
        }
    }
    // A janela do VIceMenu.exe
    loadLanguage(std::filesystem::path(argv[2]).parent_path().parent_path() / "lang", "pt-BR");
    WindowState window;
    window.ports = {{{"Tequila", "D:\\Jogos\\Tequila", "", "tequila.exe"}, PortState::On, "RB+Down"},
                    {{"LARP City", "D:\\Jogos\\LARP City", "", "larp.exe"}, PortState::Off, "RB+Down"},
                    {{"Clancy", "D:\\Jogos\\Clancy", "", "clancy.exe"}, PortState::Managed, "RB+Down"}};
    window.message = tr("exe.done.on", "");
    for (const char* file : {"janela.png", "janela-vazia.png"}) {
        RecordCanvas canvas(kWindowWidth * 1.5f, kWindowHeight * 1.5f, argv[2]);
        drawWindow(canvas, window, {}, 1.5f);
        if (!paintPng(canvas.calls, static_cast<int>(canvas.width()), static_cast<int>(canvas.height()), 0, out / file)) return 1;
        window = {};
    }
    std::cout << "imagens em " << out.string() << "\n";
    return 0;
}
