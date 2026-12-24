#include "Precompiled.h"
#include "TransformComponent.h"

#include "GameObject.h"
#include "GameObjectHandle.h"
#include "GameWorld.h"
#include "RigidBodyComponent.h"
#include "RigidBodyComponentOld.h"

using namespace SAGE;
using namespace SAGE::Math;
using namespace SAGE::Graphics;
namespace rj = rapidjson;

MEMORY_POOL_DEFINE(TransformComponent, 1000);

void TransformComponent::LoadComponentFromTemplate(const rj::Value& value)
{
	const bool hasParentTransformComponent = FindParentTransformComponent() != nullptr;

	if (value.HasMember("Position"))
	{
		const auto& position = value["Position"].GetArray();
		const float x = position[0].GetFloat();
		const float y = position[1].GetFloat();
		const float z = position[2].GetFloat();
		hasParentTransformComponent ? SetLocalPosition(Vector3(x, y, z)) : SetPosition(Vector3(x, y, z));
	}

	if (value.HasMember("Local Position"))
	{
		const auto& position = value["Local Position"].GetArray();
		const float x = position[0].GetFloat();
		const float y = position[1].GetFloat();
		const float z = position[2].GetFloat();
		SetLocalPosition(Vector3(x, y, z));
	}

	if (value.HasMember("Rotation"))
	{
		const auto& rotation = value["Rotation"].GetArray();
		const float x = rotation[0].GetFloat();
		const float y = rotation[1].GetFloat();
		const float z = rotation[2].GetFloat();
		hasParentTransformComponent ? SetLocalRotation(Vector3(x, y, z)) : SetRotation(Vector3(x, y, z));
	}

	if (value.HasMember("Local Rotation"))
	{
		const auto& rotation = value["Local Rotation"].GetArray();
		const float x = rotation[0].GetFloat();
		const float y = rotation[1].GetFloat();
		const float z = rotation[2].GetFloat();
		SetLocalRotation(Vector3(x, y, z));
	}

	if (value.HasMember("Scale"))
	{
		const auto& scale = value["Scale"].GetArray();
		const float x = scale[0].GetFloat();
		const float y = scale[1].GetFloat();
		const float z = scale[2].GetFloat();
		hasParentTransformComponent ? SetLocalScale(Vector3(x, y, z)) : SetScale(Vector3(x, y, z));
	}

	if (value.HasMember("Local Scale"))
	{
		const auto& scale = value["Local Scale"].GetArray();
		const float x = scale[0].GetFloat();
		const float y = scale[1].GetFloat();
		const float z = scale[2].GetFloat();
		SetLocalScale(Vector3(x, y, z));
	}

	if (value.HasMember("Is Static"))
	{
		mIsStatic = value["Is Static"].GetBool();
	}
}

void TransformComponent::SaveComponentToTemplate(rj::Value& compObj, rj::MemoryPoolAllocator<rj::CrtAllocator>& allocator)
{
	const bool hasParentTransformComponent = FindParentTransformComponent() != nullptr;

	// --- Is Static ---
	if (mIsStatic)
	{
		SaveBoolToTemplate(compObj, allocator, "Is Static", mIsStatic);
	}

	// --- Position, Rotation, Scale ---
	if (!hasParentTransformComponent)
	{
		SaveVector3ToTemplate(compObj, allocator, "Position", mTransform.position);
		SaveVector3ToTemplate(compObj, allocator, "Rotation", mDegreeAngles);
		SaveVector3ToTemplate(compObj, allocator, "Scale", mTransform.scale, Vector3::One);
	}

	// --- Local Position, Rotation, Scale ---
	if (hasParentTransformComponent)
	{
		SaveVector3ToTemplate(compObj, allocator, "Local Position", mLocalTransform.position);
		SaveVector3ToTemplate(compObj, allocator, "Local Rotation", mLocalDegreeAngles);
		SaveVector3ToTemplate(compObj, allocator, "Local Scale", mLocalTransform.scale, Vector3::One);
	}
}

void TransformComponent::TransformComponent::Initialize()
{
	if (const TransformComponent* transformComponent = FindParentTransformComponent())
	{
		const Transform& parentTransform = transformComponent->GetTransform();
		mTransform.position = parentTransform.position + parentTransform.rotation * (mLocalTransform.position * parentTransform.scale);
		mTransform.rotation = parentTransform.rotation * mLocalTransform.rotation;
		mTransform.scale = parentTransform.scale * mLocalTransform.scale;
	}

	mDegreeAngles = mTransform.rotation.ToClampedDegree();
	mLocalDegreeAngles = mLocalTransform.rotation.ToClampedDegree();
}

void TransformComponent::DebugUI()
{
	if (ImGui::CollapsingHeader("Transform Component##TransformComponent", ImGuiTreeNodeFlags_CollapsingHeader))
	{
		ImGui::Checkbox("Is Static##TransformComponent", &mIsStatic);
		ImGui::BeginDisabled(mIsStatic);
		{
			Vector3 pos = mTransform.position;
			if (ImGui::DragFloat3("Position##TransformComponent", &pos.x, 0.1f))
			{
				SetPosition(pos);
			}

			Vector3 locPos = mLocalTransform.position;
			if (ImGui::DragFloat3("Local Position##TransformComponent", &locPos.x, 0.1f))
			{
				SetLocalPosition(locPos);
			}

			Vector3 rot = mDegreeAngles;
			if (ImGui::DragFloat3("Rotation##TransformComponent", &rot.x, 0.1f))
			{
				SetRotation(rot);
			}

			Vector3 locRot = mLocalDegreeAngles;
			if (ImGui::DragFloat3("Local Rotation##TransformComponent", &locRot.x, 0.1f))
			{
				SetLocalRotation(locRot);
			}

			Vector3 scale = mTransform.scale;
			if (ImGui::DragFloat3("Scale##TransformComponent", &scale.x, 0.1f))
			{
				SetScale(scale);
			}

			Vector3 localScale = mLocalTransform.scale;
			if (ImGui::DragFloat3("Local Scale##TransformComponent", &localScale.x, 0.1f))
			{
				SetLocalScale(localScale);
			}
		}
		ImGui::EndDisabled();
	}

	Graphics::SimpleDraw::AddTransform(mTransform.GetMatrix4()); // TODO: This should not grow with scale. 
}

void TransformComponent::SetPosition(const Vector3& inPos)
{
	if (mIsStatic) { return; }
	if (const TransformComponent* parent = FindParentTransformComponent())
	{
		const Transform& parentTransform = parent->GetTransform();
		const Vector3 worldOffset = inPos - parentTransform.position;
		mLocalTransform.position = (Conjugate(parentTransform.rotation) * worldOffset) / parentTransform.scale; // component-wise divide
	}
	else
	{
		mLocalTransform.position = inPos;
	}

	UpdateWorldPosition(inPos);

	// TODO: Remove this block.
	if (RigidBodyComponentOld* rbc = GetOwner().GetComponent<RigidBodyComponentOld>()) 
	{
		SAGE::Graphics::Transform transform;
		transform.position = mTransform.position;
		transform.rotation = mTransform.rotation;
		transform.scale = mTransform.scale;

		if (auto rb = rbc->GetRigidBody())
		{
			rb->setWorldTransform(ConvertToBtTransform(transform));
		}
	}
}

void TransformComponent::SetRotation(const Vector3& inRotation)
{
	if (mIsStatic) { return; }
	SetRotation(Quaternion::RotationEuler(inRotation * Constants::DegToRad));
}

void TransformComponent::SetRotation(const Quaternion& inRotation)
{
	if (mIsStatic) { return; }
	if (const TransformComponent* parent = FindParentTransformComponent())
	{
		// Convert world -> local
		mLocalTransform.rotation = Conjugate(parent->GetTransform().rotation) * inRotation;
	}
	else
	{
		mLocalTransform.rotation = inRotation;
	}

	mLocalDegreeAngles = mLocalTransform.rotation.ToClampedDegree();
	UpdateWorldRotation(inRotation);
}

void TransformComponent::SetScale(const Vector3& inScale)
{
	if (mIsStatic) { return; }
	if (const TransformComponent* parent = FindParentTransformComponent())
	{
		// Convert world -> local
		mLocalTransform.scale = inScale / parent->GetTransform().scale;
	}
	else
	{
		mLocalTransform.scale = inScale;
	}

	UpdateWorldScale(inScale);
}

void TransformComponent::SetScale(float inScale)
{
	SetScale(Vector3(inScale, inScale, inScale));
}

void TransformComponent::SetLocalPosition(const Vector3& inPos)
{
	mLocalTransform.position = inPos;

	if (const TransformComponent* parent = FindParentTransformComponent())
	{
		const Transform& parentTransform = parent->GetTransform();
		UpdateWorldPosition(parentTransform.position + parentTransform.rotation * (mLocalTransform.position * parentTransform.scale));
	}
	else
	{
		UpdateWorldPosition(mLocalTransform.position);
	}
}

void TransformComponent::SetLocalRotation(const Vector3& inRotation)
{
	SetLocalRotation(Quaternion::RotationEuler(inRotation * Constants::DegToRad));
}

void TransformComponent::SetLocalRotation(const Quaternion& inRotation)
{
	mLocalTransform.rotation = inRotation;
	mLocalDegreeAngles = mLocalTransform.rotation.ToClampedDegree();

	if (const TransformComponent* parentTransformComp = FindParentTransformComponent())
	{
		UpdateWorldRotation(parentTransformComp->GetTransform().rotation * mLocalTransform.rotation);
	}
	else
	{
		UpdateWorldRotation(mLocalTransform.rotation);
	}
}

void TransformComponent::SetLocalScale(const Vector3& inScale)
{
	mLocalTransform.scale = inScale;

	if (const TransformComponent* parent = FindParentTransformComponent())
	{
		UpdateWorldScale(parent->GetTransform().scale * mLocalTransform.scale);
	}
	else
	{
		UpdateWorldScale(mLocalTransform.scale);
	}
}

void TransformComponent::SetIsStatic(bool isStatic)
{
	if (mIsStatic == isStatic)
	{
		return;
	}

	mIsStatic = isStatic;
	// TODO: Notify the physics system and the renderer system.
}

const TransformComponent* TransformComponent::FindParentTransformComponent() const
{
	GameObject* current = GetOwner().GetParentGameObject();
	while (current != nullptr)
	{
		if (const TransformComponent* transform = current->GetComponent<TransformComponent>())
		{
			return transform;
		}

		current = current->GetParentGameObject();
	}

	return nullptr; // nothing found
}

void TransformComponent::UpdateWorldPosition(const Vector3& inPos)
{
	mTransform.position = inPos;
	mOnPositionChange.Broadcast(mTransform.position);
	PropagateTransformToChildren();
}

void TransformComponent::UpdateWorldRotation(const Quaternion& inRotation)
{
	mTransform.rotation = inRotation;
	mDegreeAngles = mTransform.rotation.ToClampedDegree();
	mOnRotationChange.Broadcast(inRotation);
	PropagateTransformToChildren();
}

void TransformComponent::UpdateWorldScale(const Vector3& inScale)
{
	mTransform.scale = inScale;
	mOnScaleChange.Broadcast(inScale);
	PropagateTransformToChildren();
}

void TransformComponent::PropagateTransformToChildren()
{
	for (const GameObjectHandle& childHandle : GetOwner().GetChildrenHandles())
	{
		PropagateTransformToChild(childHandle);
	}
}

void TransformComponent::PropagateTransformToChild(const GameObjectHandle& gameObjectHandle)
{
	GameObject* gameObject = GetOwner().GetWorld().GetGameObject(gameObjectHandle);
	if (gameObject == nullptr)
	{
		return;
	}

	if (TransformComponent* child = gameObject->GetComponent<TransformComponent>())
	{
		if (child->mIsStatic)
		{
			child->RecomputeLocalFromWorld(mTransform);
			return; // world unchanged, so grandchildren don't need updating
		}

		// Recompute the child's FULL world transform from this (already up-to-date)
		// parent transform and the child's own stored local transform.
		const Vector3 newWorldPos = mTransform.position + mTransform.rotation * (child->mLocalTransform.position * mTransform.scale);
		const Quaternion newWorldRot = mTransform.rotation * child->mLocalTransform.rotation;
		const Vector3 newWorldScale = mTransform.scale * child->mLocalTransform.scale;

		child->mTransform.position = newWorldPos;
		child->mOnPositionChange.Broadcast(newWorldPos);

		Quaternion newWorldRotTemp = newWorldRot;

		child->mTransform.rotation = newWorldRot;
		child->mDegreeAngles = newWorldRotTemp.ToClampedDegree();
		child->mOnRotationChange.Broadcast(newWorldRot);

		child->mTransform.scale = newWorldScale;
		child->mOnScaleChange.Broadcast(newWorldScale);

		child->PropagateTransformToChildren();
	}
	else
	{
		// This object has no TransformComponent — keep walking down through it,
		// treating this (still) as the nearest ancestor transform.
		for (const GameObjectHandle& grandChildHandle : gameObject->GetChildrenHandles())
		{
			PropagateTransformToChild(grandChildHandle);
		}
	}
}

void TransformComponent::RecomputeLocalFromWorld(const Transform& parentTransform)
{
	const Quaternion invParentRot = Conjugate(parentTransform.rotation);

	mLocalTransform.position = (invParentRot * (mTransform.position - parentTransform.position)) / parentTransform.scale;
	mLocalTransform.rotation = invParentRot * mTransform.rotation;
	mLocalTransform.scale = mTransform.scale / parentTransform.scale; // parent 2x -> local 0.5x

	mLocalDegreeAngles = mLocalTransform.rotation.ToClampedDegree();
}