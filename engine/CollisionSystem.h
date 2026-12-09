#pragma once

#include "Entity.h"
#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "ScoreComponent.h"
#include "InputComponent.h"
#include "InventoryComponent.h"

namespace ECSEngine {

template <typename... Components>
class CollisionSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override {
        auto& entityManager = scene->GetEntityManager();
        auto& soundManager = engine->GetSoundManager();

        int score = 0;

        for (const auto& entity : entityManager) {
            EntityID id = entity.GetID();

            if (!entityManager.template HasComponent<LocationComponent>(id) ||
                !entityManager.template HasComponent<CollisionComponent>(id)) {
                continue;
            }

            auto& locComp = entityManager.template GetComponent<LocationComponent>(id);
            auto& collisionComp = entityManager.template GetComponent<CollisionComponent>(id);

            collisionComp.collisionBox.topLeft.x = locComp.loc.x;
            collisionComp.collisionBox.topLeft.y = locComp.loc.y;

            if (collisionComp.staticEntity || !entityManager.template HasComponent<MovementComponent>(id)) {
                continue;
            }

            collisionComp.onGround = false;
            collisionComp.onRightWall = false;
            collisionComp.onLeftWall = false;
            collisionComp.onCeiling = false;

            for (const auto& otherEntity : entityManager) {
                EntityID otherId = otherEntity.GetID();

                if (id == otherId) {
                    continue;
                }

                if (!entityManager.template HasComponent<LocationComponent>(otherId) ||
                    !entityManager.template HasComponent<CollisionComponent>(otherId)) {
                    continue;
                }

                auto& otherCollisionComp = entityManager.template GetComponent<CollisionComponent>(otherId);

                auto& prevCollisionBox = collisionComp.previousCollisionBox;
                auto& collisionBox = collisionComp.collisionBox;
                auto& otherCollisionBox = otherCollisionComp.collisionBox;

                bool isPlayer = entityManager.template HasComponent<InputComponent>(id);

                if (otherCollisionComp.staticEntity) {
                    if (CheckCollision(collisionBox, otherCollisionBox)) {
                        if (isPlayer && otherCollisionComp.doesDamage) {
                            auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                            auto& respawn = entityManager.template GetComponent<RespawnComponent>(id);
                            locComp.loc = respawn.loc;
                            collisionComp.collisionBox.topLeft.x = locComp.loc.x;
                            collisionComp.collisionBox.topLeft.y = locComp.loc.y;
                            movement.velocity = Point2D(0,0);
                            continue;
                        }

                        bool wasAbove = prevCollisionBox.topLeft.y + prevCollisionBox.height <= otherCollisionBox.topLeft.y;
                        bool wasBelow = prevCollisionBox.topLeft.y >= otherCollisionBox.topLeft.y + otherCollisionBox.height;
                        bool wasLeft = prevCollisionBox.topLeft.x + prevCollisionBox.width <= otherCollisionBox.topLeft.x;
                        bool wasRight = prevCollisionBox.topLeft.x >= otherCollisionBox.topLeft.x + otherCollisionBox.width;

                        float overlapX = std::min(collisionBox.topLeft.x + collisionBox.width,
                             otherCollisionBox.topLeft.x + otherCollisionBox.width) 
                        - std::max(collisionBox.topLeft.x, otherCollisionBox.topLeft.x);

                        float overlapY = std::min(collisionBox.topLeft.y + collisionBox.height,
                             otherCollisionBox.topLeft.y + otherCollisionBox.height) 
                        - std::max(collisionBox.topLeft.y, otherCollisionBox.topLeft.y);

                        if (overlapX < overlapY) {
                            if (wasLeft || (!wasRight && collisionBox.topLeft.x < otherCollisionBox.topLeft.x)) {
                                locComp.loc.x -= overlapX;
                                collisionComp.onRightWall = true;
                                if (!isPlayer && entityManager.template HasComponent<MovementComponent>(id)) {
                                    auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                                    movement.velocity.x = movement.velocity.x * -0.5f;  // Bounce off the wall
                                } else if (isPlayer) {
                                    if (!collisionComp.wasOnWall){
                                        auto& sound = soundManager.GetSound("slide");
                                        sound.play();
                                    }
                                }
                            } else {
                                locComp.loc.x += overlapX;
                                collisionComp.onLeftWall = true;
                                if (!isPlayer && entityManager.template HasComponent<MovementComponent>(id)) {
                                    auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                                    movement.velocity.x = movement.velocity.x * -0.5f;  // Bounce off the wall
                                } else if (isPlayer) {
                                    if (!collisionComp.wasOnWall){
                                        auto& sound = soundManager.GetSound("slide");
                                        sound.play();
                                    }
                                }
                            }
                        } else {
                            if (wasAbove || (!wasBelow && collisionBox.topLeft.y < otherCollisionBox.topLeft.y)) {
                                locComp.loc.y -= overlapY;
                                collisionComp.onGround = true;
                                if (!isPlayer && entityManager.template HasComponent<MovementComponent>(id)){
                                    auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                                    if (movement.velocity.y > 0.01f) {
                                        movement.velocity.y = movement.velocity.y * -0.3f; // Bounce off the ground
                                    }
                                    else {
                                        movement.velocity.y = 0.0f; // Stop the downward movement
                                    }
                                } else {
                                    if (!collisionComp.wasOnGround){
                                        auto& sound = soundManager.GetSound("land");
                                        sound.play();
                                    }
                                }
                            } else {
                                locComp.loc.y += overlapY;
                                collisionComp.onCeiling = true;
                                if (!isPlayer && entityManager.template HasComponent<MovementComponent>(id)) {
                                    auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                                    movement.velocity.y = movement.velocity.y * -0.5f;  // Bounce off the ceiling
                                }
                            }
                        }
                        collisionBox.topLeft.x = locComp.loc.x;
                        collisionBox.topLeft.y = locComp.loc.y;
                    }
                }
                else { 
                    if (CheckCollision(collisionBox, otherCollisionBox)) {
                        if (isPlayer) {
                            if (otherCollisionComp.isGem) {
                                auto& inventory = entityManager.template GetComponent<InventoryComponent>(id);
                                if (locComp.loc.x < 500.0f) {
                                    inventory.orangeGem = true; // Collect orange gem
                                    engine->RunScene("WallJump");
                                } else if (locComp.loc.x > 9000.0f) {
                                    return kExit;
                                } else {
                                    inventory.blueGem = true; // Collect blue gem
                                    engine->RunScene("Dash");
                                }
                                otherCollisionComp.isGem = false;
                                otherCollisionComp.isFlag = true;
                            } else if (otherCollisionComp.isFlag) {
                                auto& respawn = entityManager.template GetComponent<RespawnComponent>(id);
                                auto& otherLocComp = entityManager.template GetComponent<LocationComponent>(otherId);
                                respawn.loc = otherLocComp.loc; 
                            } else {
                                entityManager.RemoveEntity(otherId);
                                score += 11;

                                auto& sound = soundManager.GetSound("coin");
                                sound.play();
                            }
                        }
                        else if (entityManager.template HasComponent<InputComponent>(otherId)) {
                            if (collisionComp.isGem) {
                                auto& inventory = entityManager.template GetComponent<InventoryComponent>(otherId);
                                auto& otherLocComp = entityManager.template GetComponent<LocationComponent>(otherId);
                                if (otherLocComp.loc.x < 500.0f) {
                                    inventory.orangeGem = true; // Collect orange gem
                                    engine->RunScene("WallJump");
                                } else if (otherLocComp.loc.x > 9000.0f) {
                                    return kExit;
                                } else {
                                    inventory.blueGem = true; // Collect blue gem
                                    engine->RunScene("Dash");
                                }
                                collisionComp.isGem = false;
                                collisionComp.isFlag = true;
                            } else if (collisionComp.isFlag) {
                                auto& respawn = entityManager.template GetComponent<RespawnComponent>(otherId);
                                respawn.loc = locComp.loc;
                            } else {
                                entityManager.RemoveEntity(id);
                                score += 11;

                                auto& sound = soundManager.GetSound("coin");
                                sound.play();
                            }
                            break;
                        }
                        else {
                            auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                            auto& otherMovement = entityManager.template GetComponent<MovementComponent>(otherId);
                            auto& otherLocComp = entityManager.template GetComponent<LocationComponent>(otherId);

                            float overlapX = std::min(
                                collisionBox.topLeft.x + collisionBox.width,
                                otherCollisionBox.topLeft.x + otherCollisionBox.width
                            ) - std::max(
                                collisionBox.topLeft.x,
                                otherCollisionBox.topLeft.x
                            );

                            float overlapY = std::min(
                                collisionBox.topLeft.y + collisionBox.height,
                                otherCollisionBox.topLeft.y + otherCollisionBox.height
                            ) - std::max(
                                collisionBox.topLeft.y,
                                otherCollisionBox.topLeft.y
                            );

                            if (overlapX > 0 && overlapY > 0) {
                                if (overlapX < overlapY) {
                                    float direction = collisionBox.topLeft.x < otherCollisionBox.topLeft.x ? -1.0f : 1.0f;

                                    float separation = overlapX * 0.5f;

                                    locComp.loc.x += direction * separation;
                                    otherLocComp.loc.x -= direction * separation;

                                    float relativeVelocity = movement.velocity.x - otherMovement.velocity.x;

                                    if (relativeVelocity * direction < 0) {
                                        float velocityA = movement.velocity.x;
                                        float velocityB = otherMovement.velocity.x;

                                        movement.velocity.x = velocityB * 0.9f;
                                        otherMovement.velocity.x = velocityA * 0.9f;
                                    }
                                }
                                else {
                                    float direction = collisionBox.topLeft.y < otherCollisionBox.topLeft.y ? -1.0f : 1.0f;

                                    float separation = overlapY * 0.5f;

                                    locComp.loc.y += direction * separation;
                                    otherLocComp.loc.y -= direction * separation;

                                    float relativeVelocity = movement.velocity.y - otherMovement.velocity.y;

                                    if (relativeVelocity * direction < 0) {
                                        float velocityA = movement.velocity.y;
                                        float velocityB = otherMovement.velocity.y;

                                        movement.velocity.y = velocityB * 0.9f;
                                        otherMovement.velocity.y = velocityA * 0.9f;
                                    }
                                }
                            }

                            collisionBox.topLeft.x = locComp.loc.x;
                            collisionBox.topLeft.y = locComp.loc.y;

                            otherCollisionBox.topLeft.x = otherLocComp.loc.x;
                            otherCollisionBox.topLeft.y = otherLocComp.loc.y;
                        }
                    }
                }
            }
        }

        for (const auto& entity : entityManager) {
            EntityID id = entity.GetID();

            if (!entityManager.template HasComponent<ScoreComponent>(id)){
                continue;
            }

            auto& scoreComp = entityManager.template GetComponent<ScoreComponent>(id);
            scoreComp.score += score;
        }

        return kContinue;
    }
    private:
        bool CheckCollision(const Rect& a, const Rect& b) {
            return (a.topLeft.x < b.topLeft.x + b.width &&
                    a.topLeft.x + a.width > b.topLeft.x &&
                    a.topLeft.y < b.topLeft.y + b.height &&
                    a.topLeft.y + a.height > b.topLeft.y);
        }
};

}  // namespace ECSEngine
