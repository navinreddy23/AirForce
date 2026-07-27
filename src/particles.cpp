#include "particles.h"

#include "rng.h"

// Hard ceiling. A missile detonating in a crowd can request a lot at once, and unbounded
// growth would be the one way decoration could hurt the frame rate.
#define MAX_PARTICLES 700

void ParticleField::Emit(sf::Vector2f position, particle_kind_t kind, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (_particles.size() >= MAX_PARTICLES)
            return;

        Particle particle;
        particle.position = position;
        particle.square = false;
        particle.gravity = 0.0f;

        switch (kind)
        {
        case PARTICLE_EXHAUST:
            // Blown backwards out of the engine, fading from hot white through orange.
            particle.velocity = sf::Vector2f(rng::Float(-0.32f, -0.14f), rng::Float(-0.03f, 0.03f));
            particle.maxLife = rng::Float(14.0f, 26.0f);
            particle.radius = rng::Float(2.4f, 5.0f);
            particle.colour = sf::Color(255, rng::Int(190, 240), rng::Int(90, 150));
            break;

        case PARTICLE_SPARK:
            // Sprays outward from the point of impact.
            particle.velocity = sf::Vector2f(rng::Float(-0.45f, 0.45f), rng::Float(-0.45f, 0.45f));
            particle.maxLife = rng::Float(10.0f, 20.0f);
            particle.radius = rng::Float(1.8f, 3.6f);
            particle.colour = sf::Color(255, rng::Int(210, 250), rng::Int(120, 190));
            break;

        case PARTICLE_DEBRIS:
            // Heavier, tumbles and falls away.
            particle.velocity = sf::Vector2f(rng::Float(-0.30f, 0.30f), rng::Float(-0.36f, 0.10f));
            particle.maxLife = rng::Float(28.0f, 52.0f);
            particle.radius = rng::Float(2.6f, 5.4f);
            particle.gravity = 0.0016f;
            particle.colour = sf::Color(rng::Int(70, 120), rng::Int(60, 100), rng::Int(45, 70));
            particle.square = true;
            break;

        case PARTICLE_SPARKLE:
            // Rises gently, like the coin popping.
            particle.velocity = sf::Vector2f(rng::Float(-0.16f, 0.16f), rng::Float(-0.26f, -0.08f));
            particle.maxLife = rng::Float(20.0f, 34.0f);
            particle.radius = rng::Float(2.0f, 4.2f);
            particle.colour = sf::Color(255, rng::Int(225, 255), rng::Int(120, 200));
            break;
        }

        particle.life = particle.maxLife;
        _particles.push_back(particle);
    }
}

void ParticleField::Update(sf::Time frameRate)
{
    const float dt = frameRate.asMilliseconds();

    for (size_t i = 0; i < _particles.size();)
    {
        Particle& particle = _particles[i];

        particle.life -= 1.0f;

        if (particle.life <= 0.0f)
        {
            // Swap-and-pop: order is irrelevant for decoration, and this keeps removal O(1)
            // instead of shifting the tail on every expiry. Self-assignment when this is
            // already the last element is harmless.
            particle = _particles.back();
            _particles.pop_back();
            continue;
        }

        particle.velocity.y += particle.gravity * dt;
        particle.position += sf::Vector2f(particle.velocity.x * dt, particle.velocity.y * dt);

        i++;
    }
}

void ParticleField::Draw(sf::RenderWindow* window)
{
    sf::CircleShape disc;
    sf::RectangleShape chunk;

    for (const Particle& particle : _particles)
    {
        const float fade = particle.life / particle.maxLife;
        sf::Color colour = particle.colour;
        colour.a = static_cast<sf::Uint8>(235 * fade);

        // Shrinks as it dies, so nothing pops out of existence at full size.
        const float radius = particle.radius * (0.35f + 0.65f * fade);

        if (particle.square)
        {
            chunk.setSize(sf::Vector2f(radius * 2.0f, radius * 2.0f));
            chunk.setOrigin(radius, radius);
            chunk.setPosition(particle.position);
            chunk.setRotation(particle.life * 7.0f);
            chunk.setFillColor(colour);
            window->draw(chunk);
        }
        else
        {
            disc.setRadius(radius);
            disc.setOrigin(radius, radius);
            disc.setPosition(particle.position);
            disc.setFillColor(colour);
            window->draw(disc);
        }
    }
}

void ParticleField::Clear(void)
{
    _particles.clear();
}
