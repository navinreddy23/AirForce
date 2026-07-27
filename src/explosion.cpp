#include "explosion.h"

#include "assets.h"

#define SPRITE_COUNT 9
#define SPRITE_SIZE  0.4

#define ANIMATE_SPEED 5

Explosion::Explosion(sf::Vector2f position, float scale)
{
    assets::LoadFrames(_frames, "Graphics/Explosion", "Explosion", SPRITE_COUNT);

    _sprite.setTexture(*_frames[0]);
    _sprite.scale(SPRITE_SIZE * scale, SPRITE_SIZE * scale);

    // Centre the blast on the point it was requested at. Bigger explosions used to hang
    // down and to the right of whatever died, because the sprite origin stayed top-left.
    sf::Vector2u frameSize = _frames[0]->getSize();
    _sprite.setOrigin(frameSize.x / 2.0f, frameSize.y / 2.0f);
    _sprite.setPosition(position);

    _soundFire.setBuffer(*assets::SoundBuffer("Sounds/Explosion.wav"));

    // Played here rather than from the first Animate() call, so the blast is still audible
    // if the explosion is created on a frame that does not get drawn.
    _soundFire.play();
}

Explosion::~Explosion()
{

}

void Explosion::Draw(sf::RenderWindow* window)
{
    if (!_explode)
        return;

    Animate();
    window->draw(_sprite);
}

void Explosion::Animate(void)
{
    if (++_animateTick > ANIMATE_SPEED)
    {
        _animateTick = 0;

        if (++_frameIndex > (SPRITE_COUNT - 1))
        {
            _frameIndex = 0;
            _explode = false;
            return;
        }

        _sprite.setTexture(*_frames[_frameIndex]);
    }
}

bool Explosion::IsExplodeComplete(void) const
{
    return !_explode;
}
