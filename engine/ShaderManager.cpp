#include "ShaderManager.h"

#include <stdexcept>

namespace ECSEngine{

    void ShaderManager::RegisterShader(const std::string &shaderPath, const std::string &shaderName){
        if(mShaders.find(shaderName) != mShaders.end()){
            return;
        }

        auto it = mShaders.try_emplace(shaderName).first;
        if(!it->second.loadFromFile(shaderPath, sf::Shader::Type::Fragment)){
            mShaders.erase(it);
            throw std::runtime_error("Failed to load shader: " + shaderPath);
        }
    }

    sf::Shader *ShaderManager::GetShader(const std::string &shaderName){
        auto it = mShaders.find(shaderName);
        if(it == mShaders.end()){
            return nullptr;
        }
        return &it->second;
    }
}