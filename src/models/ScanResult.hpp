#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace duplicate_finder {

struct DuplicateGroup {
    std::uintmax_t size = 0;
    std::vector<std::filesystem::path> paths;
};

struct ScanResult {
    std::uintmax_t filesDiscovered = 0;
    std::uintmax_t filesHashed = 0;
    std::uintmax_t duplicateFiles = 0;
    std::uintmax_t recoverableBytes = 0;
    std::vector<DuplicateGroup> groups;
    std::vector<std::string> errors;
};

} // namespace duplicate_finder
