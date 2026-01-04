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

#include "MythicPlusMgr.h"
#include "Player.h"
#include "Map.h"
#include "Creature.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Log.h"
#include "Chat.h"
#include "World.h"
#include "Group.h"

MythicPlusManager* MythicPlusManager::instance()
{
    static MythicPlusManager instance;
    return &instance;
}

void MythicPlusManager::LoadConfiguration()
{
    _enabled = sWorld->getBoolConfig(CONFIG_MYTHICPLUS_ENABLED);
    _currentWeekId = GetCurrentWeekId();
    
    LOG_INFO("server.loading", ">> Loading Mythic+ Configuration...");
    LOG_INFO("server.loading", ">> Mythic+ System: {}", _enabled ? "Enabled" : "Disabled");
    LOG_INFO("server.loading", ">> Current Week ID: {}", _currentWeekId);
}

void MythicPlusManager::CreateKeystone(Player* player, uint32 dungeonId, uint8 level)
{
    if (!player)
        return;

    // Validate dungeon
    if (!IsDungeonEligibleForMythicPlus(dungeonId))
    {
        LOG_ERROR("mythicplus", "Attempted to create keystone for invalid dungeon {}", dungeonId);
        return;
    }

    // Clamp level
    level = std::clamp<uint8>(level, MYTHIC_PLUS_MIN_LEVEL, MYTHIC_PLUS_MAX_LEVEL);

    // Create keystone item
    ItemPosCountVec dest;
    uint32 itemId = ITEM_MYTHIC_KEYSTONE;
    uint8 msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1);
    
    if (msg != EQUIP_ERR_OK)
    {
        player->SendEquipError(msg, nullptr, nullptr, itemId);
        return;
    }

    Item* item = player->StoreNewItem(dest, itemId, true);
    if (!item)
        return;

    // Initialize keystone data
    MythicKeystoneData data;
    data.ownerGuid = player->GetGUID();
    data.dungeonId = dungeonId;
    data.level = level;
    data.depleted = false;
    data.weeklyId = _currentWeekId;
    data.affixes = GenerateAffixesForLevel(level, _currentWeekId);

    // Store data
    _keystoneData[item->GetGUID()] = data;
    SaveKeystoneToDB(item->GetGUID(), &data);

    // Notify player
    ChatHandler(player->GetSession()).PSendSysMessage("You received a Mythic Keystone: {} +{}", 
        MYTHIC_PLUS_TIMERS.at(dungeonId).dungeonName, level);
}

bool MythicPlusManager::UseKeystone(Player* player, Item* keystone)
{
    if (!player || !keystone || !IsValidKeystone(keystone))
        return false;

    auto data = GetKeystoneData(keystone->GetGUID());
    if (!data)
        return false;

    Map* map = player->GetMap();
    if (!map || !map->IsDungeon())
        return false;

    // Check if dungeon matches keystone
    if (map->GetId() != data->dungeonId)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("This keystone is for a different dungeon!");
        return false;
    }

    // Check if player is group leader
    Group* group = player->GetGroup();
    if (!group || group->GetLeaderGUID() != player->GetGUID())
    {
        ChatHandler(player->GetSession()).PSendSysMessage("Only the group leader can activate a keystone!");
        return false;
    }

    // Check if run is already active
    if (IsMapMythicPlus(map))
    {
        ChatHandler(player->GetSession()).PSendSysMessage("A Mythic+ run is already active in this instance!");
        return false;
    }

    // Start the run
    return StartMythicPlusRun(map, data);
}

bool MythicPlusManager::StartMythicPlusRun(Map* map, MythicKeystoneData* keystoneData)
{
    if (!map || !keystoneData)
        return false;

    auto timerData = GetTimerData(keystoneData->dungeonId);
    if (!timerData)
        return false;

    // Create run data
    MythicPlusRunData runData;
    runData.keystoneOwnerGuid = keystoneData->ownerGuid;
    runData.keystoneLevel = keystoneData->level;
    runData.dungeonId = keystoneData->dungeonId;
    runData.affixes = keystoneData->affixes;
    runData.startTime = GameTime::GetGameTime();
    runData.timerDuration = timerData->timerSeconds;
    runData.totalEnemyForces = timerData->enemyForces;
    runData.currentEnemyForces = 0.0f;
    runData.deathCount = 0;
    runData.isActive = true;
    runData.isCompleted = false;
    runData.completionResult = MYTHIC_PLUS_FAILED;

    // Store run data
    _activeRuns[map->GetInstanceId()] = runData;

    // Scale all existing creatures
    auto const& creatures = map->GetAllCreatures();
    for (auto const& pair : creatures)
    {
        if (Creature* creature = pair.second)
        {
            ApplyMythicPlusScaling(creature, keystoneData->level);
            OnCreatureCreate(map, creature);
        }
    }

    // Apply affix effects
    ApplyAffixEffects(map, &runData);

    // Notify players
    BroadcastToInstance(map, "Mythic+ challenge has begun! Timer: " + 
        std::to_string(timerData->timerSeconds / 60) + " minutes");

    LOG_INFO("mythicplus", "Started Mythic+ run in dungeon {} (+{}) for instance {}", 
        keystoneData->dungeonId, keystoneData->level, map->GetInstanceId());

    return true;
}

void MythicPlusManager::EndMythicPlusRun(Map* map, bool success)
{
    if (!map)
        return;

    auto runData = GetRunData(map->GetInstanceId());
    if (!runData || !runData->isActive)
        return;

    runData->isActive = false;
    runData->isCompleted = success;

    if (success)
    {
        // Calculate completion result
        runData->completionResult = CalculateCompletionResult(runData);

        // Give rewards
        GiveCompletionRewards(map, runData);

        // Notify players
        std::string message = "Mythic+ dungeon completed! ";
        switch (runData->completionResult)
        {
            case MYTHIC_PLUS_COMPLETED:
                message += "Keystone upgraded by 1 level!";
                break;
            case MYTHIC_PLUS_COMPLETED_2:
                message += "Keystone upgraded by 2 levels!";
                break;
            case MYTHIC_PLUS_COMPLETED_3:
                message += "Keystone upgraded by 3 levels!";
                break;
            default:
                break;
        }
        BroadcastToInstance(map, message);
    }
    else
    {
        runData->completionResult = MYTHIC_PLUS_FAILED;
        BroadcastToInstance(map, "Mythic+ run failed. Better luck next time!");
    }

    LOG_INFO("mythicplus", "Ended Mythic+ run in instance {}. Success: {}, Result: {}", 
        map->GetInstanceId(), success, runData->completionResult);

    // Cleanup will happen when instance resets
}

void MythicPlusManager::UpdateMythicPlusRun(Map* map, uint32 diff)
{
    if (!map)
        return;

    auto runData = GetRunData(map->GetInstanceId());
    if (!runData || !runData->isActive)
        return;

    uint32 elapsed = GetElapsedTime(runData);
    uint32 remaining = GetRemainingTime(runData);

    // Check if time ran out
    if (remaining == 0)
    {
        EndMythicPlusRun(map, false);
        return;
    }

    // Send periodic updates (every 30 seconds)
    static uint32 updateTimer = 0;
    updateTimer += diff;
    if (updateTimer >= 30000)
    {
        SendTimerUpdate(map, runData);
        SendProgressUpdate(map, runData);
        updateTimer = 0;
    }

    // Update affix effects
    ApplyAffixEffects(map, runData);
}

MythicPlusRunData* MythicPlusManager::GetRunData(uint32 mapInstanceId)
{
    auto itr = _activeRuns.find(mapInstanceId);
    if (itr != _activeRuns.end())
        return &itr->second;
    return nullptr;
}

bool MythicPlusManager::IsMapMythicPlus(Map* map) const
{
    if (!map)
        return false;
    return _activeRuns.find(map->GetInstanceId()) != _activeRuns.end();
}

void MythicPlusManager::AddEnemyForces(Map* map, float forces)
{
    auto runData = GetRunData(map->GetInstanceId());
    if (!runData)
        return;

    runData->currentEnemyForces += forces;
    
    // Clamp to total
    if (runData->currentEnemyForces >= runData->totalEnemyForces)
    {
        runData->currentEnemyForces = runData->totalEnemyForces;
        BroadcastToInstance(map, "All enemies defeated! Defeat the final boss to complete the run!");
    }

    SendProgressUpdate(map, runData);
}

void MythicPlusManager::OnPlayerDeath(Map* map, Player* /*player*/)
{
    auto runData = GetRunData(map->GetInstanceId());
    if (!runData || !runData->isActive)
        return;

    runData->deathCount++;
    
    // Apply death penalty
    uint32 penalty = MYTHIC_PLUS_DEATH_PENALTY_SECONDS * runData->deathCount;
    
    BroadcastToInstance(map, "Player died! Time penalty: -" + std::to_string(penalty) + " seconds");
    SendTimerUpdate(map, runData);
}

void MythicPlusManager::OnCreatureCreate(Map* map, Creature* creature)
{
    if (!creature || !map)
        return;

    auto runData = GetRunData(map->GetInstanceId());
    if (!runData)
        return;

    // Apply scaling
    ApplyMythicPlusScaling(creature, runData->keystoneLevel);
}

void MythicPlusManager::OnCreatureDeath(Map* map, Creature* creature)
{
    if (!creature || !map)
        return;

    auto runData = GetRunData(map->GetInstanceId());
    if (!runData)
        return;

    // Add enemy forces if not a boss
    if (!creature->IsDungeonBoss())
    {
        float forces = GetEnemyForcesForCreature(creature);
        AddEnemyForces(map, forces);
    }
}

void MythicPlusManager::OnBossKilled(Map* map, Creature* boss)
{
    if (!boss || !map)
        return;

    auto runData = GetRunData(map->GetInstanceId());
    if (!runData)
        return;

    // Check if all objectives completed
    if (runData->currentEnemyForces >= runData->totalEnemyForces)
    {
        // This was the final boss - complete the run
        EndMythicPlusRun(map, true);
    }
}

float MythicPlusManager::GetHealthMultiplier(uint8 level, bool isBoss) const
{
    float baseMultiplier = 1.0f + (level * MYTHIC_PLUS_HP_SCALE_PER_LEVEL);
    
    // Tyrannical bonus for bosses
    // Fortified bonus for trash
    // This will be expanded when we implement affix checking
    
    return baseMultiplier;
}

float MythicPlusManager::GetDamageMultiplier(uint8 level, bool isBoss) const
{
    float baseMultiplier = 1.0f + (level * MYTHIC_PLUS_DAMAGE_SCALE_PER_LEVEL);
    return baseMultiplier;
}

void MythicPlusManager::ApplyMythicPlusScaling(Creature* creature, uint8 level)
{
    if (!creature)
        return;

    bool isBoss = creature->IsDungeonBoss();
    
    float healthMult = GetHealthMultiplier(level, isBoss);
    float damageMult = GetDamageMultiplier(level, isBoss);

    // Scale health
    uint32 baseHealth = creature->GetCreateHealth();
    creature->SetMaxHealth(uint32(baseHealth * healthMult));
    creature->SetHealth(creature->GetMaxHealth());

    // Scale damage (stored as custom value for damage calculations)
    // This would need to be integrated into damage calculation systems
    creature->SetFloatValue(UNIT_FIELD_MINDAMAGE, creature->GetFloatValue(UNIT_FIELD_MINDAMAGE) * damageMult);
    creature->SetFloatValue(UNIT_FIELD_MAXDAMAGE, creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE) * damageMult);
}

std::vector<MythicPlusAffix> MythicPlusManager::GenerateAffixesForLevel(uint8 level, uint32 weekId) const
{
    std::vector<MythicPlusAffix> affixes;

    if (level < MYTHIC_PLUS_AFFIXES_LEVEL_4)
        return affixes;

    // Simple rotation system (would be expanded with proper rotation table)
    uint32 rotation = weekId % 12;

    // Level 4+: Fortified/Tyrannical rotation
    if (level >= MYTHIC_PLUS_AFFIXES_LEVEL_4)
    {
        affixes.push_back((rotation % 2 == 0) ? AFFIX_FORTIFIED : AFFIX_TYRANNICAL);
    }

    // Level 7+: Secondary affix
    if (level >= MYTHIC_PLUS_AFFIXES_LEVEL_7)
    {
        MythicPlusAffix secondaryAffixes[] = {
            AFFIX_BOLSTERING, AFFIX_BURSTING, AFFIX_SANGUINE, AFFIX_RAGING,
            AFFIX_VOLCANIC, AFFIX_EXPLOSIVE, AFFIX_QUAKING, AFFIX_GRIEVOUS
        };
        affixes.push_back(secondaryAffixes[(rotation / 2) % 8]);
    }

    // Level 10+: Seasonal affix (placeholder)
    if (level >= MYTHIC_PLUS_AFFIXES_LEVEL_10)
    {
        affixes.push_back(AFFIX_PRIDEFUL);
    }

    return affixes;
}

bool MythicPlusManager::IsDungeonEligibleForMythicPlus(uint32 mapId) const
{
    return MYTHIC_PLUS_TIMERS.find(mapId) != MYTHIC_PLUS_TIMERS.end();
}

MythicPlusTimerData const* MythicPlusManager::GetTimerData(uint32 mapId) const
{
    auto itr = MYTHIC_PLUS_TIMERS.find(mapId);
    if (itr != MYTHIC_PLUS_TIMERS.end())
        return &itr->second;
    return nullptr;
}

float MythicPlusManager::GetEnemyForcesForCreature(Creature* creature) const
{
    if (!creature)
        return 0.0f;

    // Check for custom overrides
    auto itr = _creatureForcesOverrides.find(creature->GetEntry());
    if (itr != _creatureForcesOverrides.end())
        return itr->second;

    // Default calculation based on creature level and type
    // This is a simplified version - would need tuning per dungeon
    float baseForces = 0.5f; // Most trash mobs
    
    if (creature->IsElite())
        baseForces = 2.0f;
    
    if (creature->GetCreatureTemplate()->rank == CREATURE_ELITE_RARE)
        baseForces = 4.0f;

    return baseForces;
}

uint32 MythicPlusManager::GetCurrentWeekId() const
{
    // Calculate week ID based on server start time
    // This is simplified - should use actual game time references
    return (GameTime::GetGameTime() / (7 * DAY));
}

uint32 MythicPlusManager::GetRemainingTime(MythicPlusRunData* runData) const
{
    if (!runData)
        return 0;

    uint32 elapsed = GetElapsedTime(runData);
    uint32 deathPenalty = runData->deathCount * MYTHIC_PLUS_DEATH_PENALTY_SECONDS;
    uint32 totalUsed = elapsed + deathPenalty;

    if (totalUsed >= runData->timerDuration)
        return 0;

    return runData->timerDuration - totalUsed;
}

uint32 MythicPlusManager::GetElapsedTime(MythicPlusRunData* runData) const
{
    if (!runData)
        return 0;

    return GameTime::GetGameTime() - runData->startTime;
}

MythicPlusCompletionResult MythicPlusManager::CalculateCompletionResult(MythicPlusRunData* runData) const
{
    if (!runData)
        return MYTHIC_PLUS_FAILED;

    uint32 elapsed = GetElapsedTime(runData);
    float percent = float(elapsed) / float(runData->timerDuration);

    if (percent <= MYTHIC_PLUS_CHEST_3_TIME_PERCENT)
        return MYTHIC_PLUS_COMPLETED_3;
    else if (percent <= MYTHIC_PLUS_CHEST_2_TIME_PERCENT)
        return MYTHIC_PLUS_COMPLETED_2;
    else if (percent <= MYTHIC_PLUS_CHEST_1_TIME_PERCENT)
        return MYTHIC_PLUS_COMPLETED;
    
    return MYTHIC_PLUS_FAILED;
}

void MythicPlusManager::GiveCompletionRewards(Map* map, MythicPlusRunData* runData)
{
    // This would handle loot distribution, keystone upgrades, etc.
    // Placeholder for now
    LOG_INFO("mythicplus", "Giving Mythic+ rewards for instance {}", map->GetInstanceId());
}

void MythicPlusManager::BroadcastToInstance(Map* map, std::string const& message)
{
    if (!map)
        return;

    auto const& players = map->GetPlayers();
    for (auto const& ref : players)
    {
        if (Player* player = ref.GetSource())
        {
            ChatHandler(player->GetSession()).PSendSysMessage(message.c_str());
        }
    }
}

// Stub implementations for remaining methods
void MythicPlusManager::ApplyAffixEffects(Map* /*map*/, MythicPlusRunData* /*runData*/) { }
void MythicPlusManager::SendTimerUpdate(Map* /*map*/, MythicPlusRunData* /*runData*/) { }
void MythicPlusManager::SendProgressUpdate(Map* /*map*/, MythicPlusRunData* /*runData*/) { }
void MythicPlusManager::LoadKeystonesFromDB() { }
void MythicPlusManager::SaveKeystoneToDB(ObjectGuid /*keystoneGuid*/, MythicKeystoneData const* /*data*/) { }
void MythicPlusManager::DeleteKeystoneFromDB(ObjectGuid /*keystoneGuid*/) { }
MythicKeystoneData* MythicPlusManager::GetKeystoneData(ObjectGuid /*keystoneGuid*/) { return nullptr; }
bool MythicPlusManager::IsValidKeystone(Item* /*item*/) const { return false; }
std::vector<MythicPlusAffix> MythicPlusManager::GetWeeklyAffixes(uint8 /*keystoneLevel*/) const { return {}; }
bool MythicPlusManager::HasAffix(MythicPlusRunData* /*runData*/, MythicPlusAffix /*affix*/) const { return false; }
void MythicPlusManager::UpgradeKeystone(Item* /*keystone*/, uint8 /*levels*/) { }
void MythicPlusManager::DepleteKeystone(Item* /*keystone*/) { }
void MythicPlusManager::RestoreKeystone(Item* /*keystone*/) { }
uint32 MythicPlusManager::GetItemLevelForKeystoneLevel(uint8 /*level*/) const { return 0; }
void MythicPlusManager::OnWeeklyReset() { }
float MythicPlusManager::GetCompletionPercent(MythicPlusRunData* /*runData*/) const { return 0.0f; }
void MythicPlusManager::SendAffixInfo(Player* /*player*/, MythicPlusRunData* /*runData*/) { }
void MythicPlusManager::UpdateInstanceDifficulty(Map* /*map*/, uint8 /*level*/) { }
void MythicPlusManager::CleanupAfterRun(Map* /*map*/) { }
