#ifndef BOSS_H
#define BOSS_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include "level_manager.h"

/*
 * A heavy enemy that guards the levels whose BOSS_HP entry is non-zero (4, 7 and 10).
 *
 * Deliberately a sibling of Enemy rather than a subclass: Enemy inherits LevelManager
 * privately and exposes a narrow, non-virtual interface, so reshaping it for polymorphism
 * would cost more than the small amount of duplication here. Game owns at most one Boss.
 *
 * It flies in from the right, holds station, and weaves vertically while firing. Regular
 * enemy spawning is suspended while it is alive, so the fight reads as a set piece.
 */
class Boss : LevelManager
{
public:
    Boss(sf::Vector2f viewSize, levels_t level);
    ~Boss();

    void Update(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level);
    void Draw(sf::RenderWindow* window);

    sf::Sprite& GetSprite(void);

    // Muzzle position, at the front (left) of the hull.
    sf::Vector2f GetPosition(void) const;

    bool Fire(void) const;
    bool WantsMissile(void) const;
    void HasFired(void);

    void ReduceLife(int amount = 1);
    int GetLivesCount(void) const;
    bool IsDefeated(void) const;

    // Score awarded for the kill, scaled by how much health it had.
    int GetScoreBonus(void) const;

private:
    void DrawHealthBar(sf::RenderWindow* window);
    void UpdateMovement(sf::Time frameRate);
    void UpdateWeapons(levels_t level);

    sf::Sprite _sprite;
    sf::Sound _soundFire;
    sf::Vector2f _viewSize;

    int _lives = 1;
    int _maxLives = 1;

    // Where it stops advancing and starts weaving.
    float _holdX = 0;
    bool _hasArrived = false;

    // Accumulated phase for the vertical weave, in radians.
    float _wavePhase = 0;
    float _waveCentreY = 0;

    bool _fire = false;
    bool _fireMissile = false;

    // Briefly tinted red when hit, so damage is visible.
    int _hitFlashTicks = 0;

    bool _missilesUnlocked = false;

    sf::Clock _bulletClock;
    sf::Clock _missileClock;
    sf::Int32 _bulletIntervalMs = 0;
    sf::Int32 _missileIntervalMs = 0;
};

#endif // BOSS_H
