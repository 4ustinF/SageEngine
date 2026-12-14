#pragma once

#include "TypeIds.h"

class FlashlightComponent final : public SAGE::Component
{
public:
	SET_TYPE_ID(ComponentId::Flashlight);
	MEMORY_POOL_DECLARE;

	const char* GetCompName() override { return "Flashlight Component"; }

	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void DebugUI() override;

	void ToggleFlashlight();
	void TurnOnFlashlight();
	void TurnOffFlashlight();

private:
	void PlayToggleSound();

	SAGE::Input::InputSystem* mInputSystem = nullptr;
	SAGE::CameraService* mCameraService = nullptr;
	SAGE::SpotlightComponent* mSpotlightComponent = nullptr;
	SAGE::TransformComponent* mTransformComponent = nullptr;
	bool mIsFlashlightOn = false;

	SAGE::Graphics::Color mBaseAmbientColor = SAGE::Graphics::Colors::Black;
	SAGE::Graphics::Color mBaseDiffuseColor = SAGE::Graphics::Colors::Black;
	SAGE::Graphics::Color mBaseSpecularColor = SAGE::Graphics::Colors::Black;
};