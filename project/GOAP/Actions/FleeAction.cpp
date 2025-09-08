#include "../../stdafx.h"
#include "FleeAction.h"

#include "../AgentMemory.h"

FleeAction::FleeAction(IExamInterface* pInterface, AgentMemory* pMemory) : GoapAction(pMemory)
{
	m_Effects["InDanger"] = false;
	m_Cost = 1.f; // low cost -> fleeing is important


    m_pFlee = std::make_unique<Flee>(&m_FleeTarget);
    m_pLookAround = std::make_unique<LookAround>(Elite::ToRadians(180.f), 6.0f); // Slow head scan
    m_pBlended = std::make_unique<BlendedBehavior>();

    m_pBlended->AddBehavior(m_pFlee.get(), 1.0f);       // Main fleeing
    m_pBlended->AddBehavior(m_pLookAround.get(), 0.3f); // Subtle scan

    m_pFlee->SetExamInterface(pInterface);
    m_pLookAround->SetExamInterface(pInterface);
}

bool FleeAction::IsActionUsable(IExamInterface* pInterface)
{
	return true; // should always be able to flee
}

SteeringPlugin_Output FleeAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
    const AgentInfo& agent = m_pAgentMemory->GetAgentInfo();
    const auto& enemies = m_pAgentMemory->GetEnemies();

    // Get closest enemy
    if (!enemies.empty())
    {
		const auto* closestEnemy = m_pAgentMemory->GetClosestEnemy();

        m_TargetPosition = closestEnemy->Location;
        m_TargetSet = true;
    }
    else if (!m_TargetSet)
    {
        Elite::Vector2 forward = { cosf(agent.Orientation), sinf(agent.Orientation) };
        m_TargetPosition = agent.Position - forward * 5.f;
        m_TargetSet = true;
    }

    // Update target position for fleeing
    m_FleeTarget.Position = m_TargetPosition;
    m_FleeTarget.IsValid = true;


    m_pFlee->SetTarget(&m_FleeTarget); // Update flee direction

    // Calculate blended steering (Flee + LookAround)
    SteeringPlugin_Output* steering = m_pBlended->CalculateSteering(agent, deltaTime);


	steering->RunMode = true; // Allow running if stamina is sufficient

   if (agent.Stamina < 1.f)
   		steering->RunMode = false; // otherwise walk
    
    return *steering;
}

void FleeAction::Reset()
{
	m_pFlee = nullptr;
    m_pLookAround = nullptr;
    m_pBlended = nullptr;

	m_TargetSet = false;
    m_TargetPosition = {};
    m_FleeTarget = {};
}

bool FleeAction::IsDone() const
{
   return m_pAgentMemory->GetEnemies().empty(); // flee action is done when no enemies nearby anymore 
}
