#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace duplicate_finder {

// Metadatos de un archivo regular descubierto; la ruta conserva su forma nativa.
struct FileRecord {
    std::filesystem::path path;
    std::filesystem::path filename;
    std::filesystem::path extension;
    std::uintmax_t size = 0;
};

// Archivos con igual tamaño y digest SHA-256; size corresponde a cada archivo.
struct DuplicateGroup {
    std::uintmax_t size = 0;
    std::vector<std::filesystem::path> paths;
};

// Resultado acumulado que desacopla el análisis de los formatos de salida.
struct ScanResult {
    // filesDiscovered cuenta archivos regulares; filesHashed cuenta hashes calculados,
    // incluso si después se descartan por detectar un cambio durante la lectura.
    std::uintmax_t filesDiscovered = 0;
    std::uintmax_t filesHashed = 0;
    // duplicateFiles incluye todos los miembros de los grupos; recoverableBytes
    // estima cuánto ocuparían las copias sobrantes si se conserva una por grupo.
    std::uintmax_t duplicateFiles = 0;
    std::uintmax_t recoverableBytes = 0;
    std::vector<FileRecord> files;
    std::vector<DuplicateGroup> groups;
    std::vector<std::string> errors;
};

} // namespace duplicate_finder
