#include "missile.h"

#include <cmath>

#include "assets.h"

#define MISSILE_SCALE           0.28f

// Speeds and turn rates are per millisecond, matching the dt convention used by the rest
// of the game (frameRate.asMilliseconds(), so 16 at 60 fps).
#define SPEED_PLAYER            0.55f   // ~8.8 px per frame
#define SPEED_ENEMY             0.36f   // ~5.8 px per frame, clearly dodgeable
#define TURN_RATE_PLAYER        0.30f   // ~4.8 degrees per frame
#define TURN_RATE_ENEMY         0.13f   // ~2.1 degrees per frame

// Sized against the artwork: an enemy is ~182px wide, so a 90px radius measured from the
// missile's nose could not even reach the centre of the aircraft it had just struck.
#define SPLASH_RADIUS_PLAYER    170.0f
#define SPLASH_RADIUS_ENEMY     0.0f

#define TRAIL_LENGTH            14
#define TRAIL_MAX_RADIUS        7.0f

// 6 seconds at 60 fps.
#define MAX_LIFE_TICKS          360

// Lowered so the launch reads as a heavier weapon than the cannon, without needing a
// second sound file.
#define LAUNCH_PITCH            0.55f

namespace
{
    const float PI = 3.14159265358979323846f;

    float ToDegrees(float radians)
    {
        return radians * 180.0f / PI;
    }
}

Missile::Missile(sf::Vector2f start, missileOwner_t owner, sf::Vector2f viewSize)
    : _viewSize(viewSize), _owner(owner)
{
    const bool players = (owner == PLAYERS_MISSILE);

    _speed    = players ? SPEED_PLAYER : SPEED_ENEMY;
    _turnRate = players ? TURN_RATE_PLAYER : TURN_RATE_ENEMY;

    // Distinct silhouettes: the player fires a pointed missile, enemies drop a blunt bomb.
    const sf::Texture* texture =
        assets::Texture(players ? "Graphics/Missile/Missile.png"
                                : "Graphics/Missile/Missile_Enemy.png");

    _sprite.setTexture(*texture);
    _sprite.scale(MISSILE_SCALE, MISSILE_SCALE);

    // Rotate about the middle of the body, not the corner.
    sf::Vector2u size = texture->getSize();
    _sprite.setOrigin(size.x / 2.0f, size.y / 2.0f);
    _sprite.setPosition(start);

    // Launched along the owner's facing; steering takes over from there.
    _velocity = sf::Vector2f(players ? _speed : -_speed, 0.0f);
    _sprite.setRotation(players ? 0.0f : 180.0f);

    _soundLaunch.setBuffer(*assets::SoundBuffer("Sounds/Cannon.wav"));
    _soundLaunch.setPitch(LAUNCH_PITCH);
    _soundLaunch.play();
}

Missile::~Missile()
{

}

void Missile::Update(sf::Time frameRate, sf::Vector2f target, bool hasTarget)
{
    if (_dead)
        return;

    const float dt = frameRate.asMilliseconds();

    if (++_lifeTicks > MAX_LIFE_TICKS)
    {
        _dead = true;
        return;
    }

    if (hasTarget)
        Steer(target, dt);

    _sprite.move(_velocity.x * dt, _velocity.y * dt);

    _trail.push_front(_sprite.getPosition());
    if (_trail.size() > TRAIL_LENGTH)
        _trail.pop_back();

    // Off-screen missiles are spent. Generous margin so one that curves out and back is
    // not cut off prematurely.
    sf::Vector2f position = _sprite.getPosition();
    if (position.x < -120 || position.x > _viewSize.x + 120 ||
        position.y < -120 || position.y > _viewSize.y + 120)
    {
        _dead = true;
    }
}

void Missile::Steer(sf::Vector2f target, float dt)
{
    sf::Vector2f toTarget = target - _sprite.getPosition();

    if (toTarget.x == 0.0f && toTarget.y == 0.0f)
        return;

    const float desired = std::atan2(toTarget.y, toTarget.x);
    const float current = std::atan2(_velocity.y, _velocity.x);

    // Shortest way round, so a missile behind its target turns the near way.
    float delta = desired - current;
    while (delta > PI)  delta -= 2.0f * PI;
    while (delta < -PI) delta += 2.0f * PI;

    // This cap is what makes the missile dodgeable.
    const float maxTurn = _turnRate * dt * PI / 180.0f;
    if (delta >  maxTurn) delta =  maxTurn;
    if (delta < -maxTurn) delta = -maxTurn;

    const float heading = current + delta;
    _velocity = sf::Vector2f(std::cos(heading) * _speed, std::sin(heading) * _speed);
    _sprite.setRotation(ToDegrees(heading));
}

void Missile::Draw(sf::RenderWindow* window)
{
    if (_dead)
        return;

    DrawTrail(window);
    window->draw(_sprite);
}

void Missile::DrawTrail(sf::RenderWindow* window)
{
    // Procedural exhaust: older samples get smaller and more transparent, and fade from
    // hot yellow through orange to smoke grey. Cheaper and more flexible than art.
    const size_t count = _trail.size();

    for (size_t i = 0; i < count; i++)
    {
        const float age = static_cast<float>(i) / static_cast<float>(TRAIL_LENGTH);
        const float radius = TRAIL_MAX_RADIUS * (1.0f - age);

        if (radius <= 0.3f)
            continue;

        sf::CircleShape puff(radius);
        puff.setOrigin(radius, radius);
        puff.setPosition(_trail[i]);
        puff.setFillColor(sf::Color(
            static_cast<sf::Uint8>(255 - 120 * age),
            static_cast<sf::Uint8>(210 - 150 * age),
            static_cast<sf::Uint8>(80  + 40  * age),
            static_cast<sf::Uint8>(200 * (1.0f - age))));

        window->draw(puff);
    }
}

sf::Sprite& Missile::GetSprite(void)
{
    return _sprite;
}

sf::Vector2f Missile::GetPosition(void) const
{
    return _sprite.getPosition();
}

missileOwner_t Missile::GetOwner(void) const
{
    return _owner;
}

float Missile::GetSplashRadius(void) const
{
    return (_owner == PLAYERS_MISSILE) ? SPLASH_RADIUS_PLAYER : SPLASH_RADIUS_ENEMY;
}

void Missile::Detonate(void)
{
    _dead = true;
}

bool Missile::IsDead(void) const
{
    return _dead;
}
