#include "SAGE/Inc/Precompiled.h"
#include "FlashlightComponent.h"

#include "SAGE/Inc/GameWorld.h"
#include "SAGE/Inc/GameObject.h"
#include "SAGE/Inc/CameraService.h"
#include "SAGE/Inc/SpotlightComponent.h"
#include "SAGE/Inc/TransformComponent.h"

using namespace SAGE;
using namespace SAGE::Math;
using namespace SAGE::Input;
using namespace SAGE::Graphics;
namespace rj = rapidjson;

MEMORY_POOL_DEFINE(FlashlightComponent, 1);

void FlashlightComponent::Initialize()
{
	GameObject& owner = GetOwner();
	GameWorld& world = owner.GetWorld();

	mCameraService = world.GetService<CameraService>();
	mTransformComponent = owner.GetComponent<TransformComponent>();
	mSpotlightComponent = owner.GetComponent<SpotlightComponent>();

	mInputSystem = Input::InputSystem::Get();

	mBaseAmbientColor = mSpotlightComponent->GetAmbientColor();
	mBaseDiffuseColor = mSpotlightComponent->GetDiffuseColor();
	mBaseSpecularColor = mSpotlightComponent->GetSpecularColor();
}

void FlashlightComponent::Terminate()
{
	mSpotlightComponent = nullptr;
	mCameraService = nullptr;
	mInputSystem = nullptr;
}

void FlashlightComponent::Update(float deltaTime)
{
	if (mInputSystem->IsKeyPressed(KeyCode::F))
	{
		ToggleFlashlight();
	}

	if (mIsFlashlightOn)
	{
		Camera& camera = mCameraService->GetCamera();
		mTransformComponent->SetPosition(camera.GetPosition());
		mTransformComponent->SetRotation(camera.GetOrientation());
		mSpotlightComponent->Invalidate();
	}
}

void FlashlightComponent::DebugUI()
{
	if (ImGui::CollapsingHeader("Flashlight Component##FlashlightComponent", ImGuiTreeNodeFlags_CollapsingHeader))
	{
		if (ImGui::Button("Toggle Light##FlashlightComponent")) { ToggleFlashlight(); }
		if (ImGui::Button("Turn On##FlashlightComponent")) { TurnOnFlashlight(); }
		if (ImGui::Button("Turn Off##FlashlightComponent")) { TurnOffFlashlight(); }
	}
}

void FlashlightComponent::ToggleFlashlight()
{
	mIsFlashlightOn ? TurnOffFlashlight() : TurnOnFlashlight();
}

void FlashlightComponent::TurnOnFlashlight()
{
	mIsFlashlightOn = true;
	mSpotlightComponent->SetAmbientColor(mBaseAmbientColor);
	mSpotlightComponent->SetDiffuseColor(mBaseDiffuseColor);
	mSpotlightComponent->SetSpecularColor(mBaseSpecularColor);
}

void FlashlightComponent::TurnOffFlashlight()
{
	mIsFlashlightOn = false;
	mSpotlightComponent->SetAmbientColor(Colors::Black);
	mSpotlightComponent->SetDiffuseColor(Colors::Black);
	mSpotlightComponent->SetSpecularColor(Colors::Black);
}
