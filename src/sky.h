#ifndef SKY_H
#define SKY_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

#include "level_manager.h"

/*
 * The backdrop.
 *
 * The background used to be a single static sprite, which made a game about flying feel
 * completely still -- nothing on screen moved except the aircraft and whatever was shooting
 * at it.
 *
 * There is no layered background art to parallax, so the depth is built procedurally: the
 * painted backdrop stays put and two banks of generated clouds drift across it at different
 * speeds. The near bank moves several times faster than the far one, which is what sells
 * the sense of travel. Everything is drawn behind the gameplay so nothing is ever obscured,
 * and the drift speed rises with the level, so the later stages feel faster as well as
 * harder.
 */
class Sky : LevelManager
{
public:
    Sky(sf::Vector2f viewSize);

    // Swaps the painted backdrop and re-bases the drift speed for the level.
    void SetLevel(levels_t level);

    void Update(sf::Time frameRate);
    void Draw(sf::RenderWindow* window);

private:
    struct Cloud
    {
        size_t shape;       // index into _shapes
        sf::Vector2f position;
        float scale;
        float speed;
        sf::Uint8 alpha;
        float width;
    };

    // Each silhouette is drawn once, at full opacity, into its own texture. Drawing the
    // lobes directly as translucent circles every frame made every overlap darker than the
    // rest, so a "cloud" read as a pile of visible discs instead of one soft shape. Baking
    // the silhouette and then drawing that with alpha keeps it a single flat mass.
    void BuildShapes(void);
    void BuildClouds(void);
    Cloud MakeCloud(bool near) const;

    sf::Vector2f _viewSize;

    sf::Sprite _backdrop;
    int _backgroundId = 0;

    // RenderTexture is neither copyable nor movable in SFML 2.5, hence the indirection.
    std::vector<std::unique_ptr<sf::RenderTexture>> _shapes;
    std::vector<float> _shapeWidths;

    std::vector<Cloud> _clouds;
    float _speedScale = 1.0f;
};

#endif // SKY_H
