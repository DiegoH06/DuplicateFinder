#pragma once
#include "../models/ScanResult.hpp"

namespace duplicate_finder {
    // Renderizan el mismo resultado para terminal o para consumidores JSON.
    void print_human_report(const ScanResult& result);
    void print_json_report(const ScanResult& result);
}
