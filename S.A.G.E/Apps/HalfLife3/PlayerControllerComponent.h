#pragma once

#include "TypeIds.h"

class SAGE::Graphics::Camera;
class SAGE::Input::InputSystem;
class SAGE::CameraService;
class SAGE::CapsuleColliderComponent;
class FlashlightComponent;
class PlayerWeaponComponent;

class PlayerControllerComponent final : public SAGE::Component
{
public:
	SET_TYPE_ID(ComponentId::PlayerController);
	MEMORY_POOL_DECLARE;

	const char* GetCompName() override { return "Player Controller Component"; }
	void LoadComponentFromTemplate(const rapidjson::Value& value) override;
	void SaveComponentToTemplate(rapidjson::Value& compObj, rapidjson::MemoryPoolAllocator<rapidjson::CrtAllocator>& allocator) override;

	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void OnQueueUpdate(float deltaTime) override;
	void DebugUI() override;

	const SAGE::Graphics::Camera& GetCamera() const;

	bool GetFPSMode() const { return mIsInFPSMode; }
	void SetFPSMode(bool fpsMode) { mIsInFPSMode = fpsMode; }

private:
	SAGE::CameraService* mCameraService = nullptr;
	SAGE::RBPhysicsService* mRBPhysicsService = nullptr;
	SAGE::Input::InputSystem* mInputSystem = nullptr;
	SAGE::CapsuleColliderComponent* mCapsuleColliderComponent = nullptr;
	FlashlightComponent* mFlashlightComponent = nullptr;

	void IsGroundedCheck();
	void CheckForFlashlightInput();
	void CheckForPlayerCrouchingInput(float deltaTime);
	void CheckForPlayerMovementInput(SAGE::Graphics::Camera& camera, float deltaTime);
	void CheckForPlayerGameplayInput();
	void UpdateCameraPosition(SAGE::Graphics::Camera& camera);
	void UpdateArmsPosition(const SAGE::Graphics::Camera& camera);

	float GetMovementSpeed(float deltaTime) const;

	SAGE::Math::Vector2 mGroundSpeed = SAGE::Math::Vector2(50.0f, 100.0f);
	SAGE::Math::Vector2 mAirSpeed = SAGE::Math::Vector2(5.0f, 10.0f);
	float mJumpForce = 500.0f;
	bool mIsGrounded = true;
	SAGE::Math::Vector3 mGroundNormal = SAGE::Math::Vector3::YAxis;

	// Crouch
	bool mIsCrouching = false;
	float mCrouchElapsedTime = 0.0f;
	float mTimeToCrouch = 0.05f;
	float mCrouchAmount = 0.0f;
	float mCrouchHeight = 0.91f;
	float mStandHeight = 1.626f;

	// Weapons
	void SwapWeapons(int mNewIndex);
	PlayerWeaponComponent* mActiveWeapon = nullptr;
	std::vector<PlayerWeaponComponent*> mWeapons;
	int mActiveWeaponIndex = 0;

	// Debug
	bool mCanMove = true;
	bool mIsInFPSMode = false;
	SAGE::Math::Vector3 mCameraOffset = SAGE::Math::Vector3(0.0f, -0.1f, 0.0f);
};