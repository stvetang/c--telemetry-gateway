// Converts a text capture of the STM32 output into a binary replay file.
// Usage: make_replay <input.txt> <output.bin> [repeat]
#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string_view>

#include "gateway/text_convert.hpp"

int main(int argc, char** argv) {
    if (argc < 3 || argc > 4) {
        std::cerr << "usage: make_replay <input.txt> <output.bin> [repeat]\n";
        return 2;
    }

    std::size_t repeat = 1;
    if (argc == 4) {
        const std::string_view arg = argv[3];
        const auto result = std::from_chars(arg.data(), arg.data() + arg.size(), repeat);
        if (result.ec != std::errc() || result.ptr != arg.data() + arg.size() || repeat == 0) {
            std::cerr << "repeat must be a positive integer\n";
            return 2;
        }
    }

    std::ifstream in(argv[1]);
    if (!in) {
        std::cerr << "cannot open input: " << argv[1] << "\n";
        return 1;
    }
    std::ofstream out(argv[2], std::ios::binary);
    if (!out) {
        std::cerr << "cannot open output: " << argv[2] << "\n";
        return 1;
    }

    const gateway::ConvertStats stats = gateway::convert_text_to_frames(in, out, repeat);
    std::cerr << stats.lines_ok << " lines converted, " << stats.lines_skipped
              << " skipped; wrote " << stats.frames_written << " frames ("
              << stats.frames_written * 16 << " bytes)\n";
    return 0;
}
