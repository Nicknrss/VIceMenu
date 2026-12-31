// A busca do menu: compara sem maiúsculas nem acentos, em latim e cirílico.
#pragma once
#include <string>
#include <string_view>

namespace vicemenu {

std::string plain(std::string_view utf8);
bool matches(std::string_view text, std::string_view plainQuery);  // todas as palavras, em qualquer ordem

}  // namespace vicemenu
