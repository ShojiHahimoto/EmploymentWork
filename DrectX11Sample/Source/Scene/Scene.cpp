#include "Scene/Scene.h"

void Scene::DescribeLoad([[maybe_unused]] SceneLoadRequest &request) const
{
}

std::shared_ptr<const CharacterData> Scene::FindSceneCharacter(const std::string &folder) const
{
	const auto character = sceneCharacters.find(folder);
	return character == sceneCharacters.end() ? nullptr : character->second;
}

const ModelResource *Scene::FindSceneModel(const std::string &key) const
{
	const auto model = sceneModels.find(key);
	return model == sceneModels.end() ? nullptr : model->second.get();
}

ID3D11ShaderResourceView *Scene::FindSceneTexture(const std::string &path) const
{
	const auto texture = sceneTextures.find(path);
	return texture == sceneTextures.end() ? nullptr : texture->second.Get();
}
