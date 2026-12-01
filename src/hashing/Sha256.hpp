#pragma once

#include <filesystem>
#include <string>

namespace duplicate_finder {

// Calcula SHA-256 por bloques; devuelve false y describe fallos normales de E/S en error.
bool sha256_file(const std::filesystem::path& path, std::string& digest, std::string& error);

} // namespace duplicate_finder
