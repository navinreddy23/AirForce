#include "sky.h"

#include <algorithm>

#include "assets.h"
#include "rng.h"

#define FAR_CLOUD_COUNT     7
#define NEAR_CLOUD_COUNT    5

// Distinct silhouettes, reused by every cloud so the sky does not look stamped from one mould.
#define SHAPE_COUNT         5
#define SHAPE_WIDTH         340
#define SHAPE_HEIGHT        130

// Drift per millisecond, matching the dt convention used everywhere else.
#define FAR_SPEED_MIN       0.010f
#define FAR_SPEED_MAX       0.022f
#define NEAR_SPEED_MIN      0.055f
#define NEAR_SPEED_MAX      0.090f

Sky::Sky(sf::Vector2f viewSize) : _viewSize(viewSize)
{
    BuildShapes();
    BuildClouds();
}

void Sky::BuildShapes(void)
{
    for (int shape = 0; shape < SHAPE_COUNT; shape++)
    {
        auto canvas = std::make_unique<sf::RenderTexture>();

        if (!canvas->create(SHAPE_WIDTH, SHAPE_HEIGHT))
            continue;

        canvas->clear(sf::Color::Transparent);

        // Lobes march left to right along a gently undulating line, drawn opaque so the
        // overlaps merge into one silhouette instead of stacking alpha.
        const int lobes = rng::Int(5, 7);
        const float baseline = SHAPE_HEIGHT * 0.62f;
        float cursor = 26.0f;
        float extent = cursor;

        sf::CircleShape lobe;
        lobe.setFillColor(sf::Color::White);

        for (int i = 0; i < lobes; i++)
        {
            // Taller through the middle, tapering at both ends, like a drawn cloud.
            const float centreBias = 1.0f - std::abs((static_cast<float>(i) / (lobes - 1)) - 0.5f) * 1.4f;
            const float radius = rng::Float(17.0f, 26.0f) + centreBias * 14.0f;

            lobe.setRadius(radius);
            lobe.setOrigin(radius, radius);
            lobe.setPosition(cursor + radius * 0.5f, baseline - radius * 0.45f + rng::Float(-5.0f, 5.0f));
            canvas->draw(lobe);

            cursor += radius * 0.95f;
            extent = cursor + radius * 0.5f;
        }

        // A flat-ish underside, again in the style of the painted art.
        sf::RectangleShape base(sf::Vector2f(extent - 30.0f, 20.0f));
        base.setOrigin(0, 20.0f);
        base.setPosition(24.0f, baseline + 14.0f);
        base.setFillColor(sf::Color::White);
        canvas->draw(base);

        canvas->display();

        _shapes.push_back(std::move(canvas));
        _shapeWidths.push_back(std::min(extent + 24.0f, static_cast<float>(SHAPE_WIDTH)));
    }
}

void Sky::BuildClouds(void)
{
    _clouds.clear();

    if (_shapes.empty())
        return;

    for (int i = 0; i < FAR_CLOUD_COUNT; i++)
        _clouds.push_back(MakeCloud(false));

    for (int i = 0; i < NEAR_CLOUD_COUNT; i++)
        _clouds.push_back(MakeCloud(true));

    // Spread the starting positions across the sky rather than letting everything stream in
    // from the right edge at once.
    for (Cloud& cloud : _clouds)
        cloud.position.x = rng::Float(-cloud.width, _viewSize.x);
}

Sky::Cloud Sky::MakeCloud(bool near) const
{
    Cloud cloud;

    cloud.shape = static_cast<size_t>(rng::Int(0, static_cast<int>(_shapes.size()) - 1));
    cloud.scale = near ? rng::Float(0.85f, 1.35f) : rng::Float(0.40f, 0.68f);
    cloud.speed = near ? rng::Float(NEAR_SPEED_MIN, NEAR_SPEED_MAX)
                       : rng::Float(FAR_SPEED_MIN, FAR_SPEED_MAX);

    // Near clouds sit lower and read more solidly; far ones hang high and pale, which is
    // roughly how the painted backdrops are composed. Kept translucent so the artwork and
    // the aircraft always stay readable through them.
    cloud.alpha = static_cast<sf::Uint8>(near ? rng::Int(78, 122) : rng::Int(38, 66));
    cloud.position.y = near ? rng::Float(_viewSize.y * 0.08f, _viewSize.y * 0.70f)
                            : rng::Float(_viewSize.y * 0.03f, _viewSize.y * 0.42f);

    cloud.width = _shapeWidths[cloud.shape] * cloud.scale;
    return cloud;
}

void Sky::SetLevel(levels_t level)
{
    const int wanted = static_cast<int>(GetValue(BACKGROUND_ID, level));

    if (wanted != _backgroundId)
    {
        _backgroundId = wanted;

        // Background_2.png shipped with the repository but was never loaded before.
        const sf::Texture* texture =
            assets::Texture("Graphics/Background_" + std::to_string(_backgroundId) + ".png");

        _backdrop.setTexture(*texture, true);

        // Scale to cover, uniformly. The two backdrops have very different aspect ratios, so
        // a hardcoded scale would letterbox one of them.
        const sf::Vector2u size = texture->getSize();

        if (size.x > 0 && size.y > 0)
        {
            const float scale = std::max(_viewSize.x / size.x, _viewSize.y / size.y);
            _backdrop.setScale(scale, scale);
            _backdrop.setPosition(0, 0);
        }
    }

    // Later levels drift faster, so the rising pace is felt and not only fought.
    _speedScale = 1.0f + static_cast<float>(level) * 0.09f;
}

void Sky::Update(sf::Time frameRate)
{
    const float dt = frameRate.asMilliseconds();

    for (Cloud& cloud : _clouds)
    {
        cloud.position.x -= cloud.speed * _speedScale * dt;

        if (cloud.position.x + cloud.width < 0)
        {
            // Recycled off the right edge with a fresh silhouette, so the sky does not
            // visibly repeat on a fixed cycle.
            const bool near = cloud.speed >= NEAR_SPEED_MIN;
            cloud = MakeCloud(near);
            cloud.position.x = _viewSize.x + rng::Float(20.0f, 260.0f);
        }
    }
}

void Sky::Draw(sf::RenderWindow* window)
{
    window->draw(_backdrop);

    sf::Sprite cloudSprite;

    for (const Cloud& cloud : _clouds)
    {
        cloudSprite.setTexture(_shapes[cloud.shape]->getTexture(), true);
        cloudSprite.setScale(cloud.scale, cloud.scale);
        cloudSprite.setPosition(cloud.position);
        cloudSprite.setColor(sf::Color(255, 255, 255, cloud.alpha));

        window->draw(cloudSprite);
    }
}
