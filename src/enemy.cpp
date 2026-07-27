#include "enemy.h"

#include <cmath>

#include "assets.h"
#include "rng.h"

#define SCALE_ENEMY     0.18f
#define ENEMY_VARIANTS  4

#define VERT_MOV_START  0.65f

// Vertical dead zone, so an enemy level with the player stops twitching up and down.
#define VERT_DEAD_ZONE  10.0f

// Weaver sweep.
#define WEAVE_SPEED     0.0022f
#define WEAVE_AMPLITUDE 120.0f

// Rushers trade tracking for speed.
#define RUSHER_BOOST    1.7f

#define HIT_FLASH_TICKS 5

Enemy::Enemy(sf::Vector2f viewSize, levels_t level) : _viewSize(viewSize)
{
    _lives = static_cast<int>(GetValue(ENEMY_HP, level));

    if (_lives < 1)
        _lives = 1;

    // Weavers and rushers only start appearing once the player has the basics down, and the
    // mix tilts towards them as the levels climb.
    if (level <= LEVEL_2)
    {
        _approach = APPROACH_HUNTER;
    }
    else
    {
        const int roll = rng::Int(0, 99);
        const int weaverChance = (level >= LEVEL_6) ? 38 : 28;
        const int rusherChance = (level >= LEVEL_7) ? 26 : 14;

        if (roll < weaverChance)
            _approach = APPROACH_WEAVER;
        else if (roll < weaverChance + rusherChance)
            _approach = APPROACH_RUSHER;
        else
            _approach = APPROACH_HUNTER;
    }

    LoadSprites();
    LoadSounds();

    _waveCentreY = _sprite.getPosition().y;
    _wavePhase = rng::Float(0.0f, 6.28f);
}

Enemy::~Enemy()
{

}

void Enemy::LoadSprites(void)
{
    const int variant = rng::Int(1, ENEMY_VARIANTS);
    const float startY = rng::Float(100.0f, _viewSize.y - 100.0f);

    const sf::Texture* texture =
        assets::Texture("Graphics/Enemy/plane_" + std::to_string(variant) + ".png");

    _sprite.setTexture(*texture);

    // Negative x scale mirrors the artwork to face left.
    _sprite.scale(-SCALE_ENEMY, SCALE_ENEMY);
    _sprite.setOrigin(0, texture->getSize().y / 2.0f);
    _sprite.setPosition(sf::Vector2f(_viewSize.x, startY));
}

void Enemy::LoadSounds(void)
{
    _soundFire.setBuffer(*assets::SoundBuffer("Sounds/Cannon.wav"));
}

void Enemy::Draw(sf::RenderWindow* window)
{
    window->draw(_sprite);
}

void Enemy::Update(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level)
{
    if (_hitFlashTicks > 0 && --_hitFlashTicks == 0)
        _sprite.setColor(sf::Color::White);

    ClockTrigger(level);
    UpdateMovement(frameRate, playerPosition, level);
}

void Enemy::UpdateMovement(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level)
{
    const float dt = frameRate.asMilliseconds();
    sf::Vector2f moveDistance(0, 0);

    moveDistance.x = -GetValue(ENEMY_SPEED_X, level) * dt;

    switch (_approach)
    {
    case APPROACH_HUNTER:
    {
        const float diffY = _sprite.getPosition().y - playerPosition.y;
        const float diffX = _sprite.getPosition().x - playerPosition.x;

        // Only start tracking the player vertically once reasonably close in.
        if (diffX < _viewSize.x * VERT_MOV_START)
        {
            if (diffY > VERT_DEAD_ZONE)
                moveDistance.y = -GetValue(ENEMY_SPEED_Y, level) * dt;
            else if (diffY < -VERT_DEAD_ZONE)
                moveDistance.y = GetValue(ENEMY_SPEED_Y, level) * dt;
        }
        break;
    }

    case APPROACH_WEAVER:
    {
        // Sweeps to its own rhythm. Absolute position rather than a velocity, so the sweep
        // cannot drift off the top or bottom of the screen.
        _wavePhase += WEAVE_SPEED * dt;

        const float margin = _sprite.getGlobalBounds().height;
        float centre = _waveCentreY;

        if (centre < margin)
            centre = margin;
        else if (centre > _viewSize.y - margin)
            centre = _viewSize.y - margin;

        const float targetY = centre + std::sin(_wavePhase) * WEAVE_AMPLITUDE;
        _sprite.setPosition(_sprite.getPosition().x, targetY);
        break;
    }

    case APPROACH_RUSHER:
        moveDistance.x *= RUSHER_BOOST;
        break;
    }

    _sprite.move(moveDistance.x, moveDistance.y);
}

void Enemy::ClockTrigger(levels_t level)
{
    if (!_clockStarted)
    {
        _fireClock.restart();
        _clockStarted = true;

        const int min = static_cast<int>(GetValue(BULLET_SPAWN_MIN, level));
        const int max = static_cast<int>(GetValue(BULLET_SPAWN_MAX, level));

        _fireIntervalMs = static_cast<size_t>(rng::Int(min, max));
    }

    if (_fireClock.getElapsedTime().asMilliseconds() < static_cast<sf::Int32>(_fireIntervalMs))
        return;

    _clockStarted = false;
    _fire = true;

    // From the later levels some shots are homing missiles instead of bullets.
    _fireMissile = rng::Chance(GetValue(ENEMY_MISSILE_CHANCE, level));

    // The missile plays its own, lower-pitched launch sound, so only the cannon is voiced
    // here -- otherwise a missile launch triggered two overlapping sounds.
    if (!_fireMissile)
        _soundFire.play();
}

bool Enemy::Fire(void) const
{
    return _fire;
}

bool Enemy::WantsMissile(void) const
{
    return _fireMissile;
}

void Enemy::HasFired(void)
{
    _fire = false;
    _fireMissile = false;
}

sf::Sprite& Enemy::GetSprite(void)
{
    return _sprite;
}

sf::Vector2f Enemy::GetPosition(void) const
{
    sf::Vector2f position = _sprite.getPosition();

    position.x -= 100;
    position.y += 10;

    return position;
}

void Enemy::ReduceLife(int amount)
{
    _lives -= amount;

    // Only worth flashing if it survived to show it.
    if (_lives > 0)
    {
        _hitFlashTicks = HIT_FLASH_TICKS;
        _sprite.setColor(sf::Color(255, 170, 170));
    }
}

approach_t Enemy::GetApproach(void) const
{
    return _approach;
}

int Enemy::GetLivesCount(void) const
{
    return _lives;
}

void Enemy::Invalidate(void)
{
    _dead = true;
}

bool Enemy::IsDead(void) const
{
    return _dead;
}
