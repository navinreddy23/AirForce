#ifndef ENEMY_H
#define ENEMY_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include "level_manager.h"

class Enemy : LevelManager
{
public:
    // The level is needed at construction to set starting health.
    Enemy(sf::Vector2f viewSize, levels_t level);
    ~Enemy(void);

    void Draw(sf::RenderWindow* window);
    void Update(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level);
    sf::Sprite& GetSprite(void);

    // True on the frame this enemy wants to shoot. WantsMissile() says whether the shot
    // should be a homing missile rather than a bullet.
    bool Fire(void) const;
    bool WantsMissile(void) const;
    void HasFired(void);

    sf::Vector2f GetPosition(void) const;
    void ReduceLife(int amount = 1);
    int GetLivesCount(void) const;

    void Invalidate(void);
    bool IsDead(void) const;

private:
    void LoadSprites(void);
    void LoadSounds(void);
    void ClockTrigger(levels_t level);
    void UpdateMovement(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level);

    int _lives = 3;

    sf::Sprite _sprite;
    sf::Sound _soundFire;
    sf::Vector2f _viewSize;

    bool _fire = false;
    bool _fireMissile = false;
    bool _dead = false;

    // Per instance. This was a function-level static shared by every enemy, so they all
    // read back the same interval and fired in lockstep instead of independently.
    size_t _fireIntervalMs = 0;

    bool _clockStarted = false;
    sf::Clock _fireClock;
};

#endif // ENEMY_H
