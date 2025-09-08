#pragma once
#include <memory>

#include "Exam_HelperStructs.h"
#include "../GoapAction.h"

class LookAt;
class IExamInterface;
class AgentMemory;

class ShootEnemiesAction : public GoapAction
{
public:
	explicit ShootEnemiesAction(IExamInterface* pInterface, AgentMemory* pMemory);

	bool IsActionUsable(IExamInterface* pInterface) override;
	SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
	bool IsDone() const override;
	void Reset() override;

private:

	std::unique_ptr<LookAt> m_PLookatBehavior;
	TargetInfo m_TargetInfo{};

	UINT m_GunSlot = -1; // slot of the gun

	float m_ElapsedTime;
};
