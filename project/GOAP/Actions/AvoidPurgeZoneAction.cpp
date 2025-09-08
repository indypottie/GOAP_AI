#include "../../stdafx.h"
#include "AvoidPurgeZoneAction.h"

#include "../AgentMemory.h"
#include "../../Steering/SteeringBehaviors.h"

AvoidPurgeZoneAction::AvoidPurgeZoneAction(IExamInterface* pInterface, AgentMemory* pMemory) : GoapAction(pMemory)
{
	m_Preconditions["InPurgeZone"] = true;
	m_Effects["InPurgeZone"] = false;

	m_Cost = 0.f; 

	m_pFleeBehavior = std::make_unique<Flee>(&m_Target);
	m_pFleeBehavior->SetExamInterface(pInterface);
}

bool AvoidPurgeZoneAction::IsActionUsable(IExamInterface* pInterface)
{
	return true;
}

SteeringPlugin_Output AvoidPurgeZoneAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
    if (!m_pAgentMemory) return {};

    const auto& agentInfo = m_pAgentMemory->GetAgentInfo();

    // Determine flee target — e.g. center of purge zone
    const auto* zone = m_pAgentMemory->GetCurrentPurgeZone();
    if (!zone)
        return {}; // Fail-safe

    m_Target.Position = zone->Center;
    m_Target.IsValid = true;

    // Visual debug
    //pInterface->Draw_SolidCircle(m_Target.Position, 2.f, {}, { 1, 0.2f, 0.2f });

    return *m_pFleeBehavior->CalculateSteering(agentInfo, deltaTime);
}

bool AvoidPurgeZoneAction::IsDone() const
{
    if (!m_pAgentMemory) return true;

    return !m_pAgentMemory->GetCurrentPurgeZone();
}

void AvoidPurgeZoneAction::Reset()
{
    m_Target = {};
}
