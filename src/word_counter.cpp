#include "word_counter.h"

#include <sha256.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <future>
#include <thread>

namespace wf {

namespace {

inline bool is_ws(unsigned char c) { return std::isspace(c) != 0; }

// SHA-256 от конкатенации двух буферов: скармливаем хешеру сначала `a`,
// затем `b` — результат такой же, как у SHA-256(a + b), но без построения
// промежуточной строки в памяти.
std::array<std::uint8_t, 32> sha256_pair(std::string_view a, std::string_view b) {
    SHA256 ctx;
    ctx.init();
    ctx.update(reinterpret_cast<const unsigned char*>(a.data()),
               static_cast<unsigned int>(a.size()));
    ctx.update(reinterpret_cast<const unsigned char*>(b.data()),
               static_cast<unsigned int>(b.size()));
    std::array<std::uint8_t, 32> out{};
    ctx.final(out.data());
    return out;
}

// Условие фильтра задания: hex-представление дайджеста заканчивается
// на символ из '0'..'7' ⇔ младший нибл последнего байта < 8.
inline bool hash_passes(const std::array<std::uint8_t, 32>& d) {
    return (d[31] & 0x0f) < 0x08;
}

// Найти начало предыдущего слова перед позицией `pos` в `text`.
// Возвращает [begin, end) предыдущего слова или {npos, npos}, если его нет.
struct Range { std::size_t b; std::size_t e; };

Range prev_word_before(std::string_view text, std::size_t pos) {
    std::size_t i = pos;
    while (i > 0 && is_ws(static_cast<unsigned char>(text[i - 1]))) --i;
    if (i == 0) return {std::string::npos, std::string::npos};
    std::size_t end = i;
    while (i > 0 && !is_ws(static_cast<unsigned char>(text[i - 1]))) --i;
    return {i, end};
}

// Обработать диапазон [begin, end) текста.
// `has_prev_external` — известно ли уже предыдущее слово (из предшествующего блока).
// `prev_external` — это слово (копия). Если has_prev_external == false и chunk
// содержит хотя бы одно слово, первое слово этого чанка считается "первым словом
// текста" и пропускается.
WordFreq process_range(std::string_view text,
                       std::size_t begin, std::size_t end,
                       bool has_prev_external,
                       std::string prev_external) {
    WordFreq local;

    std::string prev = std::move(prev_external);
    bool have_prev = has_prev_external;

    std::size_t i = begin;
    while (i < end) {
        while (i < end && is_ws(static_cast<unsigned char>(text[i]))) ++i;
        if (i >= end) break;
        std::size_t ws = i;
        while (i < end && !is_ws(static_cast<unsigned char>(text[i]))) ++i;
        std::string_view word(text.data() + ws, i - ws);

        if (have_prev) {
            auto d = sha256_pair(prev, word);
            if (hash_passes(d)) {
                ++local[std::string(word)];
            }
        }
        prev.assign(word.data(), word.size());
        have_prev = true;
    }
    return local;
}

} // namespace

WordFreq count_words(std::string_view text, const CountOptions& opts) {
    WordFreq result;
    if (text.empty()) return result;

    unsigned threads = opts.threads;
    if (threads == 0) {
        threads = std::thread::hardware_concurrency();
        if (threads == 0) threads = 1;
    }

    // Если текст слишком мал — однопоточно.
    if (text.size() < opts.min_chunk_bytes || threads == 1) {
        return process_range(text, 0, text.size(), /*has_prev_external=*/false, {});
    }

    // Разбиваем текст на `threads` примерно равных блоков, выравнивая границы
    // по whitespace, чтобы слова не разрезались.
    std::vector<std::size_t> bounds;
    bounds.reserve(threads + 1);
    bounds.push_back(0);
    for (unsigned i = 1; i < threads; ++i) {
        std::size_t target = (text.size() * i) / threads;
        // Двигаемся вперёд до ближайшего whitespace (или до конца).
        while (target < text.size() && !is_ws(static_cast<unsigned char>(text[target]))) ++target;
        // Затем пропускаем подряд идущие whitespace, чтобы граница стояла на
        // начале следующего слова (или на конце текста).
        while (target < text.size() && is_ws(static_cast<unsigned char>(text[target]))) ++target;
        if (target <= bounds.back()) target = bounds.back();
        bounds.push_back(target);
    }
    bounds.push_back(text.size());

    std::vector<std::future<WordFreq>> futs;
    futs.reserve(threads);

    for (unsigned i = 0; i < threads; ++i) {
        std::size_t b = bounds[i];
        std::size_t e = bounds[i + 1];
        if (b >= e) {
            // пустой блок
            futs.emplace_back(std::async(std::launch::deferred, [] { return WordFreq{}; }));
            continue;
        }

        bool has_prev = false;
        std::string prev;
        if (i > 0) {
            // Найти предыдущее слово непосредственно перед границей b.
            Range r = prev_word_before(text, b);
            if (r.b != std::string::npos) {
                has_prev = true;
                prev.assign(text.data() + r.b, r.e - r.b);
            }
        }

        futs.emplace_back(std::async(std::launch::async,
            [text, b, e, has_prev, prev = std::move(prev)]() mutable {
                return process_range(text, b, e, has_prev, std::move(prev));
            }));
    }

    for (auto& f : futs) {
        WordFreq local = f.get();
        if (result.empty()) {
            result = std::move(local);
        } else {
            for (auto& kv : local) {
                result[kv.first] += kv.second;
            }
        }
    }
    return result;
}

std::vector<std::pair<std::string, std::uint64_t>>
sort_by_freq_desc(const WordFreq& m) {
    std::vector<std::pair<std::string, std::uint64_t>> v(m.begin(), m.end());
    std::sort(v.begin(), v.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second) return a.second > b.second;
            return a.first < b.first;
        });
    return v;
}

} // namespace wf
