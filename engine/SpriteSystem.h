#pragma once

#include <bitset>
#include <unordered_map>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "CollisionComponent.h" //checks for player's onGround Or onWalls
#include "ScoreComponent.h" //star pickups
#include "SpriteManager.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <iostream>

namespace ECSEngine {
    const float kAnimationDt = 1.0f / 60.0f;

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override { 
        auto& entityManager = scene->GetEntityManager();
        auto& spriteManager = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        auto& shaderManager = scene->GetShaderManager();
        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        sf::RenderStates sheetStates;
        sheetStates.texture = &spriteManager.GetTexture();

        window->clear(sf::Color(40, 40, 90));

        const float kCameraStartX = 512.0f;
        float cameraX = kCameraStartX;
        for(const auto& entity : entityManager){
            if(entityManager.template HasComponent<CameraComponent>(entity.GetID())){
                cameraX = entityManager.template GetComponent<CameraComponent>(entity.GetID()).position.x;
                break;
            }
        }

        for (const auto& entity : entityManager){
            EntityID id = entity.GetID();


            if(!entityManager.template HasComponent<SpriteComponent>(id) ||
               !entityManager.template HasComponent<LocationComponent>(id)){
                continue;
            }

            auto& spriteComp = entityManager.template GetComponent<SpriteComponent>(id);
            auto& location = entityManager.template GetComponent<LocationComponent>(id);

            

            if(entityManager.template HasComponent<InputComponent>(id)){
                auto& input = entityManager.template GetComponent<InputComponent>(id);
                auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                auto& collision = entityManager.template GetComponent<CollisionComponent>(id);

                //Created to decide which way the player is facing
                bool left = input.keydown[Key::Left];
                bool right = input.keydown[Key::Right];
                if(left != right){
                    spriteComp.facingLeft = left;
                }

                //ensures animation isn't playing when running into a wall
                const float kMoveThreshold = 0.5f;
                bool moving = std::abs(movement.velocity.x) > kMoveThreshold;

                //logic for what animation to play
                if(!collision.onGround){
                     if(movement.velocity.y < 0){
                     spriteComp.PlayAnimation(spriteComp.jumpFrames, 0.1f, true);
                    } else {
                        spriteComp.PlayAnimation(spriteComp.fallFrames, 0.1f, true);
                    }
                } else if(moving){
                    spriteComp.PlayAnimation(spriteComp.runFrames, 0.1f, true);
                } else {
                    spriteComp.PlayAnimation(spriteComp.idleFrames, 0.25f, true);
                } 
                
                //avoid dust spam
                if(mCooldown > 0){
                    --mCooldown;
                }
                if(!collision.onGround){
                    ++mAirFrames;
                }
                bool landed = collision.onGround && mAirFrames >= 4;   // was airborne a few frames
                if(collision.onGround){
                    mAirFrames = 0;
                }
                bool hitLeft  = collision.onLeftWall  && !mWasLeftWall  && !collision.onGround;
                bool hitRight = collision.onRightWall && !mWasRightWall && !collision.onGround;
                mWasLeftWall = collision.onLeftWall;
                mWasRightWall = collision.onRightWall;

                if(mCooldown <= 0){
                    if(landed){
                        TriggerEffect(entityManager, "dust", 0.4f, location.loc.x + 32 - 48, location.loc.y - 16);
                        mCooldown = 8;
                    } else if(hitLeft){
                        TriggerEffect(entityManager, "dust", 0.4f, location.loc.x - 48, location.loc.y - 31);
                        mCooldown = 8;
                    } else if(hitRight){
                        TriggerEffect(entityManager, "dust", 0.4f, location.loc.x + 64 - 48, location.loc.y - 31);
                        mCooldown = 8;
                    }
                }


                //sparkle effect starts here
                for(const auto& other : entityManager){
                    if(!entityManager.template HasComponent<ScoreComponent>(other.GetID())){
                        continue;
                    }
                    int score = entityManager.template GetComponent<ScoreComponent>(other.GetID()).score;
                    if(mLastScore >= 0 && score > mLastScore){
                        TriggerEffect(entityManager, "sparkle", 0.6f, location.loc.x + 32 - 64, location.loc.y + 32 - 64);
                    }
                    mLastScore = score;
                    break;
                }
                
            }

            if (entityManager.template HasComponent<CollisionComponent>(id)){
                auto& collision = entityManager.template GetComponent<CollisionComponent>(id);

                if (collision.isFlag){
                    spriteComp.PlayAnimation(spriteComp.idleFrames, 0.25f, true);
                }
            }
            spriteComp.UpdateAnimation(1.0f / 60.0f);

            

            if(!spriteComp.visible){
                continue;
            }
            if(!spriteComp.shaderName.empty()){
                spriteComp.effectCurrentLifetime += kAnimationDt;
                if(spriteComp.effectMaxLifetime > 0 && spriteComp.effectCurrentLifetime >= spriteComp.effectMaxLifetime){
                    spriteComp.visible = false;
                    continue;
                }
            }

            Rect rect;

            if (entityManager.template HasComponent<InputComponent>(id)) {
                rect = Rect{{location.loc.x + spriteComp.bounds.topLeft.x, location.loc.y + spriteComp.bounds.topLeft.y},
                        spriteComp.bounds.width * 2.0f, spriteComp.bounds.height * 2.0f};
            } else {
                rect = Rect{{location.loc.x + spriteComp.bounds.topLeft.x, location.loc.y + spriteComp.bounds.topLeft.y},
                        spriteComp.bounds.width, spriteComp.bounds.height};
            
            }

            if(spriteComp.worldSpace){
                rect.topLeft.x += (cameraX - kCameraStartX) * (1.0f - spriteComp.parallax);
                rect = windowManager.WorldToWindow(rect);
            }

            sf::Sprite& sprite = spriteManager.GetSprite(spriteComp.textureID);
            sf::IntRect textRect = sprite.getTextureRect();

            float x0 = rect.topLeft.x;
            float y0 = rect.topLeft.y;
            float x1 = x0 + rect.width;
            float y1 = y0 + rect.height;
            float u0 = static_cast<float>(textRect.position.x);
            float v0 = static_cast<float>(textRect.position.y);
            float u1 = u0 + textRect.size.x;
            float v1 = v0 + textRect.size.y;
            if(spriteComp.facingLeft){
                std::swap(u0, u1);   //mirror the sprite
            }

            sf::Vertex corners[6] = {
                {{x0, y0}, sf::Color::White, {u0, v0}}, {{x1, y0}, sf::Color::White, {u1, v0}},
                {{x0, y1}, sf::Color::White, {u0, v1}}, {{x0, y1}, sf::Color::White, {u0, v1}},
                {{x1, y0}, sf::Color::White, {u1, v0}}, {{x1, y1}, sf::Color::White, {u1, v1}}};

            sf::Shader* shader = nullptr;
            if(!spriteComp.shaderName.empty()){
                shader = shaderManager.GetShader(spriteComp.shaderName);
            }

            if(shader == nullptr){
                for(const auto& corner : corners){
                    batch.append(corner);
                }
            } else {
                window->draw(batch, sheetStates);   //draw what came before this effect first
                batch.clear();

                sf::VertexArray effect(sf::PrimitiveType::Triangles);
                for(const auto& corner : corners){
                    effect.append(corner);
                }
                sf::Vector2u sheet = spriteManager.GetTexture().getSize();
                shader->setUniform("texture", sf::Shader::CurrentTexture);
                shader->setUniform("spriteRect", sf::Glsl::Vec4(
                    textRect.position.x / static_cast<float>(sheet.x), textRect.position.y / static_cast<float>(sheet.y),
                    textRect.size.x / static_cast<float>(sheet.x), textRect.size.y / static_cast<float>(sheet.y)));
                float progress = 0.0f;
                if(spriteComp.effectMaxLifetime > 0){
                    progress = spriteComp.effectCurrentLifetime / spriteComp.effectMaxLifetime;
                }
                shader->setUniform("progress", progress);

                sf::RenderStates effectStates = sheetStates;
                effectStates.shader = shader;
                window->draw(effect, effectStates);
            }
        }

        window->draw(batch, sheetStates);

        

        window->display();
        return kContinue;
     }

    private:
    //All created for particles and sprite animations
        int mAirFrames = 0;
        int mCooldown = 0;
        int mLastScore = -1;
        bool mWasLeftWall = false;
        bool mWasRightWall = false;

    //reuse a hidden effect entity that has this shader name
        void TriggerEffect(EntityManager<Components...>& em, const std::string& shader, float duration, float x, float y){
            for(const auto& entity : em){
                EntityID id = entity.GetID();
                if(!em.template HasComponent<SpriteComponent>(id)){
                    continue;
                }
                auto& sc = em.template GetComponent<SpriteComponent>(id);
                if(sc.visible || sc.shaderName != shader){
                    continue;
                }
                em.template GetComponent<LocationComponent>(id).loc = Point2D{x, y};
                sc.StartEffect(shader, duration);
                return;
            }
        }
};

}  // namespace ECSEngine
