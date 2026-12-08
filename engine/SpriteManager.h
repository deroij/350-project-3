#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <string>
#include <vector> //for the github because it breaks the run without it(?)

namespace ECSEngine {

using SpriteID = size_t;

class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    SpriteManager(const SpriteManager &) = delete;
    SpriteManager &operator=(const SpriteManager &) = delete;

    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
    sf::Texture &GetTexture() { return mTexture; }

private:
    std::unordered_map<std::string, sf::Texture> mTextures;
    std::vector<sf::Sprite> mSprites;
    
    // New variables for sprite sheet management
    int mRowMinY, mRowMaxY, mColMinX;
	sf::Texture mTexture;
	std::unordered_map<std::string, SpriteID> mSpriteMap;
	//std::vector<sf::Sprite> mSprites;
};

}  // namespace ECSEngine
