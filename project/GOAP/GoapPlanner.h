#pragma once
#include "GoapAction.h"
#include "WorldState.h"
#include <vector>
#include <queue>
#include <memory>
#include <unordered_set>

class GoapPlanner
{
public:
    static std::queue<GoapAction*> Plan(const WorldState& worldState,
        const WorldState& goal,
        const std::vector<std::unique_ptr<GoapAction>>& actions,
        IExamInterface* pExamInterface);

private:
    struct PlanNode
    {
        WorldState State;
        std::vector<GoapAction*> ActionsTaken;
        float GCost; // Cost so far
        float HCost; // Heuristic cost

        float FCost() const { return GCost + HCost; }

        bool operator>(const PlanNode& other) const
        {
            return FCost() > other.FCost();
        }
    };

    static bool Satisfies(const WorldState& current, const WorldState& goal);
    static float Heuristic(const WorldState& current, const WorldState& goal);
};