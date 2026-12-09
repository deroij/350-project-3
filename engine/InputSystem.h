#pragma once

#include <algorithm>
#include <string>


#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "SystemManager.h"
#include "InventoryComponent.h"

namespace ECSEngine {

const float kMaxRunVelocity = 6;
const float kMaxJumpVelocity = 10;
const float kDashVelocity = 40;
const float kJumpVelocity = 25;
const float kGroundRunAcceleration = 1;
const float kAirRunAcceleration = 0.8f;
const float kDashInterval = 60;

const int kDashCooldown = 30;
const int kDashFrames = 5;

const float kWallJumpVelocityX = 10;
const float kWallJumpVelocityY = 25;
const int kWallJumpFrames = 8;

template <typename... Components>
class InputSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override { 
        auto& entityManager = scene->GetEntityManager();
        auto& soundManager = engine->GetSoundManager();

        if (scene->GetName() == "Main Menu Scene" || scene->GetName() == "Pause Scene" ||
            scene->GetName() == "Wall Jump Scene" || scene->GetName() == "Dash Scene") {
            for(const auto& entity : entityManager){
                EntityID id = entity.GetID();

                if (!entityManager.template HasComponent<InputComponent>(id)){
                    continue;
                }

                auto& input = entityManager.template GetComponent<InputComponent>(id);

                if((input.keydown[Key::Enter] && !input.lastKeydown[Key::Enter]) || 
                (input.keydown[Key::Space] && !input.lastKeydown[Key::Space]) || 
                (input.keydown[Key::Z] && !input.lastKeydown[Key::Z])){
                    input.lastKeydown = input.keydown;

                    return kExit;
                }

                input.lastKeydown = input.keydown;
            }
            return kContinue;
        }

        for(const auto& entity : entityManager){
            EntityID id = entity.GetID();

            if (!entityManager.template HasComponent<InputComponent>(id) ||
                !entityManager.template HasComponent<MovementComponent>(id) ||
                !entityManager.template HasComponent<CollisionComponent>(id) ||
                !entityManager.template HasComponent<InventoryComponent>(id)){
                    continue;
            }

            auto& input = entityManager.template GetComponent<InputComponent>(id);
            auto& movement = entityManager.template GetComponent<MovementComponent>(id);
            auto& collision = entityManager.template GetComponent<CollisionComponent>(id);
            auto& inventory = entityManager.template GetComponent<InventoryComponent>(id);

            if (input.keydown[Key::Escape] && !input.lastKeydown[Key::Escape]){
                engine->RunScene("Pause");

                input.lastKeydown = input.keydown;
                return kContinue;
            }

            bool left = input.keydown[Key::Left];
            bool right = input.keydown[Key::Right];

            bool jumpDown = input.keydown[Key::Z];
            bool jumpWasDown = input.lastKeydown[Key::Z];
            bool jumpPressed = jumpDown && !jumpWasDown;

            if(input.lastDash > 0){
                --input.lastDash;
            }

            bool dashing = input.lastDash > kDashCooldown - kDashFrames;

            bool pushingIntoLeftWall = collision.onLeftWall && left && inventory.orangeGem;
            bool pushingIntoRightWall = collision.onRightWall && right && inventory.orangeGem;
            if (collision.onGround){
                input.lastWall = 0;
                input.coyoteTime = 12;
                input.wallJumpProtection = 0;
            } else if (pushingIntoLeftWall){
                input.lastWall = -1;
                input.coyoteTime = 12;
            } else if (pushingIntoRightWall){
                input.lastWall = 1;
                input.coyoteTime = 12;
            }

            bool dashPressed = input.keydown[Key::C] && !input.lastKeydown[Key::C] && inventory.blueGem;
            if(dashPressed && input.lastDash <= 0 && (left != right)){
                if((right && !pushingIntoRightWall) || (left && pushingIntoLeftWall)){
                    movement.velocity.x = kDashVelocity;
                } else {
                    movement.velocity.x = -kDashVelocity;
                }
                movement.velocity.y = 0;
                input.lastDash = kDashCooldown;
                dashing = true;

                if(entityManager.template HasComponent<GravityComponent>(id)){
                    entityManager.template GetComponent<GravityComponent>(id).disabledTimer = kDashFrames;
                }
            }

            bool wallJumping = input.wallJumpProtection > 0;

            if(jumpPressed && !collision.onGround && ((pushingIntoLeftWall || pushingIntoRightWall) || (input.lastWall != 0 && input.coyoteTime > 0))){
                if(pushingIntoLeftWall){
                    auto& sound = soundManager.GetSound("jump");
                    sound.play();

                    movement.velocity.x = kWallJumpVelocityX;
                } else if (pushingIntoRightWall){
                    auto& sound = soundManager.GetSound("jump");
                    sound.play();

                    movement.velocity.x = -kWallJumpVelocityX;
                } else if (input.lastWall == -1){
                    auto& sound = soundManager.GetSound("jump");
                    sound.play();

                    movement.velocity.x = kWallJumpVelocityX;
                } else if (input.lastWall == 1){
                    auto& sound = soundManager.GetSound("jump");
                    sound.play();

                    movement.velocity.x = -kWallJumpVelocityX;
                }

                movement.velocity.y = -kWallJumpVelocityY;
                input.wallJumpProtection = kWallJumpFrames;
                wallJumping = true;
                input.coyoteTime = 0;
                input.lastWall = 0;
            }

            if(!dashing && !wallJumping){
                float accel;
                if(collision.onGround){
                    accel = kGroundRunAcceleration;
                } else {
                    accel = kAirRunAcceleration;
                    if(input.coyoteTime > 0){
                        --input.coyoteTime;
                    }
                }

                if(right && !left){
                    movement.velocity.x += accel;
                } else if(left && !right){
                    movement.velocity.x -= accel;
                } else {
                    movement.velocity.x = 0;
                }

                movement.velocity.x = std::clamp(movement.velocity.x, -kMaxRunVelocity, kMaxRunVelocity);
            }

            if (wallJumping){
                float accel = 2.5f;
                if(right && !left){
                    movement.velocity.x += accel;
                } else if(left && !right){
                    movement.velocity.x -= accel;
                } else {
                    movement.velocity.x = 0;
                }

                movement.velocity.x = std::clamp(movement.velocity.x, -kMaxJumpVelocity, kMaxJumpVelocity);
            }

            
            if(jumpPressed && (collision.onGround || input.coyoteTime > 0)){ 
                input.coyoteTime = 0;
                auto& sound = soundManager.GetSound("jump");
                sound.play();

                movement.velocity.y = -kJumpVelocity;
            }

            bool jumpReleased = !jumpDown && jumpWasDown;
            if(jumpReleased && movement.velocity.y < 0){
                movement.velocity.y = 0;
            }

            if(input.wallJumpProtection > 0){
                --input.wallJumpProtection;
            }

            input.lastKeydown = input.keydown;
            
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
