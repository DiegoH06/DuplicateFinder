#pragma once
#include "../models/ScanResult.hpp"

namespace duplicate_finder {
void print_human_report(const ScanResult& result);
void print_json_report(const ScanResult& result);
}
