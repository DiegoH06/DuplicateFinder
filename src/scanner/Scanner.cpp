#include "Scanner.hpp"
#include "../hashing/Sha256.hpp"

#include <algorithm>
#include <map>
#include <system_error>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace duplicate_finder {
namespace {
bool is_reparse_point(const std::filesystem::path& path) {
#ifdef _WIN32
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
    std::error_code ec;
    return std::filesystem::is_symlink(std::filesystem::symlink_status(path, ec));
#endif
}
void add_error(ScanResult& result, const std::filesystem::path& path, const std::string& message) {
    result.errors.push_back(path.string() + ": " + message);
}
}

ScanResult scan_directory(const std::filesystem::path& root, const ScanOptions& options) {
    ScanResult result;
    std::map<std::uintmax_t, std::vector<std::filesystem::path>> by_size;
    std::error_code ec;
    const auto root_status = std::filesystem::symlink_status(root, ec);
    if (ec || !std::filesystem::is_directory(root_status) || is_reparse_point(root)) {
        add_error(result, root, ec ? ec.message() : "La ruta no es un directorio válido o es un punto de reanálisis");
        return result;
    }

    auto process_file = [&](const std::filesystem::path& path) {
        if (is_reparse_point(path)) return;
        std::error_code file_ec;
        const auto status = std::filesystem::symlink_status(path, file_ec);
        if (file_ec) { add_error(result, path, file_ec.message()); return; }
        if (!std::filesystem::is_regular_file(status)) return;
        ++result.filesDiscovered;
        const auto size = std::filesystem::file_size(path, file_ec);
        if (file_ec) { add_error(result, path, "No se pudo obtener el tamaño: " + file_ec.message()); return; }
        by_size[size].push_back(path);
    };

    if (options.recursive) {
        std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end;
        if (ec) add_error(result, root, "No se pudo iniciar el recorrido: " + ec.message());
        while (it != end) {
            const auto path = it->path();
            if (is_reparse_point(path)) {
                std::error_code status_ec;
                if (it->is_directory(status_ec)) it.disable_recursion_pending();
            } else {
                std::error_code status_ec;
                if (it->is_directory(status_ec)) {
                    if (status_ec) add_error(result, path, status_ec.message());
                } else process_file(path);
            }
            it.increment(ec);
            if (ec) { add_error(result, path, "Error al recorrer: " + ec.message()); ec.clear(); }
        }
    } else {
        std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end;
        if (ec) add_error(result, root, "No se pudo iniciar el recorrido: " + ec.message());
        while (it != end) {
            process_file(it->path());
            const auto path = it->path();
            it.increment(ec);
            if (ec) { add_error(result, path, "Error al recorrer: " + ec.message()); ec.clear(); }
        }
    }

    for (const auto& item : by_size) {
        if (item.second.size() < 2) continue;
        std::map<std::string, std::vector<std::filesystem::path>> by_hash;
        for (const auto& path : item.second) {
            std::error_code before_ec;
            const auto before_size = std::filesystem::file_size(path, before_ec);
            const auto before_time = std::filesystem::last_write_time(path, before_ec);
            std::string digest, message;
            if (before_ec || !sha256_file(path, digest, message)) {
                add_error(result, path, before_ec ? "No se pudo consultar antes de leer: " + before_ec.message() : message);
                continue;
            }
            ++result.filesHashed;
            std::error_code after_ec;
            const auto after_size = std::filesystem::file_size(path, after_ec);
            const auto after_time = std::filesystem::last_write_time(path, after_ec);
            if (after_ec || before_size != after_size || before_time != after_time) {
                add_error(result, path, "El archivo cambió durante el análisis; se omitió su hash");
                continue;
            }
            by_hash[digest].push_back(path);
        }
        for (const auto& group : by_hash) {
            if (group.second.size() < 2) continue;
            DuplicateGroup duplicate{item.first, group.second};
            result.duplicateFiles += duplicate.paths.size();
            result.recoverableBytes += duplicate.size * (duplicate.paths.size() - 1);
            result.groups.push_back(std::move(duplicate));
        }
    }
    std::sort(result.groups.begin(), result.groups.end(), [](const auto& a, const auto& b) {
        if (a.size != b.size) return a.size > b.size;
        return a.paths.front().string() < b.paths.front().string();
    });
    return result;
}
}
