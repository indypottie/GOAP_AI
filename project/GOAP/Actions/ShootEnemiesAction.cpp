#include "../../stdafx.h"
#include "ShootEnemiesAction.h"

#include <ranges>

#include "../AgentMemory.h"
#include "../../Steering/SteeringBehaviors.h"

ShootEnemiesAction::ShootEnemiesAction(IExamInterface* pInterface, AgentMemory* pMemory) : GoapAction(pMemory),
	m_ElapsedTime(0)
{
	m_Preconditions["InDanger"] = true; // make sure agent is in danger before shooting

	m_Effects["InDanger"] = false; // shooting should eliminate the danger

	m_Cost = 0.f; // low cost since getting out of danger is a priority 

	m_PLookatBehavior = std::make_unique<LookAt>(&m_TargetInfo);
	m_PLookatBehavior->SetExamInterface(pInterface);
}

bool ShootEnemiesAction::IsActionUsable(IExamInterface* pInterface)
{
	const auto& inventory = m_pAgentMemory->GetInventory();

	for (const auto& item : inventory)
	{
		if (item.second.Type == eItemType::SHOTGUN || item.second.Type == eItemType::PISTOL)
		{
			if (item.second.Value <= 0) continue; // no ammo
			m_GunSlot = item.first; // store the slot of the gun
			return true; // has a gun with ammo
		}
	}

	return false; // no gun or no ammo
}

SteeringPlugin_Output ShootEnemiesAction::PerformAction(IExamInterface* pInterface, float deltaTime)
{
	m_ElapsedTime += deltaTime;
	AgentInfo agentInfo = m_pAgentMemory->GetAgentInfo();
	const auto* closestEnemy = m_pAgentMemory->GetClosestEnemy();

	// Update LookAt target if there's a valid enemy
	if (closestEnemy)
	{
		m_TargetInfo.Position = closestEnemy->Location;
		m_TargetInfo.IsValid = true;
	}

	auto steering = m_PLookatBehavior->CalculateSteering(agentInfo, deltaTime);

	const bool inFOV = m_PLookatBehavior->GetIsInFov();
	const bool seesEnemies = m_pAgentMemory->GetCurrentFovStats().NumEnemies > 0;

	// === Shooting logic ===
	if (closestEnemy && inFOV && seesEnemies)
	{
		m_pAgentMemory->Inventory_UseItem(m_GunSlot);

		ItemInfo gun;
		m_pAgentMemory->Inventory_GetItem(m_GunSlot, gun);
		if (gun.Value <= 0)
		{
			m_pAgentMemory->Inventory_RemoveItem(m_GunSlot); // remove gun if no ammo left
		}
	}
	else if (closestEnemy && !seesEnemies && inFOV)
	{
		m_pAgentMemory->ForgetEnemy(closestEnemy->EnemyHash);
	}

	return *steering;
}

bool ShootEnemiesAction::IsDone() const
{
	return m_pAgentMemory->GetEnemies().empty();
}
void ShootEnemiesAction::Reset()
{
	m_TargetInfo.IsValid = false;
	m_GunSlot = -1;
}
