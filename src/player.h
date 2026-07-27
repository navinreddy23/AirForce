#ifndef PLAYER_H
#define PLAYER_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

#include "controller.h"

// Rebased for the single-update main loop. The old loop called Player::Update() twice per
// frame, so movement was applied twice and the effective speed was 2 x 0.065. Fixing the
// double update without touching this value would have silently halved how fast the
// aircraft flies, so the default is set to about the old effective speed.
#define DEFAULT_PLAYER_SPEED 0.15f

// Silver coins used to add speed with no ceiling, which eventually made the aircraft
// impossible to place precisely.
#define MAX_PLAYER_SPEED     0.30f
#define SPEED_INCREMENT      0.03f

class Player
{
public:
    Player(sf::Vector2f viewSize);
    ~Player();

    void Draw(sf::RenderWindow* window);
    void Update(const input_t& input, sf::Time dt);

    // Cannon. IsTriggerPressed() goes true at most once per cooldown period while the fire
    // key is held, so the trigger can be held down rather than tapped.
    bool IsTriggerPressed(void) const;
    void BulletFired(void);

    // Missiles. Limited ammo, replenished by collecting coins.
    bool IsMissileRequested(void) const;
    void MissileFired(void);
    int GetMissileAmmo(void) const;
    void AddMissiles(int count);

    sf::Vector2f GetPosition(void) const;
    sf::Sprite& GetSprite(void);
    void PlayCoinSound(void);
    void PlayGameOverSound(void);

    void ResetLives(void);
    void ResetState(void);
    void ReduceLife(void);
    void IncreaseLife(void);
    void IncreaseSpeed(void);
    int GetLivesCount(void) const;

    // True during the brief grace period after taking a hit. Stops two simultaneous
    // collisions costing two lives, and stops an enemy that is overlapping the aircraft
    // from draining every life in a handful of frames.
    bool IsInvulnerable(void) const;

    // Replaces DisplayDead(), which blocked in a spin loop for two seconds -- pinning a
    // CPU core with the window frozen and unresponsive. The main loop keeps drawing while
    // this runs instead.
    void StartDeathSequence(void);
    bool IsDeathSequenceComplete(void) const;

private:
    void LoadSprites(void);
    void LoadSounds(void);
    void Animate(void);
    void CheckAndSetBounds(sf::Vector2f& moveDistance);
    void UpdateMovement(const input_t& input, sf::Time frameRate);

    float _moveDistance = DEFAULT_PLAYER_SPEED;

    // Frames borrowed from the shared texture cache. One sprite carries the position and
    // swaps texture, instead of eight separately positioned sprites that all had to be
    // moved in lockstep and were each clamped against slightly different bounds.
    std::vector<const sf::Texture*> _flyFrames;
    std::vector<const sf::Texture*> _shootFrames;
    const sf::Texture* _deadFrame = nullptr;
    sf::Sprite _sprite;

    sf::Sound _soundFire;
    sf::Sound _soundClink;
    sf::Sound _soundGameOver;

    sf::Vector2f _viewSize;

    int _lives = 3;
    int _missileAmmo = 0;

    // Per instance rather than function-level statics.
    int _flyFrameIndex = 0;
    int _shootFrameIndex = 0;
    int _animateTick = 0;
    int _shootAnimationTicks = 0;

    int _fireCooldown = 0;
    int _invulnerableTicks = 0;

    bool _shootingAnimation = false;
    bool _spawnBullet = false;
    bool _spawnMissile = false;

    bool _dying = false;
    sf::Clock _deathClock;
};

#endif // PLAYER_H
