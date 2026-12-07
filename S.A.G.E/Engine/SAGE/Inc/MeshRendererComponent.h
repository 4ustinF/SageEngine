#pragma once

#include "Component.h"

namespace SAGE
{
	class RenderService;
	class LODComponent;
	class MeshFilterComponent;
	class TransformComponent;

	class MeshRendererComponent final : public Component
	{
	public:
		SET_TYPE_ID(ComponentId::MeshRenderer)
		MEMORY_POOL_DECLARE

		const char* GetCompName() override { return "Mesh Renderer Component"; }
		void LoadComponentFromTemplate(const rapidjson::Value& value) override;
		void SaveComponentToTemplate(rapidjson::Value& compObj, rapidjson::MemoryPoolAllocator<rapidjson::CrtAllocator>& allocator) override;

		void Initialize() override;
		void Terminate() override;

		void Update(float deltaTime) override;
		void DebugUI() override;

		void OnEnable() override;
		void OnDisable() override;

		void UpdateVisibility(const Graphics::Camera& camera, const Math::Plane* frustumPlanes);

		// Getters
		Graphics::RenderObject& GetRenderObject();
		bool GetShouldBloom() const { return mAllowBloom; }
		bool GetIsTransparent() const { return mIsTransparent; }
		bool GetIsVisible() const { return mIsVisible; }
		bool GetCanCastShadows() const;
		const Math::OBB GetGlobalBoundingBox() const;

		// Setters
		void SetDiffuseMapFileName(const char* fileName);				
		void SetSpecularMapFileName(const char* fileName) { mMaterialData.specularMapName = fileName; } // TODO:
		void SetBumpMapFileName(const char* fileName) { mMaterialData.bumpMapName = fileName; } // TODO:
		void SetNormalMapFileName(const char* fileName) { mMaterialData.normalMapName = fileName; } // TODO:
		void SetTilingSize(float xTilingSize, float yTilingSize);
		void SetTilingSize(const Math::Vector2& tilingSize);
		void SetTilingOffset(float xTilingOffset, float yTilingOffset);
		void SetTilingOffset(const Math::Vector2& tilingOffset);
		void SetTileToScale(bool tileToXScale = false, bool tileToYScale = false, bool tileToZScale = false);
		void SetTileToXScale(bool tileToXScale);
		void SetTileToYScale(bool tileToYScale);
		void SetTileToZScale(bool tileToZScale);
		void SetCanCastShadows(bool canCastShadows);
		void SetIsTransparent(bool isTransparent);

	private:
		RenderService* mRenderService = nullptr;
		LODComponent* mLODComponent = nullptr;
		MeshFilterComponent* mMeshFilter = nullptr;
		TransformComponent* mTransformComponent = nullptr;
		Graphics::TextureManager* mTextureManager = nullptr;

		void TextureDebugUI(const char* mapName, Graphics::TextureId& textureId, std::string& filePath);
		void MaterialDebugUI();
		void MaterialDataDebugUI(const char* label, Graphics::Color& renderObjectColor, Graphics::Color& materialDataColor);
		const float mMaxPreviewSize = 64.0f;
		const std::string mMissingDiffuseMapFileName = "missing.png";
		Graphics::TextureId mMissingTextureID;

		void UpdateScaleSizeDelegateHandle();
		void OnScaleSizeChanged(const Math::Vector3& scale);
		Core::Delegate::FDelegateHandle ScaleChangedHandle;

		Math::Vector2 mTilingSize = Math::Vector2::One;
		Math::Vector2 mTilingOffset = Math::Vector2::Zero;
		bool mTileToXScale = false;
		bool mTileToYScale = false;
		bool mTileToZScale = false;

		void LoadMaterial(std::filesystem::path filePath); // TODO: Make the material an object so if we change it in one place it updates everywhere else.
		void LoadTextures();
		Graphics::Model::MaterialData mMaterialData; // TODO tidy up in here.
		std::string mMaterialFilePath = "";
		bool mIsBasic = false;
		bool mAllowBloom = false;
		bool mIsTransparent = false; // TODO: Make it so when we update this value it updates the render service buckets.
		bool mIsVisible = false;
	};
}