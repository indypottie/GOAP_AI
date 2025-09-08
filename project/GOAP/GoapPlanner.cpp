#include "GoapPlanner.h"

std::queue<GoapAction*> GoapPlanner::Plan(const WorldState& worldState, const WorldState& goal, const std::vector<std::unique_ptr<GoapAction>>& actions, IExamInterface* pExamInterface)
{
    std::queue<GoapAction*> plan;
    std::priority_queue<PlanNode, std::vector<PlanNode>, std::greater<>> openList;
    std::unordered_set<WorldState, WorldStateHash, WorldStateEqual> visitedStates;

    float h = Heuristic(worldState, goal);
    openList.push({ worldState, {}, 0.f, h });

    while (!openList.empty())
    {
        PlanNode current = openList.top();
        openList.pop();

        // Skip if already visited
        if (visitedStates.contains(current.State))
            continue;

        visitedStates.insert(current.State);

        if (Satisfies(current.State, goal))
        {
            for (GoapAction* action : current.ActionsTaken)
                plan.push(action);
            return plan;
        }

        for (const auto& action : actions)
        {
            if (!action->IsActionUsable(pExamInterface)) continue;
            if (!Satisfies(current.State, action->GetPreConditions())) continue;

            WorldState newState = current.State;
            for (const auto& [key, value] : action->GetEffects())
            {
                newState[key] = value;
            }

            // Skip if this state was already visited
            if (visitedStates.contains(newState))
                continue;

            float g = current.GCost + action->GetCost();
            float h = Heuristic(newState, goal);

            std::vector<GoapAction*> newActions = current.ActionsTaken;
            newActions.push_back(action.get());

            openList.push({ newState, newActions, g, h });
        }
    }

    return {}; // no valid plan found
}

bool GoapPlanner::Satisfies(const WorldState& current, const WorldState& goal)
{
    for (const auto& [key, value] : goal)
    {
        auto it = current.find(key);
        if (it == current.end() || it->second != value)
            return false;
    }
    return true;
}

float GoapPlanner::Heuristic(const WorldState& current, const WorldState& goal)
{
    int mismatchCount = 0;
    for (const auto& [key, value] : goal)
    {
        auto it = current.find(key);
        if (it == current.end() || it->second != value)
            ++mismatchCount;
    }
    return static_cast<float>(mismatchCount);
}