#pragma once
#include <iostream>
// Mantiene la sintaxis publicada de la CLI en un único punto.
inline void print_help() {
    std::cout << "DuplicateFinder - detector de archivos duplicados\n\n"
              << "Uso:\n  DuplicateFinder scan <directorio> [--recursive] [--json]\n"
              << "  DuplicateFinder version\n  DuplicateFinder help\n\n"
              << "El recorrido es recursivo por defecto. El analisis es de solo lectura.\n";
}
