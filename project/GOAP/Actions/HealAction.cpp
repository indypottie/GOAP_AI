#include "../../stdafx.h"

#include "HealAction.h"

#include "Exam_HelperStructs.h"
#include "IExamInterface.h"

HealAction::HealAction(AgentMemory* pMemory) : GoapAction(pMemory) 
{
	// Preconditions: must have medkit, and health less than max
	m_Preconditions["HasMedkit"] = true;
	m_Preconditions["IsDamaged"] = true;

	// Effects: health restored
	m_Effects["IsHealthy"] = true;

	// Cost of this action
	m_Cost = 2.f;
}

bool HealAction::IsActionUsable(IExamInterface* pInterface)
{
	const AgentInfo& agent = pInterface->Agent_GetInfo();
	return agent.Health < 10.f;
}

SteeringPlugin_Output HealAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
	SteeringPlugin_Output steering{}; // healing does not steer the agent anywhere so this stays empty

	if (m_IsDone)
		return steering ;

	// Use the first medkit found
	ItemInfo item{};
	const UINT capacity = pInterface->Inventory_GetCapacity();

	for (UINT i = 0; i < capacity; ++i)
	{
		if (pInterface->Inventory_GetItem(i, item) && item.Type == eItemType::MEDKIT)
		{
			if (pInterface->Inventory_UseItem(i))
			{
				m_IsDone = true;
				return steering ;
			}
		}
	}

	// Failed to heal (no medkit found despite world state)
	return  steering;
}

void HealAction::Reset()
{
	m_IsDone = false;
}

bool HealAction::IsDone() const
{
	return true; // placeholder
}
