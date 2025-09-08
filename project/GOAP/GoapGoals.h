#pragma once
#include "WorldState.h"

class GoapGoal
{
public:
    GoapGoal(std::string name, WorldState desiredState) : m_Name(std::move(name)) ,m_DesiredState(std::move(desiredState)) {}
    virtual ~GoapGoal() = default;

    const WorldState& GetDesiredState() const { return m_DesiredState; }
    const std::string& GetName() const { return m_Name; }

    virtual float CalculatePriority(const WorldState& worldState) const = 0;

private:
    std::string m_Name;
    WorldState m_DesiredState;
};


class ExploreWorldGoal final : public GoapGoal
{
public:
    ExploreWorldGoal();

    float CalculatePriority(const WorldState& worldState) const override;
};


class AvoidEnemies final : public GoapGoal
{
public:
    AvoidEnemies();

    float CalculatePriority(const WorldState& worldState) const override;
};



class CollectItems final : public GoapGoal
{
public:
    CollectItems();

    float CalculatePriority(const WorldState& worldState) const override;
};


class UseItem final : public GoapGoal
{
public:
    UseItem();

    float CalculatePriority(const WorldState& worldState) const override;
};


class ShootEnemies final : public GoapGoal
{
public:
    ShootEnemies();

    float CalculatePriority(const WorldState& worldState) const override;
};


class AvoidPurgeZone final : public GoapGoal
{
public:
    AvoidPurgeZone();

    float CalculatePriority(const WorldState& worldState) const override;
};