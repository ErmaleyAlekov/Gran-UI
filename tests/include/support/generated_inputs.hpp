#ifndef GRAN_TESTS_GENERATED_INPUTS_HPP
#define GRAN_TESTS_GENERATED_INPUTS_HPP

#include <cstdlib>
#include <random>

namespace support
{
    // Начальное состояние печатается в ночном CI / The nightly CI prints the seed.
    inline std::mt19937 inputGenerator()
    {
        const auto* seed = std::getenv("GRAN_TEST_SEED");
        return std::mt19937(seed ? static_cast<unsigned>(std::strtoul(seed, nullptr, 10)) : 49483u);
    }

    inline unsigned inputRounds() { return std::getenv("GRAN_TEST_SEED") ? 64 : 4; }
}

#endif
