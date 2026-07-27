#ifndef EXPLOSION_H
#define EXPLOSION_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

class Explosion
{
public:
    // scale multiplies the base sprite size, so missile splash hits and boss deaths can
    // use a bigger blast than a plain kill.
    Explosion(sf::Vector2f position, float scale = 1.0f);
    ~Explosion();
    void Draw(sf::RenderWindow* window);
    bool IsExplodeComplete(void) const;

private:
    void Animate(void);

    // Borrowed from the shared texture cache.
    std::vector<const sf::Texture*> _frames;
    sf::Sprite _sprite;
    sf::Sound _soundFire;

    // Per instance. These were function-level statics shared by every explosion, so
    // simultaneous blasts overwrote each other's frame index and reset _explode early --
    // killing several enemies at once visibly truncated the animations.
    int _frameIndex = 0;
    int _animateTick = 0;

    bool _explode = true;
};

#endif // EXPLOSION_H
