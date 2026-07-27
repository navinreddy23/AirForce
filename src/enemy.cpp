#include "enemy.h"

#include "assets.h"
#include "rng.h"

#define SCALE_ENEMY     0.18f
#define ENEMY_VARIANTS  4

#define VERT_MOV_START  0.65f

// Vertical dead zone, so an enemy level with the player stops twitching up and down.
#define VERT_DEAD_ZONE  10.0f

Enemy::Enemy(sf::Vector2f viewSize, levels_t level) : _viewSize(viewSize)
{
    _lives = static_cast<int>(GetValue(ENEMY_HP, level));

    if (_lives < 1)
        _lives = 1;

    LoadSprites();
    LoadSounds();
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
    ClockTrigger(level);
    UpdateMovement(frameRate, playerPosition, level);
}

void Enemy::UpdateMovement(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level)
{
    const float dt = frameRate.asMilliseconds();
    sf::Vector2f moveDistance(0, 0);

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

    moveDistance.x = -GetValue(ENEMY_SPEED_X, level) * dt;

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
