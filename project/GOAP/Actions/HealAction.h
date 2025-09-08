#pragma once
#include "../GoapAction.h"

class IExamInterface;

class HealAction final : public GoapAction
{
public:
	HealAction(AgentMemory* pMemory);

	bool IsActionUsable(IExamInterface* pInterface) override;
	SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
	void Reset() override;
	bool IsDone() const override;

private:
	bool m_IsDone{ false };
};