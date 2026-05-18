#include "io.h"
#include <fstream>
#include <ios>
#include <stdexcept>

namespace wf {

std::string read_file(const std::string& path) {
    // Открываем с флагом ate (курсор сразу в конце), узнаём размер через
    // tellg, выделяем строку нужного размера и читаем содержимое одним read().
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) throw std::runtime_error("Cannot open input file: " + path);

    const std::streamsize size = f.tellg();
    if (size < 0) throw std::runtime_error("Cannot determine size of: " + path);

    std::string buf(static_cast<std::size_t>(size), '\0');
    f.seekg(0, std::ios::beg);
    if (size > 0 && !f.read(buf.data(), size)) {
        throw std::runtime_error("Failed to read file: " + path);
    }
    return buf;
}

void write_results(const std::string& path,
                   const std::vector<std::pair<std::string, std::uint64_t>>& items) {
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open output file: " + path);
    for (const auto& kv : items) {
        f << kv.first << ": " << kv.second << '\n';
    }
    if (!f) throw std::runtime_error("Failed to write file: " + path);
}

} // namespace wf
