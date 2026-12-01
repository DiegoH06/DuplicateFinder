#pragma once

#include "../models/ScanResult.hpp"
#include <filesystem>
#include <functional>

namespace duplicate_finder {
// El callback opcional permite observar o coordinar el escaneo después de cada hash.
struct ScanOptions {
    bool recursive = true;
    std::function<void(const std::filesystem::path&)> after_hash;
};
// Recorre root y devuelve grupos, contadores y errores sin modificar archivos.
ScanResult scan_directory(const std::filesystem::path& root, const ScanOptions& options);
}
