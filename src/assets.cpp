#include "assets.h"

#include <filesystem>
#include <iostream>
#include <map>

namespace
{
    // Resolved once on first use. The configure-time path is tried first so the game runs
    // from any working directory; the relative fallbacks keep a copied binary working as
    // long as it sits next to (or one level below) the Assets directory.
    const std::string& AssetRoot(void)
    {
        static const std::string root = []() -> std::string
        {
            std::vector<std::string> candidates;
#ifdef AIRFORCE_ASSET_DIR
            candidates.push_back(AIRFORCE_ASSET_DIR);
#endif
            candidates.push_back("../Assets");
            candidates.push_back("Assets");

            std::error_code ec;
            for (const std::string& candidate : candidates)
            {
                if (std::filesystem::is_directory(candidate, ec))
                    return candidate;
            }

            std::cerr << "[assets] no Assets directory found; tried:";
            for (const std::string& candidate : candidates)
                std::cerr << " '" << candidate << "'";
            std::cerr << std::endl;

            return candidates.back();
        }();

        return root;
    }

    // Shown instead of nothing when a file is missing, so the mistake is visible in game
    // rather than appearing as an object that renders blank.
    const sf::Texture& PlaceholderTexture(void)
    {
        static const sf::Texture placeholder = []()
        {
            sf::Image image;
            image.create(32, 32, sf::Color::Magenta);
            sf::Texture texture;
            texture.loadFromImage(image);
            return texture;
        }();

        return placeholder;
    }

    // std::map is node-based, so references handed out by Texture()/SoundBuffer() stay
    // valid no matter how many assets are cached afterwards.
    std::map<std::string, sf::Texture>     g_textures;
    std::map<std::string, sf::SoundBuffer> g_soundBuffers;
    std::map<std::string, sf::Font>        g_fonts;
}

std::string assets::Path(const std::string& relative)
{
    return AssetRoot() + "/" + relative;
}

std::string assets::DataPath(const std::string& filename)
{
    std::error_code ec;
    std::filesystem::path parent = std::filesystem::absolute(AssetRoot(), ec).parent_path();

    if (ec || parent.empty())
        return filename;

    return (parent / filename).string();
}

const sf::Texture* assets::Texture(const std::string& relative)
{
    auto existing = g_textures.find(relative);
    if (existing != g_textures.end())
        return &existing->second;

    sf::Texture texture;
    if (!texture.loadFromFile(Path(relative)))
    {
        std::cerr << "[assets] failed to load texture '" << Path(relative) << "'" << std::endl;
        return &PlaceholderTexture();
    }

    texture.setSmooth(true);
    return &g_textures.emplace(relative, std::move(texture)).first->second;
}

const sf::SoundBuffer* assets::SoundBuffer(const std::string& relative)
{
    auto existing = g_soundBuffers.find(relative);
    if (existing != g_soundBuffers.end())
        return &existing->second;

    sf::SoundBuffer buffer;
    if (!buffer.loadFromFile(Path(relative)))
        std::cerr << "[assets] failed to load sound '" << Path(relative) << "'" << std::endl;

    // An empty buffer is cached on failure too: it plays silently rather than crashing, and
    // it stops the game retrying a missing file every time the sound is triggered.
    return &g_soundBuffers.emplace(relative, std::move(buffer)).first->second;
}

const sf::Font* assets::Font(const std::string& relative)
{
    auto existing = g_fonts.find(relative);
    if (existing != g_fonts.end())
        return &existing->second;

    sf::Font font;
    if (!font.loadFromFile(Path(relative)))
        std::cerr << "[assets] failed to load font '" << Path(relative) << "'" << std::endl;

    return &g_fonts.emplace(relative, std::move(font)).first->second;
}

void assets::LoadFrames(std::vector<const sf::Texture*>& frames, const std::string& dir,
                        const std::string& prefix, int count)
{
    frames.clear();
    frames.reserve(static_cast<size_t>(count));

    for (int i = 1; i <= count; i++)
        frames.push_back(Texture(dir + "/" + prefix + "_" + std::to_string(i) + ".png"));
}

void assets::Clear(void)
{
    g_textures.clear();
    g_soundBuffers.clear();
    g_fonts.clear();
}
