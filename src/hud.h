#ifndef HUD_H
#define HUD_H

#include <SFML/Graphics.hpp>

/*
 * On-screen readouts.
 *
 * Game used to own a single sf::Text showing lives and score. There is now enough to
 * report -- level, missile ammo and the best score, plus a level-up banner -- that it is
 * worth keeping separate.
 */
class Hud
{
public:
    Hud(sf::Vector2f viewSize);

    void SetStats(int lives, int score, int highScore, int level, int missiles);

    // Shown briefly when the player reaches a new level, so progression is noticeable.
    void ShowLevelBanner(int level);

    // Advances the banner timer. Called once per logic tick.
    void Update(void);

    void Draw(sf::RenderWindow* window);

private:
    sf::Vector2f _viewSize;

    sf::Text _statsText;
    sf::Text _bannerText;

    int _bannerTicks = 0;
};

#endif // HUD_H
