#pragma once

#include "../models/ScanResult.hpp"
#include <filesystem>

namespace duplicate_finder {
struct ScanOptions { bool recursive = true; };
ScanResult scan_directory(const std::filesystem::path& root, const ScanOptions& options);
}
