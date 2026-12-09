#include "Precompiled.h"
#include "RenderObject.h"

using namespace SAGE;
using namespace SAGE::Graphics;

void RenderObject::Terminate()
{
	diffuseMapId = 0;
	specularMapId = 0;
	bumpMapId = 0;
	normalMapId = 0;

	meshBuffers[0].Terminate();
	TerminateLods();
	meshBuffers.clear();
}

void RenderObject::DebugUI()
{
	ImGui::DragFloat3("Position##RenderObject", &transform.position.x, 0.1f);
	ImGui::DragFloat4("Rotation##RenderObject", &transform.rotation.w, 0.1f);
	ImGui::DragFloat3("Scale##RenderObject", &transform.scale.x, 0.1f);
	ImGui::ColorEdit4("Ambient##RenderObject", &material.ambient.r);
	ImGui::ColorEdit4("Diffuse##RenderObject", &material.diffuse.r);
	ImGui::ColorEdit4("Specular##RenderObject", &material.specular.r);
	ImGui::ColorEdit4("Emissive##RenderObject", &material.emissive.r);
	ImGui::DragFloat("Power##RenderObject", &material.power, 1.0f, 1.0f, 100.0f);
	ImGui::Checkbox("Can Cast Shadows##RenderObject", &canCastShadows);
}

const MeshBuffer& RenderObject::GetActiveMeshBuffer() const
{
	return meshBuffers[activeLod];
}

const std::vector<MeshBuffer>& RenderObject::GetMeshBuffers() const
{
	return meshBuffers;
}

MeshBuffer& RenderObject::GetBaseMeshBuffer()
{
	return meshBuffers[0];
}

const MeshBuffer& RenderObject::GetBaseMeshBuffer() const
{
	return meshBuffers[0];
}

void RenderObject::AddLodLevel(Mesh& mesh)
{
	meshBuffers.emplace_back().Initialize(std::move(mesh));
}

void RenderObject::SetLodLevel(uint32_t level, bool culled)
{
	activeLod = level; 
	culledByLod = culled; 
}

void RenderObject::TerminateLods()
{
	const size_t meshBuffersSize = meshBuffers.size();
	if (meshBuffersSize > 1)
	{
		for (size_t i = 1; i < meshBuffersSize; ++i)
		{
			meshBuffers[i].Terminate();
		}

		meshBuffers.erase(meshBuffers.begin() + 1, meshBuffers.end());
	}

	activeLod = 0;
	culledByLod = false;
}

RenderGroup SAGE::Graphics::CreateRenderGroup(const Model& model, const IAnimator* animator)
{
	RenderGroup renderGroup;
	renderGroup.reserve(model.meshData.size());
	auto tm = TextureManager::Get();

	auto TryLoadTexture = [tm](auto& texture, const auto& textureName)
	{
		if (!textureName.empty()) {
			texture = tm->LoadTexture(textureName);
		}
	};

	for (auto& meshData : model.meshData)
	{
		auto& renderObject = renderGroup.emplace_back();

		auto& materialData = model.materialData[meshData.materialIndex];
		renderObject.material = materialData.material;

		TryLoadTexture(renderObject.diffuseMapId, materialData.diffuseMapName);
		TryLoadTexture(renderObject.specularMapId, materialData.specularMapName);
		TryLoadTexture(renderObject.bumpMapId, materialData.bumpMapName);
		TryLoadTexture(renderObject.normalMapId, materialData.normalMapName);

		renderObject.skeleton = model.skeleton.get();
		renderObject.animator = animator;

		renderObject.GetBaseMeshBuffer().Initialize(meshData.mesh);
	}
	return renderGroup;
}

void SAGE::Graphics::CleanUpRenderGroup(RenderGroup& renderGroup)
{
	for (auto& renderObject : renderGroup)
	{
		renderObject.Terminate();
	}
}