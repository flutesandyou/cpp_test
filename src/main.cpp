#include "io.h"
#include "word_counter.h"
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

void print_usage(std::ostream& os, const char* prog) {
    os << "Usage: " << prog << " <input.txt> <output.txt> [threads]\n"
       << "\n"
       << "Counts word frequencies in <input.txt>, including only words for\n"
       << "which SHA-256(previous_word + current_word) ends with a hex digit\n"
       << "in '0'..'7'. The first word of the text is skipped.\n"
       << "Output is written to <output.txt> as '<word>: <count>' lines,\n"
       << "sorted by count descending (then by word ascending).\n"
       << "\n"
       << "Arguments:\n"
       << "  <input.txt>   path to the input text file\n"
       << "  <output.txt>  path to the output file (will be overwritten)\n"
       << "  [threads]     worker thread count; 0 or omitted = auto\n"
       << "\n"
       << "Options:\n"
       << "  -h, --help    show this help and exit\n";
}

// Парсит беззнаковое целое из argv. Бросает std::invalid_argument с понятным
// сообщением, если строка не является валидным неотрицательным числом.
unsigned parse_threads(const char* s) {
    std::string_view sv(s);
    if (sv.empty()) {
        throw std::invalid_argument("threads: empty value");
    }
    for (char c : sv) {
        if (c < '0' || c > '9') {
            throw std::invalid_argument(
                std::string("threads: not a non-negative integer: '") + s + "'");
        }
    }
    try {
        unsigned long v = std::stoul(std::string(sv));
        if (v > 4096) {
            throw std::invalid_argument(
                std::string("threads: unreasonably large value: ") + s);
        }
        return static_cast<unsigned>(v);
    } catch (const std::out_of_range&) {
        throw std::invalid_argument(
            std::string("threads: value out of range: ") + s);
    }
}

} // namespace

int main(int argc, char** argv) {
    // -h / --help в любой позиции.
    for (int i = 1; i < argc; ++i) {
        std::string_view a(argv[i]);
        if (a == "-h" || a == "--help") {
            print_usage(std::cout, argv[0]);
            return 0;
        }
    }

    if (argc < 3 || argc > 4) {
        print_usage(std::cerr, argv[0]);
        return 1;
    }

    try {
        const std::string in_path  = argv[1];
        const std::string out_path = argv[2];
        unsigned threads = 0;
        if (argc == 4) {
            threads = parse_threads(argv[3]);
        }

        std::string text = wf::read_file(in_path);

        wf::CountOptions opts;
        opts.threads = threads;

        auto freq = wf::count_words(text, opts);
        auto sorted = wf::sort_by_freq_desc(freq);
        wf::write_results(out_path, sorted);

        std::cout << "Processed " << text.size() << " bytes, "
                  << "unique words passed filter: " << sorted.size() << '\n';
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 2;
    }
}
