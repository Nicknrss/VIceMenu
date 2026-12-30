// Leitura e gravação de arquivos pequenos, sem depender do ViceHook.
#pragma once
#include <filesystem>
#include <string>

namespace vicemenu {

enum class ReadResult { Ok, Missing, Failed };

ReadResult readFile(const std::filesystem::path& path, std::string& out);
// Grava num temporário e troca de uma vez: uma queda no meio nunca deixa o arquivo pela metade.
bool writeFileAtomic(const std::filesystem::path& path, const std::string& text);

}  // namespace vicemenu
