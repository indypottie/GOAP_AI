#pragma once
#include "WorldState.h"

class AgentMemory;
class IExamInterface;
struct SteeringPlugin_Output;

class GoapAction
{
public:
    GoapAction(AgentMemory* pMemory) : m_pAgentMemory(pMemory) {}
    virtual ~GoapAction() = default;

    float GetCost() const { return m_Cost; }
    void SetCost(float cost) { m_Cost = cost; }

    const WorldState& GetPreConditions() const { return m_Preconditions; }
    const WorldState& GetEffects() const { return m_Effects; }

    virtual bool IsActionUsable(IExamInterface* pInterface) = 0;

    // Perform the action and return steering for movement/behavior
    virtual SteeringPlugin_Output PerformAction(IExamInterface* pInterface, float deltaTime) = 0;

    // Whether the action has completed execution
    virtual bool IsDone() const = 0;

    // Reset internal state of the action
    virtual void Reset() = 0;

protected:
    
    float m_Cost = 1.0f;
    WorldState m_Preconditions;
    WorldState m_Effects;

    AgentMemory* m_pAgentMemory = nullptr;
};