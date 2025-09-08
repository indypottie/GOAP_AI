#include "../stdafx.h"
#include "GoapAgent.h"

#include "GoapGoals.h"
#include "GoapPlanner.h"
#include "Actions/AvoidPurgeZoneAction.h"
#include "Actions/ExploreAction.h"
#include "Actions/FleeAction.h"
#include "Actions/LootAction.h"
#include "Actions/ShootEnemiesAction.h"
#include "Actions/UseItemAction.h"


GoapAgent::GoapAgent(IExamInterface* pInterface) : m_Memory(std::make_unique<AgentMemory>(pInterface)), m_pInterface(pInterface)
{
	Initialize();
}

void GoapAgent::Initialize()
{
	// Add actions
	m_AvailableActions.push_back(std::make_unique<ExploreAction>(m_pInterface, m_Memory.get()));
	m_AvailableActions.push_back(std::make_unique<FleeAction>(m_pInterface, m_Memory.get()));
	m_AvailableActions.push_back(std::make_unique<LootAction>(m_pInterface, m_Memory.get()));
	m_AvailableActions.push_back(std::make_unique<ShootEnemiesAction>(m_pInterface, m_Memory.get()));
	m_AvailableActions.push_back(std::make_unique<UseItemAction>(m_pInterface, m_Memory.get()));
	m_AvailableActions.push_back(std::make_unique<AvoidPurgeZoneAction>(m_pInterface, m_Memory.get()));

	// Add goals
	m_Goals.emplace_back(std::make_unique<ExploreWorldGoal>());
	m_Goals.emplace_back(std::make_unique<AvoidEnemies>());
	m_Goals.emplace_back(std::make_unique<CollectItems>());
	m_Goals.emplace_back(std::make_unique<ShootEnemies>());
	m_Goals.emplace_back(std::make_unique<UseItem>());
	m_Goals.emplace_back(std::make_unique<AvoidPurgeZone>());
}

SteeringPlugin_Output GoapAgent::Update(float dt)
{
	// 1. update memory
	m_Memory->Update(dt);

	// 2. update world state
	UpdateWorldState();

	// 3. pick the highest priority goal and plan our next action
	GoapGoal* previousGoal = m_ActiveGoal;
	SelectGoal();

	// 4. execute the current plan
	return ExecutePlan(dt);
}

const std::string& GoapAgent::GetCurrentGoalName() const
{
	return m_ActiveGoal->GetName();
}

const std::string& GoapAgent::GetMemorySummary() const
{
	static std::string summary;

	summary.clear();

	summary += "=== Agent Memory Summary ===\n";
	summary += "Total Known Houses: " + std::to_string(m_Memory->GetHouses().size()) + "\n";
	summary += "Lootable Houses: " + std::to_string(m_Memory->GetLootableHouses().size()) + "\n";
	summary += "Enemies Seen: " + std::to_string(m_Memory->GetEnemies().size()) + "\n";
	summary += "Items Seen: " + std::to_string(m_Memory->GetItems().size()) + "\n";
	summary += "Purge Zones: " + std::to_string(m_Memory->GetPurgeZones().size()) + "\n";
	summary += "Inventory Items: " + std::to_string(m_Memory->GetInventory().size()) + "\n";

	return summary;
}

void GoapAgent::UpdateWorldState()
{
	m_CurrentWorldState.clear();

	m_CurrentWorldState["HasExplored"]			= false; // exploring world should stay available
	m_CurrentWorldState["InsideHouse"]			= m_Memory->GetAgentInfo().IsInHouse;
	m_CurrentWorldState["InDanger"]				= !m_Memory->GetEnemies().empty();
	m_CurrentWorldState["RemembersItems"]			= !m_Memory->GetItems().empty();
	m_CurrentWorldState["HasFreeInventorySpace"]	= m_Memory->HasInventorySpace();
	m_CurrentWorldState["HasNeeds"]				= m_Memory->HasNeeds();
	m_CurrentWorldState["HasNeedsItems"]			= m_Memory->HasNeedsItems(); // only check if agent has needs
	m_CurrentWorldState["InPurgeZone"]			= m_Memory->GetCurrentPurgeZone() != nullptr;
}

void GoapAgent::SelectGoal()
{
	float highestScore = -FLT_MAX;
	GoapGoal* bestGoal = nullptr;
	std::queue<GoapAction*> bestPlan;

	for (const auto& goal : m_Goals)
	{
		float score = goal->CalculatePriority(m_CurrentWorldState);
		if (score <= 0.f) continue; // Skip unimportant goals

		auto plan = GoapPlanner::Plan(
			m_CurrentWorldState,
			goal->GetDesiredState(),
			m_AvailableActions,
			m_pInterface
		);

		if (!plan.empty() && score > highestScore)
		{
			highestScore = score;
			bestGoal = goal.get();
			bestPlan = std::move(plan);
		}
	}

	if (bestGoal != m_ActiveGoal)
	{
		m_ActiveGoal = bestGoal;
		m_Plan = std::move(bestPlan);
	}
}

SteeringPlugin_Output GoapAgent::ExecutePlan(float dt)
{
	SteeringPlugin_Output steering{};

	if (m_Plan.empty()) return steering;

	GoapAction* currentAction = m_Plan.front();

	if (currentAction->IsDone())
	{
		m_Plan.pop();
	}
	else
	{
		steering = currentAction->PerformAction(m_pInterface, dt);
	}

	return steering;
}
