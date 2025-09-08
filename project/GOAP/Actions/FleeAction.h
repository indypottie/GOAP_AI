#pragma once
#include "../GoapAction.h"
#include "../../Steering/SteeringBehaviors.h"
#include "EliteMath/EVector2.h"


class FleeAction final : public GoapAction
{
public:
    FleeAction(IExamInterface* pInterface, AgentMemory* pMemory);

    bool IsActionUsable(IExamInterface* pInterface) override;
    SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) override;
    void Reset() override;
    bool IsDone() const override;

private:
    std::unique_ptr<Flee> m_pFlee = nullptr;
    std::unique_ptr<LookAround> m_pLookAround = nullptr;
    std::unique_ptr<BlendedBehavior> m_pBlended = nullptr;

    bool m_TargetSet = false;
    Elite::Vector2 m_TargetPosition{};
    TargetInfo m_FleeTarget{};
};