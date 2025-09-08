#pragma once

#include <memory>
#include <queue>

#include "AgentMemory.h"
#include "GoapAction.h"
#include "GoapGoals.h"
#include "WorldState.h"



class GoapAgent
{
public:
    GoapAgent(IExamInterface* pInterface);

    SteeringPlugin_Output Update(float dt);



    //==== DEBUG ====
    const std::string& GetCurrentGoalName() const;
    const std::string& GetMemorySummary() const;

private:

    void Initialize();

    void UpdateWorldState();
    void SelectGoal();
    SteeringPlugin_Output ExecutePlan(float dt);

    std::vector<std::unique_ptr<GoapAction>> m_AvailableActions;
    std::vector<std::unique_ptr<GoapGoal>> m_Goals;
    std::queue<GoapAction*> m_Plan;

    GoapGoal* m_ActiveGoal = nullptr;
    WorldState m_CurrentWorldState;

    std::unique_ptr<AgentMemory> m_Memory;
    IExamInterface* m_pInterface = nullptr; 


};

