#include "rng.h"

#include <random>

namespace
{
    std::mt19937& Generator(void)
    {
        static std::mt19937 generator(std::random_device{}());
        return generator;
    }
}

int rng::Int(int min, int max)
{
    if (min >= max)
        return min;

    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(Generator());
}

float rng::Float(float min, float max)
{
    if (min >= max)
        return min;

    std::uniform_real_distribution<float> distribution(min, max);
    return distribution(Generator());
}

bool rng::Chance(float probability)
{
    if (probability <= 0.0f)
        return false;

    if (probability >= 1.0f)
        return true;

    return Float(0.0f, 1.0f) < probability;
}
