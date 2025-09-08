#include "../stdafx.h"
#include "SteeringBehaviors.h"

#include "IExamInterface.h"
#include <numbers>



///--------------------------------------------
/// SEEK BEHAVIOR	
///--------------------------------------------
SteeringPlugin_Output* Seek::CalculateSteering(const AgentInfo& agentInfo, float deltaTime)
{
	if (!m_pTarget || !m_pTarget->IsValid || !m_pExamInterface)
	{
		std::cout << "Seek::CalculateSteering failed\n";
		m_Output = {};
		m_HasArrived = false;
		return &m_Output;
	}

	Elite::Vector2 targetPos = m_pExamInterface->NavMesh_GetClosestPathPoint(m_pTarget->Position);
	Elite::Vector2 toTarget = targetPos - agentInfo.Position;

	// Check arrival
	if (toTarget.MagnitudeSquared() < (m_ArrivalThreshold * m_ArrivalThreshold))
	{
		m_HasArrived = true;
		m_Output = {};
		m_Output.AutoOrient = true;
		m_Output.RunMode = false;
		return &m_Output;
	}

	// Move toward target
	m_HasArrived = false;

	toTarget.Normalize();
	m_Output.LinearVelocity = toTarget * agentInfo.MaxLinearSpeed;
	m_Output.AutoOrient = true;
	m_Output.RunMode = false;

	return &m_Output;
}



///--------------------------------------------
/// FLEE BEHAVIOR	
///--------------------------------------------

SteeringPlugin_Output* Flee::CalculateSteering(const AgentInfo& agentInfo, float deltaTime)
{
	if (!m_pTarget || !m_pTarget->IsValid || !m_pExamInterface)
	{
		m_Output = {};
		return &m_Output;
	}

	// Flee direction: from enemy to agent
	Elite::Vector2 fleeDirection = agentInfo.Position - m_pTarget->Position;
	if (fleeDirection.MagnitudeSquared() <= 0.0001f)
		fleeDirection = Elite::Vector2{ 1.f, 0.f }; // fallback

	fleeDirection = fleeDirection.GetNormalized();

	// Project a point in the flee direction
	constexpr float fleeDistance = 10.f;
	Elite::Vector2 desiredFleePos = agentInfo.Position + fleeDirection * fleeDistance;

	// Clamp to navmesh
	Elite::Vector2 navTarget = m_pExamInterface->NavMesh_GetClosestPathPoint(desiredFleePos);

	// Set velocity toward that valid navmesh point
	Elite::Vector2 desiredVelocity = (navTarget - agentInfo.Position).GetNormalized() * agentInfo.MaxLinearSpeed;

	m_Output.LinearVelocity = desiredVelocity;
	m_Output.AngularVelocity = 0.f;
	m_Output.RunMode = false;
	m_Output.AutoOrient = true;

	return &m_Output;
}




///--------------------------------------------
/// LOOK AROUND BEHAVIOR	
///--------------------------------------------

SteeringPlugin_Output* LookAround::CalculateSteering(const AgentInfo& agentInfo, float deltaTime)
{
	m_AccumulatedTime += deltaTime;

	// Calculate a sinusoidal sweep between -m_Angle and +m_Angle
	m_CurrentOffset = sinf(m_AccumulatedTime * m_TurnSpeed) * m_Angle;

	m_Output.AngularVelocity = 0.f;
	m_Output.LinearVelocity = {};
	m_Output.AutoOrient = false;

	return &m_Output;
}


///--------------------------------------------
/// LOOK AT BEHAVIOR	
///--------------------------------------------
///
SteeringPlugin_Output* LookAt::CalculateSteering(const AgentInfo& agentInfo, float deltaTime)
{
	if (!m_pTarget || !m_pTarget->IsValid || !m_pExamInterface)
	{
		std::cout << "LookAt:CalculateSteering failed\n";
		m_Output = {};
		return &m_Output;
	}

	auto* steering = new SteeringPlugin_Output();
	steering->AutoOrient = false;

	// Vector to target
	Elite::Vector2 toTarget = m_pTarget->Position - agentInfo.Position;

	// exit early if target is too close (to avoid jitter)
	if (toTarget.MagnitudeSquared() < 0.01f)
	{
		m_IsTargetInStraightLineView = true; // Assume visible if too close
		steering->AngularVelocity = 0.f;
		return steering;
	}

	// Normalize vectors
	Elite::Vector2 forward = Elite::OrientationToVector(agentInfo.Orientation);
	Elite::Vector2 dirToTarget = toTarget.GetNormalized();

	// Angle between forward and direction to target
	float dot = Elite::Dot(forward, dirToTarget);
	float angleToTarget = acosf(Elite::Clamp(dot, -1.f, 1.f)); // Radians

	// Define straight-line tolerance (e.g., 5° = 0.174 rad)
	constexpr float viewThreshold = Elite::ToRadians(5.f);
	m_IsTargetInStraightLineView = angleToTarget < viewThreshold;

	// desired orientation in radians
	float desiredOrientation = atan2f(toTarget.y, toTarget.x);
	float currentOrientation = agentInfo.Orientation;

	// calculate smallest angle difference
	float angleDiff = Elite::AngleBetween(forward, dirToTarget);

	// clamp to max turn speed
	float maxTurn = m_TurnSpeed * deltaTime;
	angleDiff = Elite::Clamp(angleDiff, -maxTurn, maxTurn);

	// output angular velocity
	steering->AngularVelocity = angleDiff / deltaTime;

	return steering;
}





///--------------------------------------------
/// BLENDED BEHAVIOR	
///--------------------------------------------

void BlendedBehavior::AddBehavior(ISteeringBehavior* behavior, float weight)
{
	m_Behaviors.emplace_back(behavior, weight);
}

SteeringPlugin_Output* BlendedBehavior::CalculateSteering(const AgentInfo& agentInfo, float deltaTime)
{
	Elite::Vector2 linear{};
	float totalAngularVelocity = 0.f;
	float totalAngularWeight = 0.f;
	float orientationOffset = 0.f;

	for (const auto& [behavior, weight] : m_Behaviors)
	{
		auto* output = behavior->CalculateSteering(agentInfo, deltaTime);
		linear += output->LinearVelocity * weight;

		// Handle angular velocities from LookAt or LookAround
		if (auto* lookAt = dynamic_cast<LookAt*>(behavior))
		{
			float angVel = lookAt->CalculateSteering(agentInfo, deltaTime)->AngularVelocity;
			totalAngularVelocity += angVel * weight;
			totalAngularWeight += weight;
		}
		else if (auto* lookAround = dynamic_cast<LookAround*>(behavior))
		{
			// Optionally: Treat LookAround as a fallback if LookAt isn’t used
			float offset = lookAround->GetCurrentOffset();
			float angVel = offset / deltaTime; // approximate angular velocity
			totalAngularVelocity += angVel * weight;
			totalAngularWeight += weight;
		}
	}

	// Final blended angular velocity
	if (totalAngularWeight > 0.f)
		m_Output.AngularVelocity = totalAngularVelocity / totalAngularWeight;
	else
		m_Output.AngularVelocity = 0.f;

	m_Output.LinearVelocity = linear;
	m_Output.RunMode = false;
	m_Output.AutoOrient = false;

	return &m_Output;
}

float BlendedBehavior::orientationToDirection(const Elite::Vector2& dir)
{
	return atan2f(dir.y, dir.x); // returns angle in radians
}
