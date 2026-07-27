#ifndef ENEMY_H
#define ENEMY_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include "level_manager.h"

/*
 * How an enemy flies in. Every enemy used to home in on the player's altitude in exactly the
 * same way, so a screen full of them moved as one shape and there was nothing to read.
 */
typedef enum
{
    APPROACH_HUNTER,    // tracks the player's altitude, as all enemies once did
    APPROACH_WEAVER,    // sweeps up and down on its own rhythm, ignoring the player
    APPROACH_RUSHER     // straight and noticeably faster, no tracking
} approach_t;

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

    approach_t GetApproach(void) const;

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

    approach_t _approach = APPROACH_HUNTER;

    // Weaver phase, in radians, advanced per tick.
    float _wavePhase = 0;
    float _waveCentreY = 0;

    // Briefly tinted white when hit, so damage on a multi-health enemy is visible. The boss
    // already did this; regular enemies gave no feedback at all until they died.
    int _hitFlashTicks = 0;
};

#endif // ENEMY_H
