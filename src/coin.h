#ifndef COIN_H
#define COIN_H

#include <SFML/Graphics.hpp>
#include <vector>

typedef enum
{
    SILVER_COIN,
    GOLD_COIN
}coin_type_t;

class Coin
{
public:
    Coin(sf::Vector2f viewSize);
    ~Coin();
    void Draw(sf::RenderWindow* window);
    sf::Sprite& GetSprite(void);
    coin_type_t GetCoinType(void) const;

    // Collected coins are marked and swept by Game once per frame.
    void Invalidate(void);
    bool IsDead(void) const;

private:
    void LoadSprites(void);
    void Animate(void);

    // Borrowed from the shared texture cache. Each coin used to load all 30 animation
    // frames from disk in its constructor -- roughly 8 MB of texture memory per coin,
    // allocated during gameplay. Now the 30 frames exist once for the whole process.
    std::vector<const sf::Texture*> _frames;
    sf::Sprite _sprite;

    // Per instance, so each coin spins on its own phase.
    int _frameIndex = 0;
    int _animateTick = 0;

    sf::Vector2f _viewSize;
    coin_type_t _coinType = SILVER_COIN;
    bool _dead = false;
};

#endif // COIN_H
