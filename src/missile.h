#ifndef MISSILE_H
#define MISSILE_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <deque>

#include "level_manager.h"

typedef enum
{
    PLAYERS_MISSILE,
    ENEMYS_MISSILE
} missileOwner_t;

/*
 * A homing missile.
 *
 * Steering is deliberately rate-limited: the missile turns at most a few degrees per
 * frame, so it tracks a target convincingly but can still be out-manoeuvred. An
 * instantly-turning missile is unavoidable and stops being interesting.
 *
 * The sprite art points along +X, and the sprite is rotated to the current heading, so
 * no mirroring is needed for missiles travelling left.
 */
class Missile : LevelManager
{
public:
    Missile(sf::Vector2f start, missileOwner_t owner, sf::Vector2f viewSize);
    ~Missile();

    // target is only read when hasTarget is true; otherwise the missile flies straight on.
    void Update(sf::Time frameRate, sf::Vector2f target, bool hasTarget);
    void Draw(sf::RenderWindow* window);

    sf::Sprite& GetSprite(void);
    sf::Vector2f GetPosition(void) const;
    missileOwner_t GetOwner(void) const;

    // Radius within which a detonation also damages other enemies. Zero for enemy
    // missiles, which only hurt the player they hit.
    float GetSplashRadius(void) const;

    void Detonate(void);
    bool IsDead(void) const;

private:
    void Steer(sf::Vector2f target, float dt);
    void DrawTrail(sf::RenderWindow* window);

    sf::Sprite _sprite;
    sf::Sound _soundLaunch;

    sf::Vector2f _velocity;
    sf::Vector2f _viewSize;
    std::deque<sf::Vector2f> _trail;

    missileOwner_t _owner;
    float _speed = 0;
    float _turnRate = 0;

    // Missiles that never connect burn out rather than circling forever.
    int _lifeTicks = 0;
    bool _dead = false;
};

#endif // MISSILE_H
