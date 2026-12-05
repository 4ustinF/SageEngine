#pragma once

#include "MeshTypes.h"

namespace SAGE::Graphics
{
	struct Model;

	namespace ModelIO
	{
		void SaveMeshes(std::filesystem::path filePath, const Model& model);
		bool LoadMesh(const std::string& filePath, Mesh& mesh);
		void SaveModel(std::filesystem::path filePath, const Model& model);
		void LoadModel(std::filesystem::path filePath, Model& model);

		void SaveMaterial(std::filesystem::path filePath, const Model& model);
		void LoadMaterial(std::filesystem::path filePath, Model& model);

		void SaveSkeleton(std::filesystem::path filePath, const Model& model);
		void LoadSkeleton(std::filesystem::path filePath, Model& model);

		void SaveAnimationSet(std::filesystem::path filePath, const Model& model);
		void LoadAnimationSet(std::filesystem::path filePath, Model& model);
	}
}