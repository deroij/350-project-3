#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;  // If false, this sprite is drawn in screen space instead of world space

    int layer = 0;
    float parallax = 1.0f;
    std::string shaderName;
    bool visible = true;
    float effectCurrentLifetime = 0.0f;
    float effectMaxLifetime = 0.0f;

    std::vector<SpriteID> frames;
    float frameTime = 0.1f;
    float timer = 0.0f;
    size_t frameIndex = 0;
    bool loop = true;
    bool playing = false;
    bool facingLeft = false;
    //to keep track of animation frames--picks a frame list depending on player context and hands it
    //over to PlayAnimation
    std::vector<SpriteID> idleFrames;
    std::vector<SpriteID> jumpFrames;
    std::vector<SpriteID> fallFrames;
    std::vector<SpriteID> runFrames;

    void PlayAnimation(const std::vector<SpriteID> &newFrames, float secondsPerFrame, bool looping = true){
        if(playing && newFrames == frames){
            return;
        }
        frames = newFrames;
        frameTime = secondsPerFrame;
        loop = looping;
        timer = 0.0f;
        frameIndex = 0;
        playing = !frames.empty();
        if(playing){
            textureID = frames[0];
        }
    }

    void StartEffect(const std::string &shader, float duration){
        shaderName = shader;
        effectCurrentLifetime = 0.0f;
        effectMaxLifetime = duration;
        visible = true;
    }

    void StopAnimation(){
        playing = false;
    }

    void UpdateAnimation(float dt){
        if(!playing || frames.empty() || frameTime <= 0.0f){
            return;
        }
        timer += dt;
        while(timer >= frameTime){
            timer -= frameTime;
            ++frameIndex;
            if(frameIndex >= frames.size()){
                if(loop){
                    frameIndex = 0;
                } else {
                    frameIndex = frames.size() - 1;
                    playing = false;
                    break;
                }
            }
        }
        textureID = frames[frameIndex];
    }
private:
};

}  // namespace ECSEngine
