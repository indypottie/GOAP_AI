#include "../stdafx.h"
#include "AgentMemory.h"

#include <ranges>
#include <utility>

#include "IExamInterface.h"

AgentMemory::AgentMemory(IExamInterface* pInterface, float updateInterval)
    : m_pInterface(pInterface)
    , m_UpdateInterval(updateInterval)
    , m_ElapsedTime(0.f)
    , m_LastFOVStats{}
{
    m_LastFOVStats = m_pInterface->FOV_GetStats();
    RefreshFOVEntities();
}

void AgentMemory::Update(float deltaTime)
{
    m_TotalTime += deltaTime;
    m_ElapsedTime += deltaTime;

    UpdateAgentInfo();

    if (m_ElapsedTime < m_UpdateInterval)
        return;

    m_ElapsedTime = 0.f;

    const FOVStats currentStats = m_pInterface->FOV_GetStats();
    if (currentStats.NumHouses != m_LastFOVStats.NumHouses ||
        currentStats.NumEnemies != m_LastFOVStats.NumEnemies ||
        currentStats.NumItems != m_LastFOVStats.NumItems ||
        currentStats.NumPurgeZones != m_LastFOVStats.NumPurgeZones)
    {
        m_LastFOVStats = currentStats;
        RefreshFOVEntities();
        UpdateMemory();
    }

    CleanupOldEnemies(m_TotalTime);
}



void AgentMemory::RefreshFOVEntities()
{
    m_Houses     = m_pInterface->GetHousesInFOV();
    m_Enemies    = m_pInterface->GetEnemiesInFOV();
    m_Items      = m_pInterface->GetItemsInFOV();
    m_PurgeZones = m_pInterface->GetPurgeZonesInFOV();
}

void AgentMemory::UpdateMemory()
{
    // Add new houses/items/purge zones if unseen
    for (const auto& house : m_Houses)
    {
        auto it = std::ranges::find_if(m_MemoryHouses,
                                       [&](const HouseInfo& h) { return h.Center == house.Center; });

        if (it == m_MemoryHouses.end())
        {
            m_MemoryHouses.push_back(house);
            m_LootableHouses.push_back(house); // also mark as lootable

            m_MemoryStats.NumKnownHouses    = static_cast<int>(m_VisitedHouses.size());
            m_MemoryStats.NumLootableHouses = static_cast<int>(m_LootableHouses.size());
        }
    }

    for (const auto& item : m_Items)
    {
        auto it = std::ranges::find_if(m_MemoryItems,
                                       [&](const ItemInfo& i) { return i.ItemHash == item.ItemHash; });
        if (it == m_MemoryItems.end())
        {
            m_MemoryItems.push_back(item);
            m_MemoryStats.NumKnownItems = static_cast<int>(m_MemoryItems.size());
        }

    }

    for (const auto& zone : m_PurgeZones)
    {
        auto it = std::ranges::find_if(m_MemoryPurgeZones,
                                       [&](const PurgeZoneInfo& z) { return z.ZoneHash == zone.ZoneHash; });
        if (it == m_MemoryPurgeZones.end())
        {
            m_MemoryPurgeZones.push_back(zone);
            m_MemoryStats.NumKnownPurgeZones = static_cast<int>(m_MemoryPurgeZones.size());
        }

    }

    // Update or add enemies with last seen time
    float now = m_TotalTime;

    for (const auto& enemy : m_Enemies)
    {
        auto it = std::ranges::find_if(m_MemoryEnemies,
                                       [&](const TimedEnemyInfo& e) { return e.EnemyHash == enemy.EnemyHash; });

        if (it != m_MemoryEnemies.end())
        {
            *it = TimedEnemyInfo(enemy, now);
            it->LastSeenTime = now;
        }
        else
        {
            TimedEnemyInfo newEnemy(enemy, now);
            newEnemy.LastSeenTime = now;
            m_MemoryEnemies.push_back(newEnemy);

            m_MemoryStats.NumKnownEnemies = static_cast<int>(m_MemoryEnemies.size());

        }
    }




}

void AgentMemory::CleanupOldEnemies(float currentTime)
{
    auto it = std::ranges::remove_if(m_MemoryEnemies,
                                     [&](const TimedEnemyInfo& enemy)
                                     {
	                                     return (currentTime - enemy.LastSeenTime) > m_EnemyForgetTime;
                                     }).begin();

    m_MemoryEnemies.erase(it, m_MemoryEnemies.end());
}

bool AgentMemory::HasNeedsItems() const
{
    for (const auto& item : m_Inventory | std::views::values)
    {
        if (item.Type == eItemType::MEDKIT || item.Type == eItemType::FOOD) return true; // has health or food item
    }

    return false; // no needs items found
}

void AgentMemory::UpdateAgentInfo()
{
    m_AgentInfo = m_pInterface->Agent_GetInfo();
}

const std::vector<HouseInfo>& AgentMemory::GetHouses() const
{
    return m_MemoryHouses;
}

const std::vector<TimedEnemyInfo>& AgentMemory::GetEnemies() const
{
    return m_MemoryEnemies;
}

const std::vector<ItemInfo>& AgentMemory::GetItems() const
{
    return m_MemoryItems;
}

const std::vector<PurgeZoneInfo>& AgentMemory::GetPurgeZones() const
{
    return m_MemoryPurgeZones;
}

const ItemInfo* AgentMemory::GetClosestItemOfType(eItemType type) const
{
    const ItemInfo* closestItem = nullptr;
    float minDistSq = FLT_MAX;

    for (const auto& item : m_MemoryItems)
    {
        if (item.Type != type)
            continue;

        const float distSq = Elite::DistanceSquared(m_AgentInfo.Position, item.Location);
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            closestItem = &item;
        }
    }

    return closestItem;
}

ItemInfo* AgentMemory::GetClosestItem()
{
	ItemInfo* closestItem = nullptr;
    float minDistSq = FLT_MAX;

    for (auto& item : m_MemoryItems)
    {
        const float distSq = Elite::DistanceSquared(m_AgentInfo.Position, item.Location);

        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            closestItem = &item;
        }
    }

    return closestItem;
}

const EnemyInfo* AgentMemory::GetClosestEnemy() const
{
    const TimedEnemyInfo* closestEnemy = nullptr;
    float minDistSq = FLT_MAX;

    for (const auto& enemy : m_MemoryEnemies)
    {
        const float distSq = Elite::DistanceSquared(m_AgentInfo.Position, enemy.Location);
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            closestEnemy = &enemy;
        }
    }

    return closestEnemy;
}

const std::unordered_map<UINT, ItemInfo>& AgentMemory::GetInventory() const
{
    return m_Inventory;
}

bool AgentMemory::HasInventorySpace() const
{
    return (m_InventoryFreeSpace > 0);
}

bool AgentMemory::HasVisitedHouse(const Elite::Vector2& center, float threshold) const
{
    for (const auto& visited : m_VisitedHouses)
    {
        if (Elite::DistanceSquared(visited, center) < threshold * threshold)
            return true;
    }
    return false;
}

void AgentMemory::MarkHouseAsVisited(const Elite::Vector2& center)
{
    if (HasVisitedHouse(center))
        return;

    m_VisitedHouses.push_back(center);

    // Remove from lootable list
    std::erase_if(m_LootableHouses,
                  [&](const HouseInfo& h) {
	                  return Elite::DistanceSquared(h.Center, center) < 5.f * 5.f;
                  });
}

const std::vector<HouseInfo>& AgentMemory::GetLootableHouses() const
{
    return m_LootableHouses;
}

const FOVStats& AgentMemory::GetLastFovStats() const
{
    return m_LastFOVStats;
}

const FOVStats& AgentMemory::GetCurrentFovStats() const
{
    return m_pInterface->FOV_GetStats();
}

const HouseInfo* AgentMemory::GetClosestLootableHouse() const
{
    const HouseInfo* closest = nullptr;
    float minDistSq = FLT_MAX;

    for (const auto& house : m_LootableHouses)
    {
        float distSq = Elite::DistanceSquared(m_AgentInfo.Position, house.Center);
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            closest = &house;
        }
    }

    return closest;
}

bool AgentMemory::HasLootableHouses() const
{
    return !m_LootableHouses.empty();
}

void AgentMemory::MarkPositionExplored(const Elite::Vector2& pos)
{
    constexpr float MinDistance = 10.f;

    // Check if already close to a known tile
    for (auto& tile : m_ExploredTiles)
    {
        if (Elite::DistanceSquared(tile.Position, pos) < MinDistance * MinDistance)
        {
            tile.LastVisitTime = m_TotalTime;
            return;
        }
    }

    // Else add new tile
    m_ExploredTiles.push_back({ pos, m_TotalTime });
}

Elite::Vector2 AgentMemory::GetLeastRecentlyVisitedPosition() const
{
    if (m_ExploredTiles.empty())
        return {};

    return std::ranges::min_element(m_ExploredTiles,
                                    [](const auto& a, const auto& b) {
	                                    return a.LastVisitTime < b.LastVisitTime;
                                    })->Position;
}

Elite::Vector2 AgentMemory::GetUnvisitedArea(float minDistance, const Elite::Vector2& currentPos, float recentThresholdTime) const
{
    std::random_device rd;
    std::default_random_engine gen(rd());
    std::uniform_real_distribution<float> distX(-m_pInterface->World_GetInfo().Dimensions.x / 5.f, m_pInterface->World_GetInfo().Dimensions.x / 5.f);
    std::uniform_real_distribution<float> distY(-m_pInterface->World_GetInfo().Dimensions.y / 5.f, m_pInterface->World_GetInfo().Dimensions.y / 5.f);

    for (int attempts = 0; attempts < 50; ++attempts)
    {
        Elite::Vector2 candidate = { distX(gen), distY(gen) };

        bool tooClose = false;
        for (const auto& tile : m_ExploredTiles)
        {
            // Skip tiles visited very recently
            if (m_TotalTime - tile.LastVisitTime < recentThresholdTime)
            {
                if (Elite::DistanceSquared(tile.Position, candidate) < minDistance * minDistance)
                {
                    tooClose = true;
                    break;
                }
            }
        }

        if (!tooClose)
            return candidate;
    }

    // Fallback: return a random point even if all were too close
    return { distX(gen), distY(gen) };
}

const PurgeZoneInfo* AgentMemory::GetCurrentPurgeZone() const
{
    for (const auto& zone : m_PurgeZones)
    {
        float distance = Elite::Distance(m_AgentInfo.Position, zone.Center);
        if (distance < zone.Radius)
            return &zone;
    }

    // If none match in FOV, fallback to memory zones 
    for (const auto& zone : m_MemoryPurgeZones)
    {
        float distance = Elite::Distance(m_AgentInfo.Position, zone.Center);
        if (distance < zone.Radius)
            return &zone;
    }

    return nullptr;
}

bool AgentMemory::Inventory_AddItem(ItemInfo item)
{
    if (!HasInventorySpace())
        return false;

    // Use the lowest free slot if available, else assign the next new slot
    UINT slotId;
    if (!m_FreeSlots.empty()) {
        slotId = *m_FreeSlots.begin();
        m_FreeSlots.erase(m_FreeSlots.begin());
    }
    else {
        slotId = static_cast<UINT>(m_Inventory.size() + m_FreeSlots.size());
    }
    
    m_pInterface->GrabNearestItem(item);

    if (m_pInterface->Inventory_AddItem(slotId, item)) {
        m_Inventory[slotId] = item;
        --m_InventoryFreeSpace;

        // Remove from memory
        std::erase_if(m_MemoryItems, [&](const ItemInfo& i) {
            return i.ItemHash == item.ItemHash;
            });

        if (item.Type == eItemType::GARBAGE)
        {
	        // if garbage immediately remove it from inventory
            Inventory_RemoveItem(slotId);
        }

        return true;
    }

    // On failure, return the slot to pool
    m_FreeSlots.insert(slotId);
    return false;
}

void AgentMemory::ForgetEnemy(UINT enemyHash)
{
    std::erase_if(m_MemoryEnemies, [&](const TimedEnemyInfo& enemy)
        {
            return std::cmp_equal(enemy.EnemyHash, enemyHash);
        });

    // Optionally update stats
    m_MemoryStats.NumKnownEnemies = static_cast<int>(m_MemoryEnemies.size());
}

bool AgentMemory::HasNeeds() const
{
    if (m_AgentInfo.Energy < 7.5f)  return true; // needs energy
    if (m_AgentInfo.Health < 7.5f)  return true; // needs health

    return false; // no needs
}

bool AgentMemory::Inventory_UseItem(UINT slotId) const
{
    return m_pInterface->Inventory_UseItem(slotId);
}

bool AgentMemory::Inventory_RemoveItem(UINT slotId)
{
    if (!m_pInterface->Inventory_RemoveItem(slotId))
        return false;

    auto it = m_Inventory.find(slotId);

    if (it != m_Inventory.end()) 
    {
        m_Inventory.erase(it);
        ++m_InventoryFreeSpace;
        m_FreeSlots.insert(slotId);
        return true;
    }

    return false;
}

bool AgentMemory::Inventory_GetItem(UINT slotId, ItemInfo& item) const
{
    return m_pInterface->Inventory_GetItem(slotId, item);
}
