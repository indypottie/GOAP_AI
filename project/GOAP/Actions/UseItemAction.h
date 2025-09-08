#pragma once
#include "../GoapAction.h"

class AgentMemory;
class IExamInterface;

class UseItemAction : public GoapAction
{
public:
	UseItemAction(IExamInterface* pInterface, AgentMemory* pMemory);

	bool IsActionUsable(IExamInterface* pInterface) override;
	SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
	bool IsDone() const override;
	void Reset() override;

private:

	UINT m_UseSlot;

	bool m_ItemUsed = false;

};
