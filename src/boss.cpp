#include "boss.h"

#include <algorithm>
#include <cmath>

#include "assets.h"
#include "rng.h"

#define SCALE_BOSS          0.42f

// Fraction of the screen width where the boss stops advancing.
#define HOLD_X_FRACTION     0.72f

// Approach and weave speeds, per millisecond, matching the game's dt convention.
// The approach is brisk on purpose: at 0.14 it took over four seconds just to reach
// station, which is dead time in the middle of a fight.
#define APPROACH_SPEED      0.26f
#define WAVE_SPEED          0.0016f
#define WAVE_AMPLITUDE      170.0f

#define HIT_FLASH_TICKS     6

// Health bar geometry.
#define BAR_WIDTH           260.0f
#define BAR_HEIGHT          14.0f
#define BAR_GAP             22.0f

// Keeps the bar clear of the HUD readout along the top edge.
#define BAR_MIN_TOP         64.0f

Boss::Boss(sf::Vector2f viewSize, levels_t level) : _viewSize(viewSize)
{
    _maxLives = static_cast<int>(GetValue(BOSS_HP, level));

    if (_maxLives < 1)
        _maxLives = 1;

    _lives = _maxLives;

    // Missiles only once the level table has introduced them, so the level 4 boss is a
    // pure gun fight and the later ones escalate.
    _missilesUnlocked = GetValue(ENEMY_MISSILE_CHANCE, level) > 0.0f;

    // A distinct airframe per boss level.
    int variant = 2;
    if (level >= LEVEL_10)     variant = 4;
    else if (level >= LEVEL_7) variant = 3;

    const sf::Texture* texture =
        assets::Texture("Graphics/Enemy/plane_" + std::to_string(variant) + ".png");

    _sprite.setTexture(*texture);

    // Mirrored to face left, same convention as Enemy.
    _sprite.scale(-SCALE_BOSS, SCALE_BOSS);
    _sprite.setOrigin(0, texture->getSize().y / 2.0f);

    _waveCentreY = _viewSize.y / 2.0f;
    _sprite.setPosition(sf::Vector2f(_viewSize.x + 200.0f, _waveCentreY));

    _holdX = _viewSize.x * HOLD_X_FRACTION;

    _soundFire.setBuffer(*assets::SoundBuffer("Sounds/Cannon.wav"));

    // Tougher bosses shoot faster.
    _bulletIntervalMs = static_cast<sf::Int32>(1100 - (_maxLives * 4));
    if (_bulletIntervalMs < 380)
        _bulletIntervalMs = 380;

    _missileIntervalMs = 3600;
}

Boss::~Boss()
{

}

void Boss::Update(sf::Time frameRate, sf::Vector2f playerPosition, levels_t level)
{
    (void)playerPosition;   // the boss holds station rather than chasing

    if (_hitFlashTicks > 0 && --_hitFlashTicks == 0)
        _sprite.setColor(sf::Color::White);

    UpdateMovement(frameRate);
    UpdateWeapons(level);
}

void Boss::UpdateMovement(sf::Time frameRate)
{
    const float dt = frameRate.asMilliseconds();

    if (!_hasArrived)
    {
        _sprite.move(-APPROACH_SPEED * dt, 0);

        if (_sprite.getPosition().x <= _holdX)
        {
            _hasArrived = true;

            // Weapons only come online once it is in position, so the player is not shot at
            // by something still off screen.
            _bulletClock.restart();
            _missileClock.restart();
        }

        return;
    }

    // Weave vertically about the centre line.
    _wavePhase += WAVE_SPEED * dt;

    const float targetY = _waveCentreY + std::sin(_wavePhase) * WAVE_AMPLITUDE;
    _sprite.setPosition(_holdX, targetY);
}

void Boss::UpdateWeapons(levels_t level)
{
    (void)level;

    if (!_hasArrived)
        return;

    if (!_fire && _bulletClock.getElapsedTime().asMilliseconds() >= _bulletIntervalMs)
    {
        _bulletClock.restart();
        _fire = true;
        _soundFire.play();
    }

    if (_missilesUnlocked && !_fireMissile &&
        _missileClock.getElapsedTime().asMilliseconds() >= _missileIntervalMs)
    {
        _missileClock.restart();
        _fireMissile = true;
    }
}

void Boss::Draw(sf::RenderWindow* window)
{
    window->draw(_sprite);
    DrawHealthBar(window);
}

void Boss::DrawHealthBar(sf::RenderWindow* window)
{
    const sf::FloatRect bounds = _sprite.getGlobalBounds();

    // Shown from the moment any part of the hull is visible. Gating this on _hasArrived
    // meant the boss spent its whole approach on screen, already taking damage, with no
    // health readout at all.
    if (bounds.left > _viewSize.x || bounds.left + bounds.width < 0)
        return;

    // Centred over the hull, then clamped into view so it stays fully readable while the
    // boss is still partly off the right-hand edge.
    float left = bounds.left + (bounds.width - BAR_WIDTH) / 2.0f;
    left = std::max(0.0f, std::min(left, _viewSize.x - BAR_WIDTH));

    const float top = std::max(BAR_MIN_TOP, bounds.top - BAR_GAP);

    sf::RectangleShape backing(sf::Vector2f(BAR_WIDTH, BAR_HEIGHT));
    backing.setPosition(left, top);
    backing.setFillColor(sf::Color(0, 0, 0, 160));
    backing.setOutlineThickness(2.0f);
    backing.setOutlineColor(sf::Color(255, 255, 255, 200));
    window->draw(backing);

    float fraction = static_cast<float>(_lives) / static_cast<float>(_maxLives);
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;

    // Green through amber to red as the fight goes on.
    sf::Color fill(80, 200, 90);
    if (fraction < 0.25f)     fill = sf::Color(215, 60, 50);
    else if (fraction < 0.6f) fill = sf::Color(230, 170, 45);

    sf::RectangleShape health(sf::Vector2f(BAR_WIDTH * fraction, BAR_HEIGHT));
    health.setPosition(left, top);
    health.setFillColor(fill);
    window->draw(health);
}

sf::Sprite& Boss::GetSprite(void)
{
    return _sprite;
}

sf::Vector2f Boss::GetPosition(void) const
{
    const sf::FloatRect bounds = _sprite.getGlobalBounds();

    // Front of the hull, vertically centred.
    return sf::Vector2f(bounds.left - 10.0f, bounds.top + bounds.height / 2.0f);
}

bool Boss::Fire(void) const
{
    return _fire;
}

bool Boss::WantsMissile(void) const
{
    return _fireMissile;
}

void Boss::HasFired(void)
{
    _fire = false;
    _fireMissile = false;
}

void Boss::ReduceLife(int amount)
{
    _lives -= amount;

    _hitFlashTicks = HIT_FLASH_TICKS;
    _sprite.setColor(sf::Color(255, 130, 130));
}

int Boss::GetLivesCount(void) const
{
    return _lives;
}

bool Boss::IsDefeated(void) const
{
    return _lives <= 0;
}

int Boss::GetScoreBonus(void) const
{
    return _maxLives / 2;
}
