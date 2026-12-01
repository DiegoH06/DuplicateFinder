#pragma once

#include <filesystem>
#include <string>

namespace duplicate_finder {

// Returns an error instead of throwing for ordinary file I/O failures.
bool sha256_file(const std::filesystem::path& path, std::string& digest, std::string& error);

} // namespace duplicate_finder
