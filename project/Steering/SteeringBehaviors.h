#pragma once
#include <Exam_HelperStructs.h>
#include <IExamInterface.h>

///--------------------------------------------
/// BASE STEERING BEHAVIOR INTERFACE
///--------------------------------------------
class ISteeringBehavior 
{
public:
	virtual ~ISteeringBehavior() = default;

	virtual SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) = 0;

	void SetExamInterface(IExamInterface* examInterface) { m_pExamInterface = examInterface; }

protected:

	SteeringPlugin_Output m_Output = {};
	IExamInterface* m_pExamInterface = nullptr;
};




///--------------------------------------------
/// SEEK BEHAVIOR	
///--------------------------------------------
class Seek : public ISteeringBehavior
{
public:
	Seek(const TargetInfo* pTargetInfo) : m_pTarget(pTargetInfo) {}

	void SetTarget(const TargetInfo* pTarget) { m_pTarget = pTarget; m_HasArrived = false; }

	SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) override;

	bool HasArrived() const { return m_HasArrived; }

private:
	const TargetInfo* m_pTarget = nullptr;
	bool m_HasArrived = false;

	const float m_ArrivalThreshold = 0.5f;
};



///--------------------------------------------
/// FLEE BEHAVIOR	
///--------------------------------------------
class Flee : public ISteeringBehavior
{
public:
	Flee(const TargetInfo* pTargetInfo) : m_pTarget(pTargetInfo) {}


	void SetTarget(const TargetInfo* pTarget) { m_pTarget = pTarget; }


	SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) override;

private:
	const TargetInfo* m_pTarget = nullptr;
};



///--------------------------------------------
/// LOOK AROUND BEHAVIOR	
///--------------------------------------------
class LookAround : public ISteeringBehavior
{
public:
	explicit LookAround(float angleRadians = Elite::ToRadians(90.f), float turnSpeed = 1.0f)
		: m_Angle(angleRadians)
		  , m_TurnSpeed(turnSpeed)
		  , m_AccumulatedTime(0.f),
			m_CurrentOffset(0.f)
	{
	}

	void SetAngle(float angleRadians) { m_Angle = angleRadians; }
	void SetTurnSpeed(float turnSpeed) { m_TurnSpeed = turnSpeed; }
	float GetCurrentOffset() const { return m_CurrentOffset; }

	SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) override;

private:
	float m_Angle;      // Max sweep angle in radians (e.g., 180 deg = PI)
	float m_TurnSpeed;  // Speed of head rotation scan
	float m_AccumulatedTime;
	float m_CurrentOffset;
};


///--------------------------------------------
/// LOOK AT BEHAVIOR	
///--------------------------------------------

class LookAt : public ISteeringBehavior
{
public:
	explicit LookAt(const TargetInfo* targetInfo, float turnSpeed = 1.0f) : m_pTarget(targetInfo), m_TurnSpeed(turnSpeed) {}

	void SetTarget(const TargetInfo* pTarget) { m_pTarget = pTarget; }

	SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) override;

	bool GetIsInFov() const { return m_IsTargetInStraightLineView; }

private:

	float m_TurnSpeed;

	const TargetInfo* m_pTarget = nullptr;

	bool m_IsTargetInStraightLineView = false;
};

///--------------------------------------------
/// BLENDED STEERING BEHAVIOR	
///--------------------------------------------
class BlendedBehavior : public ISteeringBehavior
{
public:
	BlendedBehavior() = default;

    void AddBehavior(ISteeringBehavior* behavior, float weight);

	SteeringPlugin_Output* CalculateSteering(const AgentInfo& agentInfo, float deltaTime) override;

private:

	float orientationToDirection(const Elite::Vector2& dir);

    std::vector<std::pair<ISteeringBehavior*, float>> m_Behaviors;
};
