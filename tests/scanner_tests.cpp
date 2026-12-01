#include "../src/scanner/Scanner.hpp"
#include "../src/hashing/Sha256.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    namespace fs = std::filesystem;
    // Vector de referencia publicado para validar implementación, relleno y formato hexadecimal.
    const auto hash_fixture = fs::temp_directory_path() / ("DuplicateFinder-sha256-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".txt");
    { std::ofstream out(hash_fixture, std::ios::binary); out << "abc"; }
    std::string digest, hash_error;
    const bool hash_ok = duplicate_finder::sha256_file(hash_fixture, digest, hash_error);
    fs::remove(hash_fixture);
    if (!hash_ok || digest != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") {
        std::cerr << "SHA-256 known-vector check failed. " << hash_error << '\n';
        return 1;
    }
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("DuplicateFinder-stability-" + std::to_string(stamp));
    fs::create_directories(root);
    const auto changed = root / "race-a.bin";
    const auto peer = root / "race-b.bin";
    { std::ofstream out(changed, std::ios::binary); out << "same fixture"; }
    { std::ofstream out(peer, std::ios::binary); out << "same fixture"; }
    // El callback introduce el cambio de forma determinista justo después del hash,
    // evitando depender de temporización o velocidad del disco en esta prueba.
    duplicate_finder::ScanOptions options;
    options.after_hash = [&](const fs::path& path) {
        if (path == changed) { std::ofstream out(path, std::ios::binary | std::ios::app); out << " changed"; }
    };
    const auto result = duplicate_finder::scan_directory(root, options);
    fs::remove_all(root);
    for (const auto& error : result.errors) {
        if (error.find("cambió durante el análisis") != std::string::npos) {
            std::cout << "SHA-256 and concurrent modification checks passed.\n";
            return 0;
        }
    }
    std::cerr << "Concurrent modification was not reported.\n";
    return 1;
}
