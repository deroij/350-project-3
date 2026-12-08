#pragma once

#include <unordered_map>
#include <string>

#include <SFML/Graphics.hpp>

namespace ECSEngine {

class ShaderManager
{
public:
	ShaderManager() = default;
	~ShaderManager() = default;

	ShaderManager(const ShaderManager &) = delete;
	ShaderManager &operator=(const ShaderManager &) = delete;
	
	void RegisterShader(const std::string &shaderPath, const std::string &shaderName);
	sf::Shader *GetShader(const std::string &shaderName);
private:
	std::unordered_map<std::string, sf::Shader> mShaders;
};

} // namespace ECSEngine