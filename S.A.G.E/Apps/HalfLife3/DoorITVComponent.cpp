#include "SAGE/Inc/Precompiled.h"
#include "DoorITVComponent.h"

#include "SAGE/Inc/GameWorld.h"
#include "SAGE/Inc/GameObject.h"
//#include "SAGE/Inc/CameraService.h"
//#include "SAGE/Inc/RBPhysicsService.h"
#include "SAGE/Inc/TransformComponent.h"
//#include "PlayerControllerComponent.h"

using namespace SAGE;
using namespace SAGE::Math;
using namespace SAGE::Graphics;
using namespace SAGE::RBPhysics;
namespace rj = rapidjson;

MEMORY_POOL_DEFINE(DoorITVComponent, 50);

void DoorITVComponent::Initialize()
{
	InteractTriggerVolumeComponent::Initialize();

	mSoundEffectManager = SoundEffectManager::Get();
	mOnLockedDoorInteractedSoundID = mSoundEffectManager->Load("buttons/button2.wav");

	GameObject& ownerObj = GetOwner();
	mTransformComp = ownerObj.GetComponent<TransformComponent>();

	mDoorGameObj = ownerObj.FindChildByName("Door");
	mDoorTransformComp = mDoorGameObj->GetComponent<TransformComponent>();
}

void DoorITVComponent::Terminate()
{
	mOnLockedDoorInteractedSoundID = 0;

	mDoorTransformComp = nullptr;
	mTransformComp = nullptr;
	mDoorGameObj = nullptr;
	mSoundEffectManager = nullptr;

	InteractTriggerVolumeComponent::Terminate();
}

void DoorITVComponent::OnQueueUpdate(float deltaTime)
{
	mElpasedTime += deltaTime;
	const float percent = Clamp(mElpasedTime / mAnimationTime, 0.0f, 1.0f);
	Vector3 locPos = mDoorTransformComp->GetLocalPosition();
	locPos.z = mIsOpening ? Lerp(0.0f, mDoorEndPos, percent) : locPos.z = Lerp(mDoorEndPos, 0.0f, percent);
	mDoorTransformComp->SetLocalPosition(locPos);

	if (mElpasedTime < mAnimationTime)
	{
		EnqueueUpdate();
		return;
	}

	if (mIsOpening)
	{
		mDoorGameObj->SetActive(false);
	}

	mIsAnimating = false;
}

void DoorITVComponent::DebugUI()
{
	if (ImGui::CollapsingHeader("Door ITV Component##DoorITVComponent", ImGuiTreeNodeFlags_CollapsingHeader))
	{
		ImGui::Checkbox("Door Locked##DoorITVComponent", &mIsDoorLocked);
		ImGui::DragFloat("Pitch##DoorITVComponent", &mPitch, 0.1f, -1.0f, 1.0f);

		//ImGui::DragFloat("Min Dot Threshold##DoorITVComponent", &mMinDotThreshold, 0.1f, 0.0f, 3.0f);
	}
}

void DoorITVComponent::OnInteract()
{
	if (mIsAnimating)
	{
		return;
	}

	//// Check if we are not facing the door.
	//if (const PlayerControllerComponent* playerController = collider->GetOwner().GetComponent<PlayerControllerComponent>())
	//{
	//	//const Camera& camera = playerController->GetCamera();

	//	//Vector3 doorPos = mTransformComp->GetPosition();
	//	//doorPos.y = 0.0f;

	//	//Vector3 camPos = camera.GetPosition();
	//	//camPos.y = 0.0f;

	//	//const Vector3 toDoor = Normalize(doorPos - camPos);
	//	//const float dot = Dot(Normalize(camera.GetDirectionWithoutPitch()), toDoor);

	//	//if (dot < mMinDotThreshold)
	//	//{
	//	//	return;
	//	//}
	//}

	if (mIsDoorLocked)
	{
		mSoundEffectManager->PlayOneShotWithPitchOffset(mOnLockedDoorInteractedSoundID, 1.0f, mPitch);
		return;
	}

	mIsOpening = !mIsOpening;
	mElpasedTime = 0.0f;
	mIsAnimating = true;
	if (!mIsOpening)
	{
		mDoorGameObj->SetActive(true);
	}

	EnqueueUpdate();
}
