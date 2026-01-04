/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ACORE_MYTHICPLUS_MGR_H
#define ACORE_MYTHICPLUS_MGR_H

#include "MythicPlus.h"
#include "ObjectGuid.h"
#include <map>
#include <memory>
#include <vector>

class Player;
class Map;
class Creature;
class Item;

class MythicPlusManager
{
private:
    MythicPlusManager() = default;
    ~MythicPlusManager() = default;

public:
    static MythicPlusManager* instance();

    // Keystone Management
    void CreateKeystone(Player* player, uint32 dungeonId, uint8 level);
    bool UseKeystone(Player* player, Item* keystone);
    bool IsValidKeystone(Item* item) const;
    MythicKeystoneData* GetKeystoneData(ObjectGuid keystoneGuid);
    void UpgradeKeystone(Item* keystone, uint8 levels);
    void DepleteKeystone(Item* keystone);
    void RestoreKeystone(Item* keystone);

    // Run Management
    bool StartMythicPlusRun(Map* map, MythicKeystoneData* keystoneData);
    void EndMythicPlusRun(Map* map, bool success);
    void UpdateMythicPlusRun(Map* map, uint32 diff);
    MythicPlusRunData* GetRunData(uint32 mapInstanceId);
    bool IsMapMythicPlus(Map* map) const;
    
    // Progress Tracking
    void AddEnemyForces(Map* map, float forces);
    void OnPlayerDeath(Map* map, Player* player);
    void OnCreatureCreate(Map* map, Creature* creature);
    void OnCreatureDeath(Map* map, Creature* creature);
    void OnBossKilled(Map* map, Creature* boss);
    
    // Scaling
    float GetHealthMultiplier(uint8 level, bool isBoss) const;
    float GetDamageMultiplier(uint8 level, bool isBoss) const;
    void ApplyMythicPlusScaling(Creature* creature, uint8 level);
    
    // Affixes
    std::vector<MythicPlusAffix> GetWeeklyAffixes(uint8 keystoneLevel) const;
    std::vector<MythicPlusAffix> GenerateAffixesForLevel(uint8 level, uint32 weekId) const;
    bool HasAffix(MythicPlusRunData* runData, MythicPlusAffix affix) const;
    void ApplyAffixEffects(Map* map, MythicPlusRunData* runData);
    
    // Timer Management
    uint32 GetRemainingTime(MythicPlusRunData* runData) const;
    uint32 GetElapsedTime(MythicPlusRunData* runData) const;
    float GetCompletionPercent(MythicPlusRunData* runData) const;
    MythicPlusCompletionResult CalculateCompletionResult(MythicPlusRunData* runData) const;
    
    // Dungeon Configuration
    bool IsDungeonEligibleForMythicPlus(uint32 mapId) const;
    MythicPlusTimerData const* GetTimerData(uint32 mapId) const;
    float GetEnemyForcesForCreature(Creature* creature) const;
    
    // Weekly Reset
    uint32 GetCurrentWeekId() const;
    void OnWeeklyReset();
    
    // Rewards
    uint32 GetItemLevelForKeystoneLevel(uint8 level) const;
    void GiveCompletionRewards(Map* map, MythicPlusRunData* runData);
    
    // Database
    void LoadKeystonesFromDB();
    void SaveKeystoneToDB(ObjectGuid keystoneGuid, MythicKeystoneData const* data);
    void DeleteKeystoneFromDB(ObjectGuid keystoneGuid);
    
    // Configuration
    void LoadConfiguration();
    bool IsEnabled() const { return _enabled; }
    void SetEnabled(bool enabled) { _enabled = enabled; }

private:
    // Internal helpers
    void SendTimerUpdate(Map* map, MythicPlusRunData* runData);
    void SendAffixInfo(Player* player, MythicPlusRunData* runData);
    void SendProgressUpdate(Map* map, MythicPlusRunData* runData);
    void BroadcastToInstance(Map* map, std::string const& message);
    void UpdateInstanceDifficulty(Map* map, uint8 level);
    void CleanupAfterRun(Map* map);

    // Data storage
    std::map<ObjectGuid, MythicKeystoneData> _keystoneData;
    std::map<uint32, MythicPlusRunData> _activeRuns; // key: map instance id
    std::map<uint32, std::vector<MythicPlusAffix>> _weeklyAffixRotation;
    std::map<uint32, float> _creatureForcesOverrides; // For custom forces per creature
    
    bool _enabled;
    uint32 _currentWeekId;
};

#define sMythicPlusMgr MythicPlusManager::instance()

#endif // ACORE_MYTHICPLUS_MGR_H
