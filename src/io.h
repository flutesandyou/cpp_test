#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf {

// Прочитать файл целиком в строку. Бросает std::runtime_error при ошибке.
std::string read_file(const std::string& path);

// Записать пары "<слово>: <частота>" в файл, по одной паре на строку.
// Бросает std::runtime_error при ошибке.
void write_results(const std::string& path,
                   const std::vector<std::pair<std::string, std::uint64_t>>& items);

} // namespace wf
