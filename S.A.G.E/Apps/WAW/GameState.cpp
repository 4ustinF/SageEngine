#include "GameState.h"

#include "FlashlightComponent.h"

using namespace SAGE;
using namespace SAGE::Physics;
using namespace SAGE::Graphics;
using namespace SAGE::Math;
using namespace SAGE::Input;

// Notes:
// WAW = ft, SAGE = m // ft * 0.0254 = m
// WAW = Right Handed, SAGE = Left Handed
// -1 * WAW x = SAGE x, WAW y = SAGE z, WAW z = -1 * SAGE y
// {
//     "Name": "static_makin_table_jap_bunker",
//     "PosX": "-192.5000",
//     "PosY": "899.5000",
//     "PosZ": "0.5000",
//     "RotX": "0.0000",
//     "RotY": "0.0000",
//     "RotZ": "-90.0000",
//     "Scale": "1.0000"
// },
// Exported with Y up and z forward
// = 4.8895, 0.0127, -22.8473
// = 0, 90, 0

// {
// "Name": "static_peleliu_shelves_ammo",
// "PosX" : "261.9000",
// "PosY" : "1089.3000",
// "PosZ" : "1.0000",
// "RotX" : "0.0000",
// "RotY" : "0.0000",
// "RotZ" : "-0.3000",
// "Scale" : "1.0000"
// },
// Exported with Y up and z forward
// = -6.65226, 0.0254, -27.66822
// = 0, 0.3, 0

// SAGE x = WAWx * -0.0254f;
// SAGE y = WAWz * 0.0254f;
// SAGE z = WAWy * -0.0254f;

// TODO:
// Set fov to 65

namespace
{
	// Check for custom components
	bool OnMake(const char* componentName, const rapidjson::Value& value, GameObject& gameObject)
	{
		if (strcmp(componentName, "Flashlight Component") == 0)
		{
			FlashlightComponent* flashlightComponent = gameObject.AddComponent<FlashlightComponent>();
			flashlightComponent->LoadComponentFromTemplate(value);
			return true;
		}

		return false;
	}
}

void GameState::Initialize()
{
	mCameraService = mGameWorld.AddService<CameraService>();
	RenderService* renderService = mGameWorld.AddService<RenderService>();
	RBPhysicsService* physicsService = mGameWorld.AddService<RBPhysicsService>();
	mGameWorld.Initialize(2000);
	mGameWorld.SetEditMode(true);

	GameObjectFactory::SetMakeOverride(OnMake);
	mGameWorld.LoadLevel("Assets/Level/nazi_zombie_prototype_level.json");

	mInputSystem = InputSystem::Get();

	// TODO: Move over to level asset.
	renderService->SetSampleFilter(Sampler::Filter::Point);
	renderService->GetDirectionalLight().direction = Math::Normalize(Vector3(0.0f, -1.0f, 0.0f));
	renderService->GetDirectionalLight().ambient = Colors::White;
	renderService->GetDirectionalLight().diffuse = Colors::White;
	renderService->SetShadowFocus(Vector3(9.0f, 0.0f, 0.0f));
	renderService->GetShadowEffect().SetSize(321.0f);

	StandardEffect& standardEffect = renderService->GetStandardEffect();
	standardEffect.UseSpecularMap(true);
	standardEffect.UseBumpMap(false);
	standardEffect.UseNormalMap(true);
	standardEffect.UseShadowMap(false); // true

	mSpriteRenderer = SpriteRenderer::Get();
	auto tm = TextureManager::Get();
	mTempCrosshairTextureID = tm->LoadTexture("crosshair.png");

	PhysicsWorld::Settings settings;
	settings.iterations = 10;
	settings.drag = 0.1f;
	mPhysicsWorld.Initialize(settings);

	SoundEffectManager::Get()->SetMasterVolume(0.03f); // TODO: Just making game sounds quieter for now.
	GraphicsSystem::Get()->SetClearColor(Colors::Pink);

	physicsService->GetPhysicsWorld().SetIsPaused(true);
}

void GameState::Terminate()
{
	mTempCrosshairTextureID = 0;

	mCameraService = nullptr;
	mInputSystem = nullptr;
	mGameWorld.Terminate();
}

void GameState::Update(float deltaTime)
{
	mPhysicsWorld.Update(deltaTime);
	mGameWorld.Update(deltaTime);
}

void GameState::Render()
{
	mGameWorld.Render();
	mSpriteRenderer->Draw(mTempCrosshairTextureID, SpriteParams{ .position = Vector2(640.0f, 360.0f), .scale = Vector2(0.08f, 0.08f) });
}

void GameState::DebugUI()
{
	mPhysicsWorld.DebugDraw();
	mGameWorld.DebugUI();

	//ImGui::Begin("Debug Control", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

	//ImGui::End();
}
