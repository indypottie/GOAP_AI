#pragma once

#include <set>

#include "IExamInterface.h"
#include "Exam_HelperStructs.h"
#include <vector>



struct MemoryStats
{
    int NumLootableHouses       = 0;
    int NumKnownHouses          = 0;
    int NumKnownEnemies         = 0;
    int NumKnownItems           = 0;
    int NumKnownPurgeZones      = 0;
};


struct TimedEnemyInfo : public EnemyInfo
{
    float LastSeenTime = 0.f;

    TimedEnemyInfo() = default;

    TimedEnemyInfo(const EnemyInfo& enemy, float lastSeen)
        : EnemyInfo(enemy), LastSeenTime(lastSeen)
    {
    }
};

struct ExploredTile
{
    Elite::Vector2 Position;
    float LastVisitTime = 0.f;
};

class AgentMemory
{
public:
    AgentMemory(IExamInterface* pInterface, float updateInterval = 0.5f);

    void Update(float deltaTime);

    // Accessors (for persistent memories)
    const std::vector<HouseInfo>& GetHouses() const;
    const std::vector<ItemInfo>& GetItems() const;
    const std::vector<PurgeZoneInfo>& GetPurgeZones() const;
    const std::vector<TimedEnemyInfo>& GetEnemies() const;

    const AgentInfo& GetAgentInfo() const { return m_AgentInfo; }

    const ItemInfo* GetClosestItemOfType(eItemType type) const;
	ItemInfo* GetClosestItem();
    const EnemyInfo* GetClosestEnemy() const;

    void ForgetEnemy(UINT enemyHash);

    bool HasNeeds() const;

    const std::unordered_map<UINT, ItemInfo>& GetInventory() const;

	bool HasInventorySpace() const;

    bool HasVisitedHouse(const Elite::Vector2& center, float threshold = 5.f) const;
    void MarkHouseAsVisited(const Elite::Vector2& center);
    const std::vector<HouseInfo>& GetLootableHouses() const;

    const FOVStats& GetLastFovStats() const;
    const FOVStats& GetCurrentFovStats() const;
    const MemoryStats& GetMemoryStats() const { return m_MemoryStats; }

    const HouseInfo* GetClosestLootableHouse() const;
    bool HasLootableHouses() const;

    void MarkPositionExplored(const Elite::Vector2& pos);
    Elite::Vector2 GetLeastRecentlyVisitedPosition() const;

    std::vector<ExploredTile> GetExploredTiles() const { return m_ExploredTiles; }
    Elite::Vector2 GetUnvisitedArea(float minDistance, const Elite::Vector2& currentPos, float recentThresholdTime) const;

    const PurgeZoneInfo* GetCurrentPurgeZone() const;

    // wrapper for interface functions (to maintain consistency)

	//INVENTORY
	bool Inventory_AddItem(ItemInfo item);
    bool Inventory_UseItem(UINT slotId) const;
    bool Inventory_RemoveItem(UINT slotId);
    bool Inventory_GetItem(UINT slotId, ItemInfo& item) const;
    UINT Inventory_GetCapacity() const;

    //ITEMS
    bool GrabNearestItem(ItemInfo& item);
    bool GrabItem(const ItemInfo& item);
    bool DestroyItem(const ItemInfo& item);


    bool HasNeedsItems() const; // return weather or not there are items in inventory that can be used to satisfy agent needs (health, energy)

    // added invnentory functions
    bool HasGun() const;

private:
    void UpdateAgentInfo();
    void RefreshFOVEntities();
    void UpdateMemory();

    void CleanupOldEnemies(float currentTime);

    UINT m_InventoryFreeSpace = 5;
	const UINT INVENTORY_CAPACITY = 5; // Default inventory capacity


    IExamInterface* m_pInterface;

    float m_UpdateInterval;
    float m_ElapsedTime;

    FOVStats m_LastFOVStats;
    MemoryStats m_MemoryStats;

    AgentInfo m_AgentInfo;

    // Current frame FOV info (temporary)
    std::vector<HouseInfo> m_Houses;
    std::vector<EnemyInfo> m_Enemies;
    std::vector<ItemInfo> m_Items;
    std::vector<PurgeZoneInfo> m_PurgeZones;

    // Persistent memories:
    std::vector<HouseInfo> m_LootableHouses;
    std::vector<Elite::Vector2> m_VisitedHouses;

    std::vector<HouseInfo> m_MemoryHouses;
    std::vector<ItemInfo> m_MemoryItems;
    std::vector<PurgeZoneInfo> m_MemoryPurgeZones;

    std::vector<TimedEnemyInfo> m_MemoryEnemies;

    std::unordered_map<UINT, ItemInfo> m_Inventory; // key: slotId, value: item
    std::set<UINT> m_FreeSlots; // free slots IDs available

    std::vector<ExploredTile> m_ExploredTiles;

    float m_TotalTime = 0.f;
    const float m_EnemyForgetTime{ 10.f }; // seconds to forget unseen enemies

    bool m_HasNeedsItems = false; // flag to indicate if there are items in inventory that can satisfy agent needs
};
