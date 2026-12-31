// Textos do menu. O inglês fica no próprio código, ao lado de onde é usado; os outros idiomas são arquivos
// VIceMenu\lang\<código>.ini. Uma chave que falte num arquivo aparece em inglês.
#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace vicemenu {

struct Language { const char* code; const char* name; };
const std::vector<Language>& languages();
// Índice em languages(); um código desconhecido vira inglês.
int languageIndex(std::string_view code);

// Troca o idioma em uso. false quando o arquivo não pôde ser lido (e aí vale o inglês).
bool loadLanguage(const std::filesystem::path& langDir, std::string_view code);

// O mesmo, com o conteúdo do arquivo já em mãos.
void useLanguageText(std::string_view text);

std::string tr(const char* key, const char* english);
// Para guardar num arquivo um item do menu sem depender do idioma: o texto vira a chave dele, e a chave vira o texto.
// Um nome próprio, que não passou por tr(), fica como está.
std::string keyOfText(const std::string& text);
std::string textOfKey(const std::string& key);
// Troca {0} e {1} pelos valores.
std::string fillIn(std::string text, std::string_view a, std::string_view b = {});

}  // namespace vicemenu
