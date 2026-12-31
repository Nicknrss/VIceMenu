// Bogdy Menu - corner notifications: up to four cards, top right, drawn by src/vice/look.cpp.
#include "toast.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <main.h>

#include <algorithm>
#include <string>
#include <vector>

#include "vice/look.h"

namespace toast {
namespace {
struct Note { std::string text; float life, left; };
SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<Note> g_notes;

}  // namespace

void push(const char* utf8) {
    if (!utf8 || !*utf8) return;
    std::string s = utf8;
    const float life = std::min(10.f, 4.f + float(s.size()) * 0.035f);
    AcquireSRWLockExclusive(&g_lock);
    if (g_notes.size() >= 4) g_notes.erase(g_notes.begin());
    g_notes.push_back({std::move(s), life, life});
    ReleaseSRWLockExclusive(&g_lock);
}

void draw(float dt) {
    AcquireSRWLockExclusive(&g_lock);
    for (Note& n : g_notes) n.left -= dt;  // dt is clamped, so a loading hitch does not eat a card
    g_notes.erase(std::remove_if(g_notes.begin(), g_notes.end(), [](const Note& n) { return n.left <= 0.f; }), g_notes.end());
    const std::vector<Note> notes = g_notes;
    ReleaseSRWLockExclusive(&g_lock);
    if (notes.empty()) return;

    std::vector<vicelook::Note> cards;  // VIceMenu: o nosso visual
    for (const Note& n : notes) cards.push_back({n.text, std::max(0.f, std::min(std::min(1.f, (n.life - n.left) / 0.22f), std::min(1.f, n.left / 0.35f)))});
    vicelook::drawNotes(cards);
}
}  // namespace toast
