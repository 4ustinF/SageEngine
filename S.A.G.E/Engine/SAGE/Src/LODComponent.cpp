#include "Precompiled.h"
#include "LODComponent.h"

#include "GameObject.h"
#include "GameWorld.h"
#include "RenderService.h"
#include "MeshFilterComponent.h"

using namespace SAGE;
using namespace SAGE::Math;
using namespace SAGE::Graphics;
namespace rj = rapidjson;

MEMORY_POOL_DEFINE(LODComponent, 500);

void LODComponent::LoadComponentFromTemplate(const rj::Value& value)
{
	if (value.HasMember("Hysteresis"))
	{
		mHysteresis = value["Hysteresis"].GetFloat();
	}

	if (value.HasMember("Levels"))
	{
		mLevels.clear();
		for (const auto& levelValue : value["Levels"].GetArray())
		{
			Level level;
			if (levelValue.HasMember("Mesh"))
			{
				level.meshPath = levelValue["Mesh"].GetString();
			}
			if (levelValue.HasMember("Height"))
			{
				level.transitionHeight = levelValue["Height"].GetFloat();
			}
			mLevels.push_back(level);
		}
	}
}

void LODComponent::SaveComponentToTemplate(rj::Value& compObj, rj::MemoryPoolAllocator<rj::CrtAllocator>& allocator)
{
	SaveNumberToTemplate(compObj, allocator, "Hysteresis", mHysteresis, 0.1f);

	rj::Value levels(rj::kArrayType);
	for (const Level& level : mLevels)
	{
		rj::Value levelObj(rj::kObjectType);
		levelObj.AddMember("Mesh", rj::Value(level.meshPath.c_str(), allocator), allocator);
		levelObj.AddMember("Height", level.transitionHeight, allocator);
		levels.PushBack(levelObj, allocator);
	}
	compObj.AddMember("Levels", levels, allocator);
}

void LODComponent::Initialize()
{
	GameObject& owner = GetOwner();
	GameWorld& world = owner.GetWorld();
	mMeshFilter = owner.GetComponent<MeshFilterComponent>();
	mRenderService = world.GetService<RenderService>();
	ASSERT(mMeshFilter != nullptr, "LODComponent - requires a MeshFilterComponent on the same GameObject");

	if (mLevels.empty())
	{
		mLevels.emplace_back();
	}
	mLevels[0].meshPath.clear(); // Level 0 is always the MeshFilter's mesh.

	BuildLevels();
}

void LODComponent::Terminate()
{
	mMeshFilter = nullptr;
	mRenderService = nullptr;
}

void LODComponent::Update(float deltaTime)
{

}

void LODComponent::DebugUI()
{
	if (ImGui::CollapsingHeader("LOD Component##LODComponent", ImGuiTreeNodeFlags_CollapsingHeader))
	{
		const int levelCount = static_cast<int>(mLevels.size());
		if (mActiveLevel >= levelCount)
		{
			ImGui::Text("Active: Culled");
		}
		else
		{
			ImGui::Text("Active: LOD %i", mActiveLevel);
		}
		ImGui::Text("Coverage: %.4f", mCoverage);

		ImGui::SliderInt("Force Level (-1 = auto)##LODComponent", &mForcedLevel, -1, levelCount - 1);
		ImGui::DragFloat("Hysteresis##LODComponent", &mHysteresis, 0.01f, 0.0f, 0.5f);

		const RenderObject& renderObject = mMeshFilter->GetRenderObject();
		for (int i = 0; i < levelCount; ++i)
		{
			ImGui::PushID(i);

			const uint32_t vertexCount = (i == 0) ? renderObject.meshBuffer.GetVertexCount()
				: renderObject.lodMeshBuffers[i - 1].GetVertexCount();

			const char* label = (i == levelCount - 1) ? "LOD %i  (%u verts)  cull below" : "LOD %i  (%u verts)  switch below";
			ImGui::Text(label, i, vertexCount);
			ImGui::SameLine();
			ImGui::SetNextItemWidth(100.0f);
			ImGui::DragFloat("##Height", &mLevels[i].transitionHeight, 0.005f, 0.0f, 1.0f, "%.3f");

			ImGui::PopID();
		}

		ImGui::TextDisabled("Add / remove levels via the template for now.");
	}
}

void LODComponent::OnEnable()
{
	mRenderService->RegisterLOD(this);
}

void LODComponent::OnDisable()
{
	mRenderService->UnregisterLOD(this);
	ResetRenderObject();
}

void LODComponent::UpdateLOD(const Vector3& cameraPos, float projScaleY, float lodBias)
{
	if (mMeshFilter == nullptr)
	{
		return;
	}

	const int levelCount = static_cast<int>(mLevels.size());

	if (mForcedLevel >= 0)
	{
		mActiveLevel = Min(mForcedLevel, levelCount - 1);
	}
	else
	{
		// Screen coverage of the bounding sphere: radius / (distance * tan(fov / 2)).
		// Using the sphere (magnitude of the half extents) keeps it independent of rotation.
		const OBB bounds = mMeshFilter->GetGlobalBoundingBox();
		const float radius = Sqrt(MagnitudeSqr(bounds.extend));
		const float distance = Max(Sqrt(MagnitudeSqr(bounds.center - cameraPos)), 0.001f);

		mCoverage = (radius * projScaleY / distance) * lodBias;
		mActiveLevel = SelectLevel(mCoverage);
	}

	// When culled, keep pointing at the lowest detail mesh. Main passes skip the object via
	// culledByLod, but shadow passes still draw it so shadows don't vanish.
	const bool culled = mActiveLevel >= levelCount;
	mMeshFilter->GetRenderObject().SetLodLevel(culled ? levelCount - 1 : mActiveLevel, culled);
}

void LODComponent::BuildLevels()
{
	RenderObject& renderObject = mMeshFilter->GetRenderObject();
	renderObject.TerminateLods();

	for (size_t i = 1; i < mLevels.size(); ++i)
	{
		Mesh mesh;
		if (!ModelIO::LoadMesh(mLevels[i].meshPath, mesh))
		{
			// Keep the chain contiguous: drop this level and everything after it.
			printf("LODComponent - failed to load '%s', dropping LOD %zu and below.\n", mLevels[i].meshPath.c_str(), i);
			mLevels.resize(i);
			break;
		}

		renderObject.lodMeshBuffers.emplace_back().Initialize(mesh);
		// 'mesh' (CPU copy) goes out of scope here on purpose: LOD levels only need to live on the GPU.
	}

	mActiveLevel = 0;
	ResetRenderObject();
}

void LODComponent::ResetRenderObject()
{
	if (mMeshFilter != nullptr)
	{
		mMeshFilter->GetRenderObject().SetLodLevel(0, false);
	}
}

int LODComponent::SelectLevel(float coverage) const
{
	const int levelCount = static_cast<int>(mLevels.size());
	int level = mActiveLevel;

	// Drop detail as soon as we fall under the current level's transition height. Running past
	// the last level means "culled".
	while (level < levelCount && coverage < mLevels[level].transitionHeight)
	{
		++level;
	}

	// Gain detail only once we clear the previous level's transition height by the hysteresis
	// margin, so an object sitting on a boundary doesn't flicker between two meshes.
	while (level > 0 && coverage >= mLevels[level - 1].transitionHeight * (1.0f + mHysteresis))
	{
		--level;
	}

	return level;
}