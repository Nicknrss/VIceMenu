// Listas grandes, geradas por tools/make_catalogs.py. Não depende do jogo.
#pragma once
#include "game/models.h"

namespace vicemenu {

struct CatalogEntry { const char* group; const char* name; const char* id; };

Span<CatalogEntry> bodyParts();     // grupo: modelo do veículo, "*" serve em todos; id: a peça sem "vehiclemod_"
Span<CatalogEntry> clothes();       // grupo: tipo|men ou tipo|women; id: o item
Span<CatalogEntry> props();         // id: o modelo
Span<CatalogEntry> clips();         // id: pasta|animação
Span<CatalogEntry> mapPlaces();     // id: x y
Span<CatalogEntry> animalModels();
Span<CatalogEntry> stations();

// O guia do VIce Codex. Os nomes dos lugares estão em português, como lá.
struct CodexKind { const char* id; const char* name; };
struct CodexPlace { int kind; const char* name; float x, y; };
struct CodexCode { const char* name; const char* area; const char* codes; };
Span<CodexKind> codexKinds();
Span<CodexPlace> codexPlaces();
Span<CodexCode> codexCodes();

}  // namespace vicemenu
