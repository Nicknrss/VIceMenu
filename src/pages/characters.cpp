#include <string>

#include "core/app.h"
#include "game/models.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

// A lista da história tem quase trezentos nomes: uma página por faixa de letras.
struct Letters { char from, to; };
constexpr Letters kLetters[] = {{'A', 'B'}, {'C', 'C'}, {'D', 'F'}, {'G', 'K'}, {'L', 'M'}, {'N', 'R'}, {'S', 'Z'}};

std::string rangeName(Letters letters) {
    const std::string from(1, letters.from), to(1, letters.to);
    return from == to ? from : from + " \xE2\x80\x93 " + to;
}

void tellSwap(App& app, SwapResult result, const std::string& done) {
    switch (result) {
        case SwapResult::Done: return app.notices.push(NoticeKind::Done, done);
        case SwapResult::NoPlayer: return app.notices.push(NoticeKind::Error, tr("game.no_player", "Wait until you are in control of your character."));
        case SwapResult::InVehicle: return app.notices.push(NoticeKind::Error, tr("game.get_out", "Get out of the vehicle first."));
        case SwapResult::Refused: return app.notices.push(NoticeKind::Error, tr("game.refused", "The game didn't create this model. The reason is in ViceHook.log."));
        case SwapResult::NotSwapped: return app.notices.push(NoticeKind::Error, tr("characters.not_swapped", "The game didn't make the swap. You are still the same character."));
        case SwapResult::OwnGone: return app.notices.push(NoticeKind::Error, tr("characters.gone", "Your own character is no longer in the world. Load a save to get them back."));
    }
}

void become(App& app, const std::string& model, const std::string& name) {
    app.jobs.start([&app, model, name] {
        log("character: " + model);
        tellSwap(app, app.character.become(modelKey(model)),
                 fillIn(tr("characters.done", "You are now {0}. Go back to your own character before you save."), name));
    });
}

void person(App& app, Page& page, const PersonModel& who) {
    page.action(who.name, tr("characters.person.help", "Save the game before you swap. Story missions expect Jason or Lucia."),
                [&app, who] { become(app, who.model, who.name); });
}

}  // namespace

void defineCharactersPage(App& app) {
    app.menu.define("characters", {[] { return tr("characters.title", "Characters"); }, [&app](Page& page) {
        page.action(tr("characters.back", "Back to my character"),
                    tr("characters.back.help", "Do this before you save: a save made as someone else can load with the wrong character."),
                    [&app] {
                        app.jobs.start([&app] {
                            const bool changed = app.character.changed();
                            tellSwap(app, app.character.goBack(), changed ? tr("characters.returned", "You are your own character again.")
                                                                          : tr("characters.already", "You already are your own character."));
                        });
                    });
        page.action(tr("characters.random", "Random passer-by"), tr("characters.random.help", "Turns you into anyone from the streets of Leonida."), [&app] {
            const auto people = streetPeople();
            become(app, people[GetTickCount64() % people.size()], tr("characters.random", "Random passer-by"));
        });
        page.link(tr("clothes.title", "Clothes"), {}, "clothes");
        page.link(tr("looks.title", "Saved looks"), {}, "looks");
        page.link(tr("scenes.title", "Animations"), {}, "scenes");
        page.header(tr("characters.known", "Well-known faces"));
        for (const PersonModel& who : knownPeople()) person(app, page, who);
        page.header(tr("characters.story", "Everyone else in the story"));
        for (size_t i = 0; i < std::size(kLetters); i++)
            page.link(rangeName(kLetters[i]), tr("characters.story.help", "Characters from the story, in alphabetical order."), "characters." + std::to_string(i));
    }});
    for (size_t i = 0; i < std::size(kLetters); i++) {
        const Letters letters = kLetters[i];
        app.menu.define("characters." + std::to_string(i), {[letters] { return rangeName(letters); }, [&app, letters](Page& page) {
            for (const PersonModel& who : storyPeople())
                if (who.name[0] >= letters.from && who.name[0] <= letters.to) person(app, page, who);
        }});
    }
}

}  // namespace vicemenu
