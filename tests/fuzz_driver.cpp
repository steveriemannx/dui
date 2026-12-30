// Standalone deterministic mutation driver for the parser fuzz entry points.
// It works with any C++ toolchain and does not require libFuzzer; Clang users
// can also compile fuzz_parsers.cpp with -fsanitize=fuzzer in their own setup.

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size);

namespace {

uint32_t NextState(uint32_t& state)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

std::vector<uint8_t> ReadFile(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::vector<uint8_t>(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>());
}

} // namespace

int main(int argc, char** argv)
{
    size_t iterations = 1000;
    std::vector<std::string> paths;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--iterations") && ((i + 1) < argc)) {
            try {
                iterations = static_cast<size_t>(std::stoull(argv[++i]));
            } catch (...) {
                std::cerr << "invalid --iterations value\n";
                return 2;
            }
        } else if (arg == "--help") {
            std::cout << "Usage: dui_fuzz_parsers [--iterations N] [seed-file ...]\n";
            return 0;
        } else {
            paths.push_back(arg);
        }
    }

    std::vector<std::vector<uint8_t>> seeds;
    for (const std::string& path : paths) {
        std::vector<uint8_t> seed = ReadFile(path);
        if (seed.empty()) {
            std::cerr << "warning: empty or unreadable seed file: " << path << "\n";
        } else {
            seeds.push_back(std::move(seed));
        }
    }
    if (seeds.empty()) {
        // Built-in minimal seeds for XML, resource archive and image selectors.
        seeds.push_back({ 0, '<', 'W', 'i', 'n', 'd', 'o', 'w', '>', '<', 'L', 'a', 'b', 'e', 'l', '>', '<', '/', 'W', 'i', 'n', 'd', 'o', 'w', '>' });
        seeds.push_back({ 1, 'D', 'U', 'I', 'R', 1, 0, 0, 0, 0, 0, 0, 0 });
        seeds.push_back({ 2, 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A });
    }

    uint32_t state = 0x9E3779B9u;
    size_t inputCount = 0;
    for (size_t iteration = 0; iteration < iterations; ++iteration) {
        const std::vector<uint8_t>& seed = seeds[NextState(state) % seeds.size()];
        std::vector<uint8_t> input = seed;
        const size_t mutations = 1 + (NextState(state) % 4);
        for (size_t mutation = 0; mutation < mutations; ++mutation) {
            if (input.empty()) {
                input.push_back(static_cast<uint8_t>(NextState(state)));
                continue;
            }
            const uint32_t choice = NextState(state) % 3;
            const size_t index = NextState(state) % input.size();
            if (choice == 0) {
                input[index] ^= static_cast<uint8_t>(1u << (NextState(state) % 8));
            } else if (choice == 1) {
                input[index] = static_cast<uint8_t>(NextState(state));
            } else if (input.size() > 2) {
                input.erase(input.begin() + static_cast<std::ptrdiff_t>(index));
            }
        }
        LLVMFuzzerTestOneInput(input.data(), input.size());
        ++inputCount;
    }
    std::cout << "fuzz driver completed " << inputCount << " inputs\n";
    return 0;
}
