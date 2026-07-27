#ifndef BULLET_H
#define BULLET_H

#include <SFML/Graphics.hpp>
#include <vector>

#include "level_manager.h"

typedef enum
{
    UNASSIGNED,
    PLAYERS_BULLET,
    ENEMYS_BULLET
}bulletOwner_t;

class Bullet : LevelManager
{
public:
    Bullet();
    ~Bullet();
    void Draw(sf::RenderWindow* window);
    void Update(sf::Time frameRate, levels_t level);
    void SetPosition(sf::Vector2f position);
    sf::Vector2f GetPosition(void) const;
    sf::Sprite& GetSprite(void);
    void SetOwner(bulletOwner_t owner);
    bulletOwner_t GetOwner(void) const;

    // Marks the bullet spent. Game sweeps dead bullets from its list once per frame
    // rather than erasing mid-iteration.
    void Invalidate(void);
    bool IsDead(void) const;

private:
    void Animate(void);

    // Frames are borrowed from the shared texture cache, so constructing a bullet no
    // longer reads five PNGs from disk.
    //
    // One sprite holds the position and swaps texture per frame. Previously each of the
    // five frames was its own positioned sprite and GetSprite() returned a copy that
    // SetPosition() never touched -- so a freshly fired bullet reported position (0,0)
    // for its first frame of collision checks, and thereafter lagged a frame behind.
    std::vector<const sf::Texture*> _frames;
    sf::Sprite _sprite;

    // Per instance, so bullets animate independently instead of sharing one counter.
    int _frameIndex = 0;
    int _animateTick = 0;

    bulletOwner_t _owner = UNASSIGNED;
    bool _dead = false;
};

#endif // BULLET_H
