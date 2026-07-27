#ifndef PARTICLES_H
#define PARTICLES_H

#include <SFML/Graphics.hpp>
#include <vector>

/*
 * A small particle field, shared by everything that needs to throw sparks.
 *
 * The game previously had no particles at all: a kill was a sprite vanishing behind an
 * explosion animation, a hit had no feedback, and the aircraft flew with nothing coming out
 * of the back. Most of the sense of impact in an arcade game comes from this kind of
 * short-lived debris, so it is worth having one place that does it well.
 *
 * Particles are pure decoration -- nothing here affects collisions or scoring.
 */
typedef enum
{
    PARTICLE_EXHAUST,   // engine wash trailing the player
    PARTICLE_SPARK,     // bullet or missile connecting
    PARTICLE_DEBRIS,    // something destroyed
    PARTICLE_SPARKLE    // coin collected
} particle_kind_t;

class ParticleField
{
public:
    void Emit(sf::Vector2f position, particle_kind_t kind, int count);
    void Update(sf::Time frameRate);
    void Draw(sf::RenderWindow* window);
    void Clear(void);

private:
    struct Particle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life;         // counts down to zero
        float maxLife;
        float radius;
        float gravity;
        sf::Color colour;
        bool square;        // debris is chunky; everything else is round
    };

    std::vector<Particle> _particles;
};

#endif // PARTICLES_H
