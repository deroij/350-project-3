#pragma once

#include <random>

namespace ECSEngine {

template <typename... Components>
class ScrollingSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScrollingSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...> *engine, SceneView<Components...> *scene) override {
        engine->Ping();
        auto& entityManager = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();

        if (!started) {
            Start();
        }

        for (const auto& entity : entityManager) {
            EntityID id = entity.GetID();

            if (!entityManager.template HasComponent<ScrollingComponent>(id) || !entityManager.template HasComponent<LocationComponent>(id)) {
                continue;
            }

            auto& scrollingComp = entityManager.template GetComponent<ScrollingComponent>(id);
            auto& locComp = entityManager.template GetComponent<LocationComponent>(id);
            auto& spriteComp = entityManager.template GetComponent<SpriteComponent>(id);

            locComp.loc.x -= scrollingComp.scrollSpeed;

            Point2D cameraCenter = windowManager.GetWorldCenter();
            Rect windowBounds = windowManager.GetWindowBounds();
            float worldWidth = windowBounds.width * windowManager.GetWorldScale();

            float cameraLeft = cameraCenter.x - worldWidth / 2.0f;
            float cameraRight = cameraCenter.x + worldWidth / 2.0f;

            if (locComp.loc.x < (cameraLeft * (1.0f - spriteComp.parallax)) - 200) {
                locComp.loc.x = (cameraRight * (1.0f - spriteComp.parallax)) + 600;
                scrollingComp.scrollSpeed = static_cast<float>(dist(rng)) / 10.0f;
                locComp.loc.y = scrollingComp.height + (static_cast<float>(heightDist(rng)));
            }
        }
        return kContinue; 
    }
private:
    bool started = false;
    std::mt19937 rng;
    std::uniform_int_distribution<int> dist;
    std::uniform_int_distribution<int> heightDist;

    void Start() {
        rng = std::mt19937(std::random_device{}());
        dist = std::uniform_int_distribution<int>(20, 35);
        heightDist = std::uniform_int_distribution<int>(-50, 50);

        started = true;
    }    
};

}  // namespace ECSEngine
