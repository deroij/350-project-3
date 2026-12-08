#pragma once

#include "EntityManager.h"
#include "SystemManager.h"
#include "ShaderManager.h" 
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class EngineView;

enum tSceneReturn {
	kSceneContinue, kSceneDone
};

template <typename... Components>
class SceneView {
public:
    virtual void SetName(const std::string& name) = 0;
    virtual const std::string& GetName() const = 0;
	virtual EntityManager<Components...> &GetEntityManager() = 0;
	virtual WindowManager &GetWindowManager() = 0;
	virtual SystemManager<Components...> &GetSystemManager() = 0;
	virtual ShaderManager &GetShaderManager() = 0;
	virtual tSceneReturn DoOneFrame(EngineView<Components...> *engine) = 0;
};

template <typename... Components>
class ECSScene : public SceneView<Components...>
{
public:
    void SetName(const std::string& name) override
    {
        mName = name;
    }
    const std::string& GetName() const override
    {
        return mName;
    }

	EntityManager<Components...> &GetEntityManager() override
	{
		return mEntityManager;
	}
	WindowManager &GetWindowManager() override
	{
		return mWindowManager;
	}
	SystemManager<Components...> &GetSystemManager() override
	{
		return mSystemManager;
	}
	ShaderManager &GetShaderManager() override
	{
		return mShaderManager;
	}
	[[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...> *engine) override
	{
		if (mSystemManager.Run(engine, this) == true)
			return kSceneDone;
		return kSceneContinue;
	}
private:
    std::string mName;

	template <typename... T>
	friend class ECSEngine;
	ECSScene(WindowManager &windowManager)
    : mWindowManager(windowManager)
    {}
	EntityManager<Components...> mEntityManager;
	SystemManager<Components...> mSystemManager;
	ShaderManager mShaderManager;  
	WindowManager& mWindowManager;
};

} // namespace ECSEngine