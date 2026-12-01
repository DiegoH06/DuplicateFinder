#include "cli/Usage.hpp"
#include "reporting/Reporter.hpp"
#include "scanner/Scanner.hpp"
#include <iostream>
#include <string>

// Punto de entrada: valida la CLI, configura el análisis y delega el formato del informe.
int main(int argc, char* argv[]) {
    using namespace duplicate_finder;
    // Los errores de sintaxis usan 2; los errores encontrados durante el análisis usan 1.
    if (argc < 2) { print_help(); return 2; }
    const std::string command = argv[1];
    if (command == "help" || command == "--help" || command == "-h") { print_help(); return 0; }
    if (command == "version" || command == "--version") { std::cout << "DuplicateFinder 1.0.0\n"; return 0; }
    if (command != "scan") { std::cerr << "Comando desconocido: " << command << "\n"; print_help(); return 2; }
    if (argc < 3) { std::cerr << "Falta la ruta del directorio.\n"; print_help(); return 2; }
    // La recursión viene activada en ScanOptions; solo se desactiva explícitamente.
    bool json = false;
    ScanOptions options;
    for (int i = 3; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--json") json = true;
        else if (arg == "--recursive") options.recursive = true;
        else if (arg == "--no-recursive") options.recursive = false;
        else { std::cerr << "Opcion desconocida: " << arg << '\n'; return 2; }
    }
    // El scanner devuelve datos; main no mezcla el recorrido con la presentación.
    const auto result = scan_directory(std::filesystem::u8path(argv[2]), options);
    if (json) print_json_report(result); else print_human_report(result);
    return result.errors.empty() ? 0 : 1;
}
