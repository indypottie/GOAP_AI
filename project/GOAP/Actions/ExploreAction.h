#pragma once

#include "../GoapAction.h"
#include "../../Steering/SteeringBehaviors.h"
#include <memory>

#include "../AgentMemory.h"

class IExamInterface;
class Seek;
class LookAround;
class BlendedBehavior;

class ExploreAction : public GoapAction
{
public:
    ExploreAction(IExamInterface* pInterface, AgentMemory* pMemory);
    bool IsActionUsable(IExamInterface* pInterface) override;
    SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
    void Reset() override;
    bool IsDone() const override;

private:
    void PickNewTarget(IExamInterface* pInterface);

    TargetInfo m_TargetInfo{};
    bool m_HasTarget = false;

    float m_TimeSinceLastTarget = 0.f;
    float m_TargetSwitchInterval = 2.f;

    std::unique_ptr<Seek> m_pSeek;
    std::unique_ptr<LookAround> m_pLookAround;
    std::unique_ptr<BlendedBehavior> m_pBlendedBehavior;
};
