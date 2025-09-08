# GOAP AI in a Zombie Game

For the course *GamePlayProgramming*, we were assigned to choose an AI-related research topic and create a project around it.  
I chose GOAP — Goal-Oriented Action Planning. This project was written in C++ using a zombie game framework provided by the course instructors.

---

# TL;DR

I really enjoyed working with GOAP. The system feels intuitive, modular, and powerful for creating dynamic, intelligent behaviors. After using it, it almost feels like a must-have when building AI systems for games.

---

# What is GOAP and How Does It Differ From Other Decision-Making Structures?

GOAP, or Goal-Oriented Action Planning, is an AI decision-making system that focuses on **what** an agent wants to achieve, rather than defining a strict sequence of **how** to achieve it.  

Unlike traditional systems like:
- **Finite State Machines (FSMs)**, which hardcode state transitions,
- or **Behavior Trees**, which are more flexible but still hierarchical and hand-authored,

GOAP uses:
- **Goals**, defining desired world states
- **Actions**, with preconditions and effects
- **Planning**, typically via graph search (e.g., A*) to dynamically build sequences of actions that achieve the goals based on the current state

This leads to behavior that is more **adaptive**, **modular**, and **scalable**, especially in complex environments.

---

# Overview of My GOAP System

A GOAP system typically consists of:
- **Actions**: Modular units of behavior with defined conditions and effects
- **World State**: A set of key-value facts about the environment and agent
- **Goals**: Desired world states the agent wants to reach
- **Planner**: The brain that evaluates all available actions and builds a plan toward the most valuable goal

Below, I break down how each of these is implemented in my system.

---

# Actions

Actions are the core building blocks of GOAP. Each action defines:
- **Preconditions**: What must be true for the action to be valid
- **Effects**: What becomes true after performing the action
- **Cost**: How "expensive" the action is, influencing planning decisions

Example: `ShootEnemiesAction`

```cpp
ShootEnemiesAction::ShootEnemiesAction(IExamInterface* pInterface, AgentMemory* pMemory) : GoapAction(pMemory),
	m_ElapsedTime(0)
{
	m_Preconditions["InDanger"] = true; // Must be in danger

	m_Effects["InDanger"] = false; // Shooting removes the threat

	m_Cost = 0.f; // Low cost, escaping danger is high priority

	m_PLookatBehavior = std::make_unique<LookAt>(&m_TargetInfo);
	m_PLookatBehavior->SetExamInterface(pInterface);
}
```

Actions can include more complex logic (like animation triggers or steering behaviors) during execution.

---

# World State

The world state is a simple fact-based representation of what the agent "knows" or believes about the environment.

Here’s how I build the current world state every update:

```cpp
void GoapAgent::UpdateWorldState()
{
	m_CurrentWorldState.clear();

	m_CurrentWorldState["HasExplored"]			 = false;
	m_CurrentWorldState["InsideHouse"]			 = m_Memory->GetAgentInfo().IsInHouse;
	m_CurrentWorldState["InDanger"]				 = !m_Memory->GetEnemies().empty();
	m_CurrentWorldState["RemembersItems"]		 	 = !m_Memory->GetItems().empty();
	m_CurrentWorldState["HasFreeInventorySpace"] 		 = m_Memory->HasInventorySpace();
	m_CurrentWorldState["HasNeeds"]				 = m_Memory->HasNeeds();
	m_CurrentWorldState["HasNeedsItems"]		 	 = m_Memory->HasNeedsItems();
	m_CurrentWorldState["InPurgeZone"]			 = m_Memory->GetCurrentPurgeZone() != nullptr;
}
```

This state is then used by both the planner and the goals to evaluate what should happen next.

---

# Goals

Goals define **what** the agent wants to achieve — for example, escaping danger or collecting items.

Each goal:
- Has a desired world state (e.g., `"InDanger" = false`)
- Calculates a **priority** based on the current world state

Example: `ShootEnemies` goal

```cpp
ShootEnemies::ShootEnemies() : GoapGoal("ShootEnemies", {{ "InDanger", false }})
{
}

float ShootEnemies::CalculatePriority(const WorldState& worldState) const
{
	return (worldState.at("InDanger") == true) ? 25.f : 0.f; // High priority if in danger
}
```

This allows goals to be dynamically ranked every frame, ensuring the most urgent one is pursued.

---

# The Planner

The planner is the brain of the GOAP system. It takes:
- The current world state
- The desired world state from the highest-priority goal
- The list of available actions

Then it performs a **graph search** (I used A*) to find the lowest-cost sequence of actions that transforms the current state into the desired one.

Key responsibilities of the planner:
- Generate valid action chains based on preconditions/effects
- Minimize cost while achieving the goal
- Adapt to changing world conditions (e.g., when a new threat appears)

This enables flexible and intelligent behavior without hardcoding action sequences.

---

# Conclusion

GOAP has proven to be a powerful system for designing smart and reactive agents. It encourages modularity, reduces hardcoded logic, and results in behaviors that can dynamically adapt to the world around them.

This project helped me better understand not just AI programming but how to architect flexible gameplay systems in C++.