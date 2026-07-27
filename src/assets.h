#ifndef ASSETS_H
#define ASSETS_H

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

/*
 * Central asset access.
 *
 * Two problems are solved here:
 *
 *  1. Paths. Everything used to be hardcoded as "../Assets/...", so the binary only ran
 *     from inside build/. Path() resolves against the absolute directory baked in at
 *     configure time, falling back to ../Assets and ./Assets.
 *
 *  2. Repeated loading. Every Bullet used to load 5 PNGs from disk in its constructor and
 *     every Coin loaded 30, so firing a shot hit the disk and spawning a coin allocated
 *     ~8 MB of texture memory. Texture() and SoundBuffer() cache by path, so each file is
 *     loaded once for the whole process and callers just hold references.
 *
 * Loads are also checked. A missing file previously produced a silently invisible sprite;
 * now it logs to stderr and yields a bright magenta placeholder that is obvious on screen.
 */
namespace assets
{
    // Absolute path for an Assets-relative path, e.g. "Graphics/Menu.png".
    std::string Path(const std::string& relative);

    // Absolute path for a file the game writes, such as the saved high score. Resolved
    // next to the Assets directory rather than in the current directory, so the value does
    // not silently change depending on where the binary was launched from.
    std::string DataPath(const std::string& filename);

    // Cached lookups. Never return null -- a missing file yields a visible placeholder.
    // Pointers rather than references for two reasons: they are honest about being handles
    // into a cache, and binding a reference to a call like Texture("a" + b + ".png") trips
    // GCC's -Wdangling-reference heuristic, which cannot see that the result outlives the
    // temporary argument.
    //
    // Valid until Clear().
    const sf::Texture* Texture(const std::string& relative);
    const sf::SoundBuffer* SoundBuffer(const std::string& relative);
    const sf::Font* Font(const std::string& relative);

    // Fills `frames` with the cached textures <dir>/<prefix>_1.png .. <prefix>_<count>.png.
    // Replaces the near-identical load loop that appeared in five classes.
    void LoadFrames(std::vector<const sf::Texture*>& frames, const std::string& dir,
                    const std::string& prefix, int count);

    // Releases every cached asset. Call while the render window still exists so textures
    // are freed with a live GL context. Callers must have stopped drawing by then.
    void Clear(void);
}

#endif // ASSETS_H
