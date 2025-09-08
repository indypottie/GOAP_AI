#include "../../stdafx.h"
#include "LootAction.h"

#include "../AgentMemory.h"
#include "../../Steering/SteeringBehaviors.h"

LootAction::LootAction(IExamInterface* pInterface, AgentMemory* pMemory) :
	GoapAction(pMemory),
	m_pSeekBehavior(std::make_unique<Seek>(&m_TargetInfo)),
	m_pLookAtBehavior(std::make_unique<LookAt>(&m_TargetInfo, 10.f))
{
	m_Preconditions["RemembersItems"] = true;
	m_Effects["RemembersItems"] = false;

	m_Cost = 10.f; // moderate cost for looting

	m_pSeekBehavior->SetExamInterface(pInterface);
	m_pLookAtBehavior->SetExamInterface(pInterface);

	m_pBlendedBehavior = std::make_unique<BlendedBehavior>();
	m_pBlendedBehavior->AddBehavior(m_pSeekBehavior.get(), 1.f);
	m_pBlendedBehavior->AddBehavior(m_pLookAtBehavior.get(), 1.f);
}

bool LootAction::IsActionUsable(IExamInterface* pInterface)
{
	return (!m_pAgentMemory->GetItems().empty() && m_pAgentMemory->HasInventorySpace()); // ensure we have items to loot
}

SteeringPlugin_Output LootAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
	const auto& agentInfo = m_pAgentMemory->GetAgentInfo();

	if (!m_IsGoingToItem && !m_IsBackingOff)
	{
		const auto* closestItem = m_pAgentMemory->GetClosestItem();

		if (closestItem != nullptr)
		{
			m_TargetInfo.Position = closestItem->Location;
			m_TargetInfo.IsValid = true;
			m_IsGoingToItem = true;
		}
	}
	else if (m_IsGoingToItem)
	{
		if (m_pSeekBehavior->HasArrived())
		{
			const auto* closestItem = m_pAgentMemory->GetClosestItem();

			if (closestItem && m_pAgentMemory->Inventory_AddItem(*closestItem))
			{
				// Success
				m_IsGoingToItem = false;
				m_TargetInfo.IsValid = false;
			}
			else
			{
				// Failed: back off
				m_IsGoingToItem = false;
				m_IsBackingOff = true;

				// Back off in opposite direction
				Elite::Vector2 toItem = closestItem->Location - agentInfo.Position;
				toItem.Normalize();
				m_BackoffTarget.Position = agentInfo.Position - toItem * 2.0f; // back off 2 units

				m_TargetInfo.Position = m_BackoffTarget.Position;
				m_TargetInfo.IsValid = true;
			}
		}
	}
	else if (m_IsBackingOff)
	{
		if (m_pSeekBehavior->HasArrived())
		{
			// Backoff complete — try again
			m_IsBackingOff = false;

			const auto* closestItem = m_pAgentMemory->GetClosestItem();
			if (closestItem)
			{
				m_TargetInfo.Position = closestItem->Location;
				m_TargetInfo.IsValid = true;
				m_IsGoingToItem = true;
			}
		}
	}

	//pInterface->Draw_SolidCircle(m_TargetInfo.Position, 1.5f, { 0,0 }, { 0, 1, 0 });

	SteeringPlugin_Output steering{};

	steering = *m_pBlendedBehavior->CalculateSteering(agentInfo, deltaTime);

	if (m_IsBackingOff) steering.AutoOrient = false;

	return steering;
}

bool LootAction::IsDone() const
{
	return (m_pAgentMemory->GetItems().empty() || !m_pAgentMemory->HasInventorySpace()); // action is done when no items left to loot or inventory is full
}

void LootAction::Reset()
{
	m_TargetInfo = {};
	m_pSeekBehavior->SetTarget(nullptr); // reset target
}
