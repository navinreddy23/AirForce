#ifndef HUD_H
#define HUD_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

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

    // Kill streak multiplier, drawn only while it is actually above 1x.
    void SetCombo(int multiplier);

    // Score earned floats up from where it was earned, so the reward is tied to the place
    // it came from instead of only ticking a counter in the corner.
    void AddPopup(sf::Vector2f position, const std::string& text, sf::Color colour);

    // Advances the banner, combo pulse and popup timers. Called once per logic tick.
    void Update(void);

    void Draw(sf::RenderWindow* window);

    void Clear(void);

private:
    struct Popup
    {
        sf::Vector2f position;
        std::string text;
        sf::Color colour;
        int ticks;
        int maxTicks;
    };

    sf::Vector2f _viewSize;

    sf::Text _statsText;
    sf::Text _bannerText;
    sf::Text _comboText;
    sf::Text _popupText;

    std::vector<Popup> _popups;

    int _bannerTicks = 0;
    int _comboMultiplier = 1;
    int _comboPulse = 0;
};

#endif // HUD_H
