#include "game/catalogs.h"

namespace vicemenu {

namespace {
#include "game/catalogs.inc"
#include "game/codex.inc"
template <class T, size_t N>
Span<T> span(const T (&items)[N]) { return {items, N}; }
}  // namespace

Span<CatalogEntry> bodyParts() { return span(kBodyParts); }
Span<CatalogEntry> clothes() { return span(kClothes); }
Span<CatalogEntry> props() { return span(kProps); }
Span<CatalogEntry> clips() { return span(kClips); }
Span<CatalogEntry> mapPlaces() { return span(kMapPlaces); }
Span<CatalogEntry> animalModels() { return span(kAnimalModels); }
Span<CatalogEntry> stations() { return span(kStations); }
Span<CodexKind> codexKinds() { return span(kCodexKinds); }
Span<CodexPlace> codexPlaces() { return span(kCodexPlaces); }
Span<CodexCode> codexCodes() { return span(kCodexCodes); }

}  // namespace vicemenu
