#include "SAGE/Inc/Precompiled.h"
#include "HoldInteractTriggerVolumeComponent.h"

using namespace SAGE;
using namespace SAGE::Input;
using namespace SAGE::RBPhysics;
namespace rj = rapidjson;

void HoldInteractTriggerVolumeComponent::Initialize()
{
	mInputSystem = InputSystem::Get();
}

void HoldInteractTriggerVolumeComponent::Terminate()
{
	mInputSystem = nullptr;
}

void HoldInteractTriggerVolumeComponent::OnQueueUpdate(float deltaTime)
{
	if (mIsInteracting)
	{
		if (mInputSystem->IsKeyDown(KeyCode::E))
		{
			if (IsValidInteraction())
			{
				OnInteract(deltaTime);
			}
			else
			{
				StopInteracting();
			}
		}
		else if (mInputSystem->IsKeyReleased(KeyCode::E))
		{
			StopInteracting();
		}
	}
	else
	{
		if (mInputSystem->IsKeyDown(KeyCode::E)) 
		{
			if (IsValidInteraction())
			{
				StartInteracting();
			}
		}
	}

	if (mCanTrigger)
	{
		EnqueueUpdate();
	}
}

void HoldInteractTriggerVolumeComponent::OnTriggerEnter(BaseColliderComponent* collider)
{
	if (collider->GetOwner().GetTag() != TagId::Player)
	{
		return;
	}

	mIsOverlapping = true;
	if (mCanTrigger)
	{
		EnqueueUpdate();
	}
}

void HoldInteractTriggerVolumeComponent::OnTriggerExit(BaseColliderComponent* collider)
{
	if (collider->GetOwner().GetTag() != TagId::Player)
	{
		return;
	}

	mIsOverlapping = false;
	StopInteracting();
}

void HoldInteractTriggerVolumeComponent::SetCanTrigger(bool canTrigger)
{
	if (mCanTrigger == canTrigger)
	{
		return;
	}

	mCanTrigger = canTrigger;

	if (mCanTrigger)
	{
		if (mIsOverlapping)
		{
			EnqueueUpdate();
		}
	}
	else if (mIsInteracting)
	{
		StopInteracting();
	}
}

void HoldInteractTriggerVolumeComponent::StartInteracting()
{
	mIsInteracting = true;
	OnInteractStart();
}

void HoldInteractTriggerVolumeComponent::StopInteracting()
{
	mIsInteracting = false;
	ClearQueueUpdate();
	OnInteractEnd();
}