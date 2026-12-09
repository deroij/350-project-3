#pragma once

#include <vector>
#include <unordered_map>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class SceneView;

template <typename... Components>
class ECSScene;

template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;

    virtual void RunScene(std::string name) = 0;
    virtual void Ping() = 0;
};

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    WindowManager& GetWindowManager() override { return mWindowManager; }

    std::shared_ptr<SceneView<Components...>> GetScene()
	{
		return mScenes.back();
	}
	std::shared_ptr<SceneView<Components...>> MakeScene()
	{
		auto ptr = new ECSScene<Components...>(mWindowManager);
		return std::shared_ptr<ECSScene<Components...>>(ptr);
	}
	void AddScene(std::shared_ptr<SceneView<Components...>> scene)
	{
		mScenes.push_back(scene);
	}
	void PopScene()
	{
		mScenes.pop_back();
	}

    void LoadScene(std::string name, std::shared_ptr<SceneView<Components...>> scene)
    {
        mPopScenes[name] = scene;
    }
    void RunScene(std::string name) override
    {
        std::shared_ptr<SceneView<Components...>> sceneToLoad = mPopScenes[name];
        AddScene(sceneToLoad);
    }

    void Ping() override {}

private:
    bool ProcessEvents();
    void DebugDraw();

    std::unordered_map<std::string, std::shared_ptr<SceneView<Components...>>> mPopScenes;

    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;

    // For debugging - pause and step the engine
    bool running, step;
    int debug;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    while (mWindowManager.GetWindow()->isOpen()) {
        if (!mNewScenes.empty()) {
            for (auto& newScene : mNewScenes) {
                mScenes.push_back(newScene);
            }
            mNewScenes.clear();
        }
        if (mScenes.empty()) {
            break;
        }
        ProcessEvents();
        auto scene = mScenes.back();
        if (scene->DoOneFrame(this) == kSceneDone) {
            PopScene();
        }
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {

    auto setKey = [this](int key, bool down){
        if(key < 0 || key >= static_cast<int>(sf::Keyboard::ScancodeCount)){
            return;
        }

        auto scene = GetScene();

        auto& mEntityManager = scene->GetEntityManager();

        for(const auto& entity : mEntityManager){
            EntityID id = entity.GetID();
            if(mEntityManager.template HasComponent<InputComponent>(id)){
                mEntityManager.template GetComponent<InputComponent>(id).keydown[key] = down;
            }
        }
    };

    while (const std::optional event = mWindowManager.GetWindow()->pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            mWindowManager.GetWindow()->close();
            return true;
        }
        else if (event->is<sf::Event::Resized>())
        {
            return true;
        }
        else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) // Just temp key press handler
        {
            setKey(static_cast<int>(keyPressed->scancode), true);
            return true;
        } else if(const auto* keyReleased = event->getIf<sf::Event::KeyReleased>()){
            setKey(static_cast<int>(keyReleased->scancode), false);
            return true;
        }
    }
    return false;
}

template <typename... Components>
void ECSEngine<Components...>::DebugDraw() {}

}  // namespace ECSEngine
