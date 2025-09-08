#pragma once
#include "Exam_HelperStructs.h"
#include "../GoapAction.h"

class Flee;

class AvoidPurgeZoneAction : public GoapAction
{
public:
	AvoidPurgeZoneAction(IExamInterface* pInterface, AgentMemory* pMemory);

	bool IsActionUsable(IExamInterface* pInterface) override;
	SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
	bool IsDone() const override;
	void Reset() override;

private:

	std::unique_ptr<Flee> m_pFleeBehavior;

	TargetInfo m_Target;
};
