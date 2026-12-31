// Jogador, procurado, dinheiro e perfil criminal.
#include <algorithm>
#include <cmath>
#include <string>

#include "core/app.h"
#include "core/hook_extras.h"
#include "i18n/texts.h"
#include "pages/pages.h"

namespace vicemenu {

namespace {

constexpr int64_t kWalletMost = 20000;  // o jogo não guarda mais que isso na carteira
constexpr double kAmounts[] = {100, 500, 1000, 2500, 5000, 10000, 20000, 50000, 100000, 250000, 500000, 1000000, 5000000};

std::string dollars(int64_t value) {
    std::string digits = std::to_string(value < 0 ? -value : value);
    for (int at = static_cast<int>(digits.size()) - 3; at > 0; at -= 3) digits.insert(at, " ");
    return (value < 0 ? "-$" : "$") + digits;
}

std::string balance(Account account) {
    const auto get = hookExtras().moneyGet;
    const int64_t value = get ? get(static_cast<int>(account)) : -1;
    return value < 0 ? "-" : dollars(value);
}

void pay(App& app, Account account, int64_t amount) {
    app.jobs.start([&app, account, amount] {
        const HookExtras& hook = hookExtras();
        if (!hook.moneyAdd || !hook.moneyGet) return tellOldHook(app);
        log("money: account " + std::to_string(static_cast<int>(account)) + ", " + std::to_string(amount));
        if (amount == 0 || hook.moneyAdd(static_cast<int>(account), amount)) app.notices.push(NoticeKind::Done, tr("money.done", "Done. The balance changes in a moment."));
        else app.notices.push(NoticeKind::Error, tr("money.refused", "The game refused it. During a mission, or before the account exists, it can't be done."));
    });
}

std::vector<std::string> tierNames() {
    return {tr("profile.professional", "Professional"), tr("profile.hardened", "Hardened"), tr("profile.violent", "Violent"),
            tr("profile.psycho", "Psycho"), tr("profile.irredeemable", "Irredeemable")};
}

std::string profileNow(App& app, Lead who) {
    return tierNames()[static_cast<size_t>(app.profile.shown(who))] + " (" + std::to_string(std::lround(app.profile.score(who))) + ")";
}

void leadProfile(App& app, Page& page, Lead who, const char* name) {
    int& pick = app.profilePick[static_cast<int>(who)];
    pick = static_cast<int>(app.profile.shown(who));
    page.header(name);
    page.info(tr("profile.now", "Now"), {}, tr("profile.now.help", "The profile and the honor the game has at this moment."));
    page.items.back().live = [&app, who] { return profileNow(app, who); };
    page.list(tr("profile.pick", "Profile"), tr("profile.pick.help", "Choose with left and right, then press Enter or A. It changes at once."), tierNames(),
              [&pick] { return pick; }, [&pick](int index) { pick = index; });
    page.items.back().run = [&app, &pick, who, name] {
        const bool done = app.profile.set(who, static_cast<Tier>(pick));
        log(std::string("profile: ") + name + " to " + std::to_string(pick) + (done ? ", done" : ", refused"));
        app.notices.push(done ? NoticeKind::Done : NoticeKind::Error,
                         std::string(name) + ": " + (done ? profileNow(app, who) : tr("profile.refused", "the game didn't accept the change.")));
        app.menu.refresh();
    };
    page.number(tr("profile.score", "Honor"), tr("profile.score.help", "From -100, the worst, to 10, the best. It changes at once."),
                Profile::kMinScore, Profile::kMaxScore, 1, [&app, who] { return std::round(app.profile.score(who)); },
                [&app, &pick, who](double value) {
                    app.profile.setScore(who, static_cast<float>(value));
                    pick = static_cast<int>(app.profile.shown(who));
                });
    page.toggle(tr("profile.lock", "Lock the profile"), tr("profile.lock.help", "Whatever you do, profile and honor stay as they are now."),
                [&app, who] { return app.profile.locked(who); }, [&app, who](bool on) { app.profile.lock(who, on); });
}

}  // namespace

void tellOldHook(App& app) {
    app.notices.push(NoticeKind::Error, tr("game.old_hook", "This needs a newer ViceHook.dll than the one in this port."));
}

void cheat(App& app, Page& page, std::string label, std::string help, bool Cheats::*which) {
    page.toggle(std::move(label), std::move(help), [&app, which] { return app.settings.cheats.*which; },
                [&app, which](bool on) { app.setCheat(which, on); });
}

void definePlayerPages(App& app) {
    app.menu.define("player", {[] { return tr("player.title", "Player"); }, [&app](Page& page) {
        cheat(app, page, tr("player.invincible", "Invincible"), tr("player.invincible.help", "Nothing hurts you."), &Cheats::invincible);
        page.action(tr("player.heal", "Heal"), tr("player.heal.help", "Fills your health, stamina and focus."), [&app] {
            healPlayer();
            app.notices.push(NoticeKind::Done, tr("player.healed", "Good as new."));
        });
        cheat(app, page, tr("player.stamina", "Endless stamina and focus"), {}, &Cheats::stamina);
        cheat(app, page, tr("player.invisible", "Invisible"), tr("player.invisible.help", "Nobody sees your character, and neither do you."), &Cheats::invisible);
        cheat(app, page, tr("player.ragdoll", "Never fall over"), {}, &Cheats::noRagdoll);
        cheat(app, page, tr("player.jump", "Super jump"), tr("player.jump.help", "Turn on Invincible too: the landing hurts."), &Cheats::superJump);
        cheat(app, page, tr("player.one_hit", "Knock out in one hit"), {}, &Cheats::oneHit);
        cheat(app, page, tr("player.punch", "Super punch"), {}, &Cheats::superPunch);
        cheat(app, page, tr("player.field", "Force field"), tr("player.field.help", "Pushes away whoever comes close."), &Cheats::forceField);
        cheat(app, page, tr("player.slam", "Ground slam"), tr("player.slam.help", "Landing from a jump throws everything around you."), &Cheats::groundSlam);
        page.action(tr("player.clean", "Clean up"), tr("player.clean.help", "Takes off blood, dirt and water."), [] { cleanPlayer(); });
        page.number(tr("player.max_health", "Maximum health"), {}, 1, 5, 0.5, [&app] { return app.settings.cheats.maxHealth; },
                    [&app](double value) { app.settings.cheats.maxHealth = value; }, times);
        page.number(tr("player.speed", "Running speed"), {}, 1, 3, 0.25, [&app] { return app.settings.cheats.runSpeed; },
                    [&app](double value) { app.settings.cheats.runSpeed = value; }, times);
    }});

    app.menu.define("wanted", {[] { return tr("wanted.title", "Wanted level"); }, [&app](Page& page) {
        page.info(tr("wanted.now", "Stars now"), std::to_string(wantedLevel()));
        page.items.back().live = [] { return std::to_string(wantedLevel()); };
        page.action(tr("wanted.clear", "Lose the police"), tr("wanted.clear.help", "Takes all your stars away."), [&app] {
            app.settings.cheats.wantedLock = -1;
            setWanted(0);
        });
        cheat(app, page, tr("wanted.never", "Never wanted"), tr("wanted.never.help", "You don't get any stars while this is on."), &Cheats::neverWanted);
        page.number(tr("wanted.pick", "Choose the stars"), tr("wanted.pick.help", "Then use one of the two options below."), 0, 5, 1,
                    [&app] { return app.settings.cheats.wantedPick; },
                    [&app](double value) {
                        Cheats& now = app.settings.cheats;
                        now.wantedPick = static_cast<int>(value);
                        if (now.wantedLock >= 0) now.wantedLock = now.wantedPick;
                    });
        page.action(tr("wanted.set", "Set this level"), {}, [&app] {
            if (app.settings.cheats.neverWanted) app.setCheat(&Cheats::neverWanted, false);
            app.settings.cheats.wantedLock = -1;
            // Quem faz é a fibra dos efeitos, depois de desligar o "nunca procurado".
            app.settings.cheats.wantedOnce = app.settings.cheats.wantedPick;
        });
        page.toggle(tr("wanted.lock", "Lock at this level"), tr("wanted.lock.help", "The stars don't go up or down."),
                    [&app] { return app.settings.cheats.wantedLock >= 0; },
                    [&app](bool on) {
                        if (on && app.settings.cheats.neverWanted) app.setCheat(&Cheats::neverWanted, false);
                        app.settings.cheats.wantedLock = on ? app.settings.cheats.wantedPick : -1;
                    });
        cheat(app, page, tr("wanted.patrols", "No random patrols"), {}, &Cheats::fewerCops);
        cheat(app, page, tr("wanted.police", "Police ignore you"), {}, &Cheats::policeIgnore);
        cheat(app, page, tr("wanted.everyone", "Everyone ignores you"), {}, &Cheats::everyoneIgnore);
    }});

    app.menu.define("money", {[] { return tr("money.title", "Money"); }, [&app](Page& page) {
        const auto account = [&page](std::string label, Account which, std::string help) {
            page.info(std::move(label), balance(which), std::move(help));
            page.items.back().live = [which] { return balance(which); };
        };
        account(tr("money.wallet", "Wallet"), Account::Wallet, tr("money.wallet.help", "The game keeps $20,000 here at most."));
        account(tr("money.stash", "Stash"), Account::Stash, {});
        account(tr("money.bank", "Bank account"), Account::Bank, tr("money.bank.help", "The story opens it in chapter 1."));
        std::vector<std::string> amounts;
        for (double amount : kAmounts) amounts.push_back(dollars(static_cast<int64_t>(amount)));
        page.toggle(tr("money.lock_wallet", "Lock the wallet"), tr("money.lock.help", "Keeps the amount it has now."), [&app] { return app.settings.cheats.walletLocked; },
                    [&app](bool on) { app.settings.cheats.walletLocked = on; });
        page.toggle(tr("money.lock_bank", "Lock the bank"), tr("money.lock.help", "Keeps the amount it has now."), [&app] { return app.settings.cheats.bankLocked; },
                    [&app](bool on) { app.settings.cheats.bankLocked = on; });
        page.header(tr("money.change", "Change"));
        page.list(tr("money.amount", "Amount"), tr("money.amount.help", "Used by the options below. Save the game first."), amounts,
                  [&app] { return app.moneyPick; }, [&app](int index) { app.moneyPick = index; });
        const auto amount = [&app] { return static_cast<int64_t>(kAmounts[app.moneyPick]); };
        page.action(tr("money.add_wallet", "Add to the wallet"), tr("money.wallet.help", "The game keeps $20,000 here at most."), [&app, amount] { pay(app, Account::Wallet, amount()); });
        page.action(tr("money.add_stash", "Add to the stash"), {}, [&app, amount] { pay(app, Account::Stash, amount()); });
        page.action(tr("money.add_bank", "Add to the bank"), tr("money.bank.help", "The story opens it in chapter 1."), [&app, amount] { pay(app, Account::Bank, amount()); });
        page.action(tr("money.set_wallet", "Set the wallet to this amount"), tr("money.set_wallet.help", "Adds or takes what is missing."), [&app, amount] {
            const auto get = hookExtras().moneyGet;
            const int64_t now = get ? get(static_cast<int>(Account::Wallet)) : 0;
            if (now >= 0) pay(app, Account::Wallet, std::min(amount(), kWalletMost) - now);
        });
        page.action(tr("money.take_wallet", "Take from the wallet"), {}, [&app, amount] { pay(app, Account::Wallet, -amount()); });
        page.action(tr("money.take_bank", "Take from the bank"), {}, [&app, amount] { pay(app, Account::Bank, -amount()); });
    }});

    app.menu.define("profile", {[] { return tr("profile.title", "Honor"); }, [&app](Page& page) {
        leadProfile(app, page, Lead::Jason, "Jason");
        leadProfile(app, page, Lead::Lucia, "Lucia");
    }});
}

}  // namespace vicemenu
