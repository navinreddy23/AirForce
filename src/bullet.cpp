#include "bullet.h"

#include "assets.h"

#define BULLET_SPRITE_COUNT 5
#define BULLET_SIZE         0.25
#define ANIMATE_SPEED       3
#define MOVE_DISTANCE       1

Bullet::Bullet()
{
    assets::LoadFrames(_frames, "Graphics/Bullet", "Bullet", BULLET_SPRITE_COUNT);

    _sprite.setTexture(*_frames[0]);
    _sprite.scale(BULLET_SIZE, BULLET_SIZE);
}

Bullet::~Bullet()
{

}

void Bullet::Draw(sf::RenderWindow* window)
{
    if (_dead)
        return;

    Animate();
    window->draw(_sprite);
}

void Bullet::Animate(void)
{
    if (++_animateTick > ANIMATE_SPEED)
    {
        _animateTick = 0;

        if (++_frameIndex > (BULLET_SPRITE_COUNT - 1))
            _frameIndex = 0;

        _sprite.setTexture(*_frames[_frameIndex]);
    }
}

void Bullet::Update(sf::Time frameRate, levels_t level)
{
    float dt = frameRate.asMilliseconds();
    float moveDistance = 0;

    if (_owner == PLAYERS_BULLET)
    {
        moveDistance = MOVE_DISTANCE * dt;
    }
    else if (_owner == ENEMYS_BULLET)
    {
        moveDistance = -GetValue(BULLET_SPEED, level) * dt;
    }

    _sprite.move(moveDistance, 0);
}

void Bullet::SetPosition(sf::Vector2f position)
{
    _sprite.setPosition(position);
}

sf::Vector2f Bullet::GetPosition(void) const
{
    return _sprite.getPosition();
}

void Bullet::SetOwner(bulletOwner_t owner)
{
    _owner = owner;
}

bulletOwner_t Bullet::GetOwner(void) const
{
    return _owner;
}

sf::Sprite& Bullet::GetSprite(void)
{
    return _sprite;
}

void Bullet::Invalidate(void)
{
    _dead = true;
    _owner = UNASSIGNED;
}

bool Bullet::IsDead(void) const
{
    return _dead;
}
