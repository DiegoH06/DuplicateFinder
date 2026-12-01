#include "Sha256.hpp"

#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace duplicate_finder {
namespace {
// Constantes de ronda definidas por SHA-256 (FIPS 180-4).
constexpr std::array<std::uint32_t, 64> K = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
// Rotación circular a la derecha, operación usada por las funciones sigma.
constexpr std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

// Estado incremental de SHA-256: acepta cualquier longitud y transforma bloques
// completos de 512 bits, conservando el fragmento final hasta recibir más datos.
class Sha256 {
public:
    void update(const unsigned char* data, std::size_t length) {
        total_ += length;
        while (length) {
            const auto take = (length < block_.size() - used_) ? length : block_.size() - used_;
            for (std::size_t i = 0; i < take; ++i) block_[used_ + i] = data[i];
            used_ += take; data += take; length -= take;
            if (used_ == block_.size()) { transform(block_.data()); used_ = 0; }
        }
    }
    // Añade el bit 1, ceros y la longitud original en bits según el formato SHA-256.
    std::string finish() {
        const std::uint64_t bits = static_cast<std::uint64_t>(total_) * 8;
        block_[used_++] = 0x80;
        if (used_ > 56) { while (used_ < 64) block_[used_++] = 0; transform(block_.data()); used_ = 0; }
        while (used_ < 56) block_[used_++] = 0;
        for (int i = 7; i >= 0; --i) block_[used_++] = static_cast<unsigned char>(bits >> (i * 8));
        transform(block_.data());
        std::ostringstream out;
        out << std::hex << std::setfill('0');
        for (auto value : state_) out << std::setw(8) << value;
        return out.str();
    }
private:
    // Expande 16 palabras del bloque a 64 y ejecuta las 64 rondas de compresión.
    void transform(const unsigned char* block) {
        std::uint32_t w[64];
        // Las primeras 16 palabras se interpretan en orden big-endian; las restantes
        // se derivan de las funciones sigma pequeña del estándar.
        for (int i = 0; i < 16; ++i)
            w[i] = (std::uint32_t(block[i*4]) << 24) | (std::uint32_t(block[i*4+1]) << 16) |
                   (std::uint32_t(block[i*4+2]) << 8) | std::uint32_t(block[i*4+3]);
        for (int i = 16; i < 64; ++i) {
            const auto s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            const auto s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        auto a=state_[0], b=state_[1], c=state_[2], d=state_[3], e=state_[4], f=state_[5], g=state_[6], h=state_[7];
        // Cada ronda combina sigma grande, Ch (elección) y Maj (mayoría) con K[i]
        // y w[i]; las sumas de uint32_t operan módulo 2^32.
        for (int i = 0; i < 64; ++i) {
            const auto s1=rotr(e,6)^rotr(e,11)^rotr(e,25), ch=(e&f)^((~e)&g);
            const auto t1=h+s1+ch+K[i]+w[i];
            const auto s0=rotr(a,2)^rotr(a,13)^rotr(a,22), maj=(a&b)^(a&c)^(b&c);
            const auto t2=s0+maj;
            h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        state_[0]+=a; state_[1]+=b; state_[2]+=c; state_[3]+=d;
        state_[4]+=e; state_[5]+=f; state_[6]+=g; state_[7]+=h;
    }
    // Vector inicial prescrito por el estándar; block_ retiene hasta 63 bytes pendientes.
    std::array<std::uint32_t,8> state_ = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::array<unsigned char,64> block_{};
    std::size_t used_ = 0;
    std::size_t total_ = 0;
};
}

bool sha256_file(const std::filesystem::path& path, std::string& digest, std::string& error) {
#ifdef _WIN32
    // OPEN_REPARSE_POINT abre la propia entrada para poder rechazarla sin seguirla;
    // el acceso secuencial y el búfer fijo permiten leer archivos grandes con memoria acotada.
    HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (handle == INVALID_HANDLE_VALUE) { error = "No se pudo abrir el archivo (Win32 " + std::to_string(GetLastError()) + ")"; return false; }
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(handle, &info) || (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
        error = "El elemento no es un archivo regular o es un punto de reanálisis";
        CloseHandle(handle);
        return false;
    }
    Sha256 hash;
    std::array<unsigned char, 1024 * 1024> buffer{};
    for (;;) {
        DWORD count = 0;
        if (!ReadFile(handle, buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr)) {
            error = "Error de lectura durante el cálculo SHA-256 (Win32 " + std::to_string(GetLastError()) + ")";
            CloseHandle(handle);
            return false;
        }
        if (count == 0) break;
        hash.update(buffer.data(), count);
    }
    CloseHandle(handle);
    digest = hash.finish();
    return true;
#else
    // Implementación portable de respaldo; ifstream cierra el recurso automáticamente.
    std::ifstream input(path, std::ios::binary);
    if (!input) { error = "No se pudo abrir el archivo"; return false; }
    Sha256 hash;
    std::array<unsigned char, 1024 * 1024> buffer{};
    while (input) {
        input.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count > 0) hash.update(buffer.data(), static_cast<std::size_t>(count));
    }
    if (!input.eof()) { error = "Error de lectura durante el cálculo SHA-256"; return false; }
    digest = hash.finish();
    return true;
#endif
}
} // namespace duplicate_finder
