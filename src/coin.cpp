#include "coin.h"

#include <random>

#include "assets.h"

#define COIN_SIZE           0.5
#define COIN_SPRITE_COUNT   30

#define ANIMATE_SPEED       5

Coin::Coin(sf::Vector2f viewSize) : _viewSize(viewSize)
{
    LoadSprites();
}

Coin::~Coin()
{

}

void Coin::LoadSprites(void)
{
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> horizontal(_viewSize.x * 0.2, _viewSize.x * 0.6);
    std::uniform_int_distribution<> vertical(_viewSize.y * 0.1, _viewSize.y * 0.9);
    std::uniform_int_distribution<> kind(SILVER_COIN, GOLD_COIN);

    _coinType = (kind(gen) == GOLD_COIN) ? GOLD_COIN : SILVER_COIN;

    const std::string prefix = (_coinType == GOLD_COIN) ? "Gold" : "Silver";
    assets::LoadFrames(_frames, "Graphics/Coins", prefix, COIN_SPRITE_COUNT);

    _sprite.setTexture(*_frames[0]);
    _sprite.scale(COIN_SIZE, COIN_SIZE);
    _sprite.setPosition(sf::Vector2f(horizontal(gen), vertical(gen)));

    // Start each coin on a random frame so a cluster of them does not spin in lockstep.
    std::uniform_int_distribution<> phase(0, COIN_SPRITE_COUNT - 1);
    _frameIndex = phase(gen);
    _sprite.setTexture(*_frames[_frameIndex]);
}

void Coin::Draw(sf::RenderWindow* window)
{
    Animate();
    window->draw(_sprite);
}

void Coin::Animate(void)
{
    if (++_animateTick > ANIMATE_SPEED)
    {
        _animateTick = 0;

        if (++_frameIndex > (COIN_SPRITE_COUNT - 1))
            _frameIndex = 0;

        _sprite.setTexture(*_frames[_frameIndex]);
    }
}

sf::Sprite& Coin::GetSprite(void)
{
    return _sprite;
}

coin_type_t Coin::GetCoinType(void) const
{
    return _coinType;
}

void Coin::Invalidate(void)
{
    _dead = true;
}

bool Coin::IsDead(void) const
{
    return _dead;
}
