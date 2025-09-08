#include "../../stdafx.h"
#include "ExploreAction.h"
#include "IExamInterface.h"
#include "../AgentMemory.h"

ExploreAction::ExploreAction(IExamInterface* pInterface, AgentMemory* pMemory)
    : GoapAction(pMemory), m_pSeek(std::make_unique<Seek>(&m_TargetInfo)),
    m_pLookAround(std::make_unique<LookAround>(Elite::ToRadians(720.f), 2.f)),
    m_pBlendedBehavior(std::make_unique<BlendedBehavior>())
{
    m_Effects["HasExplored"] = true;

    m_pSeek->SetExamInterface(pInterface);

    m_Cost = 5.f; // low cost for exploration

    m_pBlendedBehavior->AddBehavior(m_pSeek.get(), 1.f);
    m_pBlendedBehavior->AddBehavior(m_pLookAround.get(), 0.2f);
}

bool ExploreAction::IsActionUsable(IExamInterface* /*pInterface*/)
{
    return m_pAgentMemory != nullptr;
}

SteeringPlugin_Output ExploreAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
    if (!m_pAgentMemory) return {};

    m_TimeSinceLastTarget += deltaTime;
    const auto& agentInfo = m_pAgentMemory->GetAgentInfo();

    if (agentInfo.IsInHouse)
        m_pAgentMemory->MarkHouseAsVisited(agentInfo.Position);

    if (m_TimeSinceLastTarget >= m_TargetSwitchInterval || !m_HasTarget || m_pAgentMemory->HasLootableHouses())
    {
        PickNewTarget(pInterface);
        m_TimeSinceLastTarget = 0.f;
    }

    //pInterface->Draw_SolidCircle(m_TargetInfo.Position, 1.f, { 0,0 }, { 0, 1, 1 });
    //pInterface->Draw_Circle(agentInfo.Position, 50.f, { 0.5f, 0.4f, 0.6f });

    m_pAgentMemory->MarkPositionExplored(agentInfo.Position);

    return *m_pBlendedBehavior->CalculateSteering(agentInfo, deltaTime);
}

void ExploreAction::Reset()
{
    m_HasTarget = false;
    m_TargetInfo = {};
}

bool ExploreAction::IsDone() const
{
    return false;
}

void ExploreAction::PickNewTarget(IExamInterface* pInterface)
{
    if (!m_pAgentMemory) return;

    if (const auto* closestHouse = m_pAgentMemory->GetClosestLootableHouse())
    {
        m_TargetInfo.Position = pInterface->NavMesh_GetClosestPathPoint(closestHouse->Center);
        m_TargetInfo.IsValid = true;
        m_HasTarget = true;
        return;
    }

    const auto& agentInfo = m_pAgentMemory->GetAgentInfo();
    const auto distance = Elite::Distance(m_TargetInfo.Position, agentInfo.Position);


    if (distance > 10.f) return; // only pick new target if close enough to current target

    auto newPos = m_pAgentMemory->GetUnvisitedArea(10.f, agentInfo.Position, 40.f);
    m_TargetInfo.Position = pInterface->NavMesh_GetClosestPathPoint(newPos);

    m_TargetInfo.IsValid = true;
    m_HasTarget = true;
}