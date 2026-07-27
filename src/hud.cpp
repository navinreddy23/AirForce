#include "hud.h"

#include "assets.h"

#define STATS_CHAR_SIZE     34
#define BANNER_CHAR_SIZE    96

// 1.5 seconds at 60 ticks per second.
#define BANNER_TICKS        90

Hud::Hud(sf::Vector2f viewSize) : _viewSize(viewSize)
{
    const sf::Font* font = assets::Font("Fonts/Font.ttf");

    _statsText.setFont(*font);
    _statsText.setCharacterSize(STATS_CHAR_SIZE);
    _statsText.setFillColor(sf::Color::White);

    // Drawn with a dark outline so it stays legible against both backgrounds.
    _statsText.setOutlineColor(sf::Color(0, 0, 0, 200));
    _statsText.setOutlineThickness(2.0f);

    // Left-aligned at a fixed corner, so no origin adjustment is needed. The original
    // centred the origin using the bounds of the placeholder string "Score", before the
    // real text was ever set, which left the readout offset by an arbitrary amount.
    _statsText.setPosition(sf::Vector2f(_viewSize.x * 0.03f, _viewSize.y * 0.02f));

    _bannerText.setFont(*font);
    _bannerText.setCharacterSize(BANNER_CHAR_SIZE);
    _bannerText.setFillColor(sf::Color(255, 220, 90));
    _bannerText.setOutlineColor(sf::Color(0, 0, 0, 220));
    _bannerText.setOutlineThickness(3.0f);
}

void Hud::SetStats(int lives, int score, int highScore, int level, int missiles)
{
    _statsText.setString(
        "Lives: " + std::to_string(lives) +
        "   Missiles: " + std::to_string(missiles) +
        "   Score: " + std::to_string(score) +
        "   Best: " + std::to_string(highScore) +
        "   Level: " + std::to_string(level));
}

void Hud::ShowLevelBanner(int level)
{
    _bannerText.setString("LEVEL " + std::to_string(level));

    // Origin is recomputed after the string is set, otherwise the banner is centred using
    // the previous string's width.
    const sf::FloatRect bounds = _bannerText.getLocalBounds();
    _bannerText.setOrigin(bounds.left + bounds.width / 2.0f,
                          bounds.top + bounds.height / 2.0f);
    _bannerText.setPosition(_viewSize.x / 2.0f, _viewSize.y * 0.32f);

    _bannerTicks = BANNER_TICKS;
}

void Hud::Update(void)
{
    if (_bannerTicks > 0)
        _bannerTicks--;
}

void Hud::Draw(sf::RenderWindow* window)
{
    window->draw(_statsText);

    if (_bannerTicks <= 0)
        return;

    // Fade out over the last third of its life.
    const float remaining = static_cast<float>(_bannerTicks) / BANNER_TICKS;
    const float alpha = (remaining < 0.33f) ? (remaining / 0.33f) : 1.0f;

    sf::Color fill = _bannerText.getFillColor();
    sf::Color outline = _bannerText.getOutlineColor();

    fill.a = static_cast<sf::Uint8>(255 * alpha);
    outline.a = static_cast<sf::Uint8>(220 * alpha);

    _bannerText.setFillColor(fill);
    _bannerText.setOutlineColor(outline);

    window->draw(_bannerText);

    // Restored so the next banner starts fully opaque.
    fill.a = 255;
    outline.a = 220;
    _bannerText.setFillColor(fill);
    _bannerText.setOutlineColor(outline);
}
