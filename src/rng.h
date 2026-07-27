#ifndef RNG_H
#define RNG_H

/*
 * One shared random generator.
 *
 * Every spawn site used to build its own std::random_device and std::mt19937 -- seeding a
 * full Mersenne Twister per coin, per enemy and again on every enemy shot. Single threaded,
 * so a function-local static generator is all that is needed.
 */
namespace rng
{
    // Both bounds inclusive.
    int Int(int min, int max);
    float Float(float min, float max);

    // True with the given probability (0..1).
    bool Chance(float probability);
}

#endif // RNG_H
