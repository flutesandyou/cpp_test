#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace wf {

using WordFreq = std::unordered_map<std::string, std::uint64_t>;

struct CountOptions {
    // Количество потоков. 0 => std::thread::hardware_concurrency().
    unsigned threads = 0;
    // Минимальный размер блока (байт), ниже которого распараллеливание не имеет смысла.
    std::size_t min_chunk_bytes = 64 * 1024;
};

// Подсчитывает частоту слов в `text`, учитывая только те слова `w_i` (i >= 1),
// для которых SHA-256(w_{i-1} + w_i) заканчивается на hex-символ '0'..'7'
// (т.е. младший нибл последнего байта < 8).
// Слова — последовательности не-whitespace символов (по `std::isspace`).
WordFreq count_words(std::string_view text, const CountOptions& opts = {});

// Сортировка результата по убыванию частоты, при равенстве — по слову (lex.).
std::vector<std::pair<std::string, std::uint64_t>>
sort_by_freq_desc(const WordFreq& m);

} // namespace wf
