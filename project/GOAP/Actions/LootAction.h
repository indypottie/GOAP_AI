#pragma once
#include "Exam_HelperStructs.h"
#include "../GoapAction.h"


class BlendedBehavior;
class LookAt;
class Seek;

class LootAction : public GoapAction
{
public:
	explicit LootAction(IExamInterface* pInterface, AgentMemory* pMemory);

	bool IsActionUsable(IExamInterface* pInterface) override;
	SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
	bool IsDone() const override;
	void Reset() override;

private:

	std::unique_ptr<Seek> m_pSeekBehavior;
	std::unique_ptr<LookAt> m_pLookAtBehavior;

	std::unique_ptr<BlendedBehavior> m_pBlendedBehavior;

	TargetInfo m_TargetInfo{};
	TargetInfo m_BackoffTarget{};

	bool m_IsGoingToItem = false;
	bool m_IsBackingOff = false;
};
