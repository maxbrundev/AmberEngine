#pragma once

#include <bullet/btBulletCollisionCommon.h>

namespace AmberPhysics::Settings
{
	struct BodySettings
	{
		btVector3 LinearVelocity = { 0.0f, 0.0f, 0.0f };
		btVector3 AngularVelocity = { 0.0f, 0.0f, 0.0f };
		btVector3 LinearFactor = { 1, 1, 1 };
		btVector3 AngularFactor = { 1, 1, 1 };
		float Restitution = 0.0f;
		float Friction = 0.5f;
		float RollingFriction = 0.0f;
		bool IsTrigger = false;
		bool IsKinematic = false;
	};
}
