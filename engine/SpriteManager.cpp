#include "SpriteManager.h"
#include <SFML/Graphics/Image.hpp>
#include <stdexcept> //for the git cmake to run because for whatever reason it breaks without it(?)

namespace ECSEngine {

    namespace {
        constexpr int kSheetSize = 2048;
    }

    SpriteManager::SpriteManager() : mRowMinY(0), mRowMaxY(0), mColMinX(0){
        if(!mTexture.resize({static_cast<unsigned>(kSheetSize), static_cast<unsigned>(kSheetSize)})){
            throw std::runtime_error("Failed to create sprite sheet");
        }
        mTexture.update(sf::Image({static_cast<unsigned>(kSheetSize), static_cast<unsigned>(kSheetSize)}, sf::Color::Transparent));
    }

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    auto search = mTextures.find(texturePath);
    if(search == mTextures.end()){
        sf::Texture texture;
        if(!texture.loadFromFile(texturePath)){
            throw std::runtime_error("Failed to load texture: " + texturePath);
        }
        search = mTextures.emplace(texturePath, std::move(texture)).first;
    }
    
    const int x = static_cast<int>(sourceRect.topLeft.x);
    const int y = static_cast<int>(sourceRect.topLeft.y);
    const int w = static_cast<int>(sourceRect.width);
    const int h = static_cast<int>(sourceRect.height);

    if(mColMinX + w > kSheetSize){
        mRowMinY = mRowMaxY;
        mColMinX = 0;
    }

    if(mRowMinY + h > kSheetSize){
        throw std::runtime_error("Sprite sheet is full: " + texturePath);
    }

    sf::Image crop({static_cast<unsigned>(w), static_cast<unsigned>(h)}, sf::Color::Transparent);
    if(!crop.copy(search->second.copyToImage(), {0, 0}, sf::IntRect({x, y}, {w, h}))){
        throw std::runtime_error("Source rect outside of image: " + texturePath);
    }
    mTexture.update(crop, {static_cast<unsigned>(mColMinX), static_cast<unsigned>(mRowMinY)});

    sf::Sprite sprite(mTexture);
    sprite.setTextureRect(sf::IntRect({mColMinX, mRowMinY}, {w, h}));
    mSprites.push_back(sprite);

    mRowMaxY = std::max(mRowMaxY, mRowMinY + h);
    mColMinX += w;
    return mSprites.size() - 1;
}                                  
                                    

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    return mSprites.at(id);
}

}  // namespace ECSEngine
