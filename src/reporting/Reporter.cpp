#include "Reporter.hpp"
#include <iostream>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace duplicate_finder {
namespace {
// Emite rutas UTF-8 en ambos formatos, convirtiendo desde UTF-16 en Windows.
std::string path_utf8(const std::filesystem::path& path) {
#ifdef _WIN32
    const auto wide = path.wstring();
    if (wide.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), out.data(), count, nullptr, nullptr);
    return out;
#else
    const auto encoded = path.u8string();
    return std::string(reinterpret_cast<const char*>(encoded.data()), encoded.size());
#endif
}
// Escapa comillas, barras inversas y controles para conservar JSON válido.
std::string json_escape(const std::string& value) {
    std::string out;
    for (unsigned char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: if (c < 0x20) { const char hex[]="0123456789abcdef"; out += "\\u00"; out += hex[c>>4]; out += hex[c&15]; } else out += static_cast<char>(c);
        }
    }
    return out;
}
}
// Informe para lectura humana; muestra el tamaño de cada miembro y los errores parciales.
void print_human_report(const ScanResult& result) {
    std::cout << "Archivos encontrados: " << result.filesDiscovered << '\n'
              << "Archivos con hash calculado: " << result.filesHashed << '\n'
              << "Grupos duplicados: " << result.groups.size() << '\n'
              << "Archivos en grupos duplicados: " << result.duplicateFiles << '\n'
              << "Espacio potencialmente recuperable: " << result.recoverableBytes << " bytes\n";
    for (std::size_t i = 0; i < result.groups.size(); ++i) {
        const auto& group = result.groups[i];
        std::cout << "\nGrupo " << (i + 1) << " (" << group.paths.size() << " archivos, " << group.size << " bytes cada uno):\n";
        for (const auto& path : group.paths) std::cout << "  " << path_utf8(path) << '\n';
    }
    if (!result.errors.empty()) {
        std::cout << "\nArchivos o rutas que no pudieron analizarse (" << result.errors.size() << "):\n";
        for (const auto& error : result.errors) std::cout << "  " << error << '\n';
    }
}
// Serialización JSON manual para evitar dependencias externas.
void print_json_report(const ScanResult& result) {
    std::cout << "{\n  \"files_discovered\": " << result.filesDiscovered
              << ",\n  \"files_hashed\": " << result.filesHashed
              << ",\n  \"duplicate_groups\": " << result.groups.size()
              << ",\n  \"duplicate_files\": " << result.duplicateFiles
              << ",\n  \"recoverable_bytes\": " << result.recoverableBytes << ",\n  \"groups\": [";
    for (std::size_t i = 0; i < result.groups.size(); ++i) {
        const auto& group = result.groups[i];
        std::cout << (i ? "," : "") << "\n    {\"size_bytes\": " << group.size << ", \"paths\": [";
        for (std::size_t j = 0; j < group.paths.size(); ++j)
            std::cout << (j ? ", " : "") << "\"" << json_escape(path_utf8(group.paths[j])) << "\"";
        std::cout << "]}";
    }
    std::cout << "\n  ],\n  \"errors\": [";
    for (std::size_t i = 0; i < result.errors.size(); ++i)
        std::cout << (i ? ",\n    " : "\n    ") << "\"" << json_escape(result.errors[i]) << "\"";
    if (!result.errors.empty()) std::cout << '\n';
    std::cout << "  ]\n}\n";
}
}
