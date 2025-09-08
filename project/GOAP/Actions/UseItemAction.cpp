#include "../../stdafx.h"
#include "UseItemAction.h"

#include "../AgentMemory.h"

UseItemAction::UseItemAction(IExamInterface* pInterface, AgentMemory* pMemory) : GoapAction(pMemory), m_UseSlot(-1)
{
	m_Preconditions["HasNeeds"] = true; // ensure agent has needs to satisfy
    m_Preconditions["HasNeedsItems"] = true; // ensure agent has items to use for needs

	m_Effects["HasNeeds"] = false; // using an item should satisfy needs

	m_Cost = 1.f; // low cost for using items
}

bool UseItemAction::IsActionUsable(IExamInterface* pInterface)
{
    auto inventory = m_pAgentMemory->GetInventory();
    auto agentInfo = m_pAgentMemory->GetAgentInfo();

    for (UINT i = 0; i < inventory.size(); ++i)
    {
        const auto& item = inventory[i];

        // Low health + med-kit
        if (agentInfo.Health < 7.5f && item.Type == eItemType::MEDKIT)
        {
            Reset();
            m_UseSlot = i;
            return true;
        }
        // Low energy + food
        if (agentInfo.Energy < 7.5f && item.Type == eItemType::FOOD)
        {
            Reset();
            m_UseSlot = i;
            return true;
        }
    }

    return false;
}

SteeringPlugin_Output UseItemAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
	ItemInfo itemInfo{};

    if (m_pAgentMemory->Inventory_GetItem(m_UseSlot, itemInfo))
    {
        if (itemInfo.Value > 0)
        {
            m_ItemUsed = m_pAgentMemory->Inventory_UseItem(m_UseSlot);
        	m_pAgentMemory->Inventory_RemoveItem(m_UseSlot); // remove item after use
        }
        else
        {
	        m_pAgentMemory->Inventory_RemoveItem(m_UseSlot);
            m_ItemUsed = false; // item has no value, cannot use it
        }
    }

    return {}; // no steering output needed for using items
}

bool UseItemAction::IsDone() const
{
	return m_ItemUsed; // action is done immediately after using the item
}

void UseItemAction::Reset()
{
    m_ItemUsed = false;
    m_UseSlot = -1;
}
