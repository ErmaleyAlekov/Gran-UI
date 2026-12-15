#ifndef GRAN_TESTS_GENERATED_INPUTS_HPP
#define GRAN_TESTS_GENERATED_INPUTS_HPP

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <string_view>

namespace support
{
    // Начальное состояние печатается в ночном CI / The nightly CI prints the seed.
    inline unsigned inputSeed()
    {
        const auto* env = std::getenv("GRAN_TEST_SEED");
        if (!env) return 49483u;
        const std::string_view text(env);
        std::uint32_t seed = 0;
        const auto end = text.data() + text.size();
        const auto parsed = std::from_chars(text.data(), end, seed);
        if (parsed.ec != std::errc{} || parsed.ptr != end)
            throw std::invalid_argument("GRAN_TEST_SEED: expected 0..4294967295");
        return seed;
    }

    inline std::mt19937 inputGenerator() { return std::mt19937(inputSeed()); }

    inline unsigned inputRounds() { return std::getenv("GRAN_TEST_SEED") ? 64 : 4; }
}

#endif
