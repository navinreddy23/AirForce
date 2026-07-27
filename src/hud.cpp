#include "hud.h"

#include "assets.h"

#define STATS_CHAR_SIZE     34
#define BANNER_CHAR_SIZE    96

#define COMBO_CHAR_SIZE     40
#define POPUP_CHAR_SIZE     26

// 1.5 seconds at 60 ticks per second.
#define BANNER_TICKS        90
#define COMBO_PULSE_TICKS   16
#define POPUP_TICKS         48

// How far a score popup drifts upward over its life, in pixels.
#define POPUP_RISE          44.0f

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

    _comboText.setFont(*font);
    _comboText.setCharacterSize(COMBO_CHAR_SIZE);
    _comboText.setOutlineColor(sf::Color(0, 0, 0, 210));
    _comboText.setOutlineThickness(2.0f);

    _popupText.setFont(*font);
    _popupText.setCharacterSize(POPUP_CHAR_SIZE);
    _popupText.setOutlineColor(sf::Color(0, 0, 0, 200));
    _popupText.setOutlineThickness(2.0f);
}

void Hud::SetCombo(int multiplier)
{
    // Pulse on the way up only, so the readout draws the eye when a streak grows rather
    // than twitching every time one lapses.
    if (multiplier > _comboMultiplier)
        _comboPulse = COMBO_PULSE_TICKS;

    _comboMultiplier = multiplier;
}

void Hud::AddPopup(sf::Vector2f position, const std::string& text, sf::Color colour)
{
    Popup popup;
    popup.position = position;
    popup.text = text;
    popup.colour = colour;
    popup.maxTicks = POPUP_TICKS;
    popup.ticks = POPUP_TICKS;

    _popups.push_back(popup);
}

void Hud::Clear(void)
{
    _popups.clear();
    _bannerTicks = 0;
    _comboMultiplier = 1;
    _comboPulse = 0;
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

    if (_comboPulse > 0)
        _comboPulse--;

    for (size_t i = 0; i < _popups.size();)
    {
        if (--_popups[i].ticks <= 0)
        {
            _popups[i] = _popups.back();
            _popups.pop_back();
            continue;
        }

        i++;
    }
}

void Hud::Draw(sf::RenderWindow* window)
{
    window->draw(_statsText);

    // Floating score, drawn before the banner so a level-up headline sits on top.
    for (const Popup& popup : _popups)
    {
        const float progress = 1.0f - static_cast<float>(popup.ticks) / popup.maxTicks;

        // Fades over the back half only, so the number is fully legible as it appears.
        const float alpha = (progress > 0.5f) ? (1.0f - (progress - 0.5f) * 2.0f) : 1.0f;

        sf::Color fill = popup.colour;
        fill.a = static_cast<sf::Uint8>(255 * alpha);

        sf::Color outline(0, 0, 0, static_cast<sf::Uint8>(200 * alpha));

        _popupText.setString(popup.text);
        _popupText.setFillColor(fill);
        _popupText.setOutlineColor(outline);

        const sf::FloatRect bounds = _popupText.getLocalBounds();
        _popupText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
        _popupText.setPosition(popup.position.x, popup.position.y - POPUP_RISE * progress);

        window->draw(_popupText);
    }

    if (_comboMultiplier > 1)
    {
        _comboText.setString("x" + std::to_string(_comboMultiplier) + " COMBO");

        // Swells briefly when the streak climbs.
        const float pulse = 1.0f + 0.28f * (static_cast<float>(_comboPulse) / COMBO_PULSE_TICKS);
        _comboText.setScale(pulse, pulse);

        // Warmer as the streak grows, so the colour alone signals how well it is going.
        _comboText.setFillColor(_comboMultiplier >= 3 ? sf::Color(255, 120, 70)
                                                     : sf::Color(255, 205, 80));

        const sf::FloatRect bounds = _comboText.getLocalBounds();
        _comboText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
        _comboText.setPosition(_viewSize.x * 0.5f, _viewSize.y * 0.11f);

        window->draw(_comboText);
    }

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
