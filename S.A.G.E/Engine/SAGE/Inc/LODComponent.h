#pragma once

#include "Component.h"

namespace SAGE
{
	class MeshFilterComponent;
	class RenderService;

	class LODComponent final : public Component
	{
	public:
		SET_TYPE_ID(ComponentId::LOD)
		MEMORY_POOL_DECLARE

		const char* GetCompName() override { return "LOD Component"; }
		void LoadComponentFromTemplate(const rapidjson::Value& value) override;
		void SaveComponentToTemplate(rapidjson::Value& compObj, rapidjson::MemoryPoolAllocator<rapidjson::CrtAllocator>& allocator) override;

		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void DebugUI() override;
		void OnEnable() override;
		void OnDisable() override;

		void UpdateLOD(const Math::Vector3& cameraPos, float projScaleY, float lodBias);

		// A level is the mesh plus the screen coverage BELOW which it hands over to the next level.
		// For the last level, the value is the cull threshold (0 = never cull).
		struct Level
		{
			std::string meshPath;				// Empty for level 0 (uses the MeshFilter's mesh).
			float transitionHeight = 0.0f;		// Fraction of screen height covered by the bounding sphere.
		};

		void SetLevels(const std::vector<Level>& levels) { mLevels = levels; }
		void SetHysteresis(float hysteresis) { mHysteresis = hysteresis; }
		int GetLevelCount() const { return static_cast<int>(mLevels.size()); }
		int GetActiveLevel() const { return mActiveLevel; } // == GetLevelCount() means culled.

	private:
		void BuildLevels();
		void ResetRenderObject();
		int SelectLevel(float coverage) const;

		RenderService* mRenderService = nullptr;
		MeshFilterComponent* mMeshFilter = nullptr;

		std::vector<Level> mLevels;
		float mHysteresis = 0.1f;	// Must beat a threshold by this fraction before moving back UP in detail (stops popping).

		int mActiveLevel = 0;
		int mForcedLevel = -1;		// Debug: -1 = automatic.
		float mCoverage = 0.0f;		//
	};
}