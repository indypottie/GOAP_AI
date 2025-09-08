
#include "GoapGoals.h"



///-------------------------------
/// EXPLORE WORLD GOAL
///-------------------------------
ExploreWorldGoal::ExploreWorldGoal() : GoapGoal("ExploreWorld",{{"HasExplored", true}})
{
}

float ExploreWorldGoal::CalculatePriority(const WorldState& worldState) const
{
	return (worldState.at("HasExplored") == false) ? 1.f : 0.f; // low priority 
}


///-------------------------------
/// AVOID ENEMIES GOAL
///-------------------------------
AvoidEnemies::AvoidEnemies() : GoapGoal("AvoidEnemies" ,{{"InDanger", false}})
{
}

float AvoidEnemies::CalculatePriority(const WorldState& worldState) const
{
	return (worldState.at("InDanger") == true) ? 20.f : 0.f; // high priority 
}



///-------------------------------
/// COLLECT ITEMS GOAL
///-------------------------------
CollectItems::CollectItems() : GoapGoal("CollectItems", {{"RemembersItems", false}})
{
}

float CollectItems::CalculatePriority(const WorldState& worldState) const
{
	if (worldState.at("HasFreeInventorySpace") == false) return 0.f; // no free inventory space, cannot collect items

	return (worldState.at("RemembersItems") == true) ? 10.f : 0.f; // moderate priority	
}



///-------------------------------
/// SHOOT ENEMIES GOAL
///-------------------------------
ShootEnemies::ShootEnemies() : GoapGoal("ShootEnemies", {{ "InDanger", false }})
{
}

float ShootEnemies::CalculatePriority(const WorldState& worldState) const
{
	return (worldState.at("InDanger") == true) ? 25.f : 0.f; // high priority to shoot enemies
}


///-------------------------------
/// USE ITEM GOAL
///-------------------------------
UseItem::UseItem() : GoapGoal("UseItem", {{"HasNeeds", false }})
{
}

float UseItem::CalculatePriority(const WorldState& worldState) const
{
	if (worldState.at("HasNeedsItems") == false) return 0.f; // no items to use for needs

	return (worldState.at("HasNeeds") == true) ? 22.5f : 0.f; // high priority for using items
}


///-------------------------------
/// AVOID PURGE ZONE GOAL
///-------------------------------
AvoidPurgeZone::AvoidPurgeZone() : GoapGoal("AvoidPurgeZone", { {"InPurgeZone", false}})
{
}

float AvoidPurgeZone::CalculatePriority(const WorldState& worldState) const
{
	return (worldState.at("InPurgeZone") == true) ? 30.f : 0.f; // very high priority to avoid purge zones
}