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

#ifndef ACORE_MYTHICPLUS_H
#define ACORE_MYTHICPLUS_H

#include "Common.h"
#include "ObjectGuid.h"
#include "TaskScheduler.h"
#include <map>
#include <vector>

class Player;
class Map;
class Creature;
class GameObject;

// Mythic+ Keystone Levels
constexpr uint8 MYTHIC_PLUS_MIN_LEVEL = 2;
constexpr uint8 MYTHIC_PLUS_MAX_LEVEL = 30;
constexpr uint8 MYTHIC_PLUS_AFFIXES_LEVEL_4 = 4;   // First affix tier
constexpr uint8 MYTHIC_PLUS_AFFIXES_LEVEL_7 = 7;   // Second affix tier
constexpr uint8 MYTHIC_PLUS_AFFIXES_LEVEL_10 = 10; // Seasonal affix

// Mythic+ Scaling Constants
constexpr float MYTHIC_PLUS_HP_SCALE_PER_LEVEL = 0.08f;     // +8% HP per level
constexpr float MYTHIC_PLUS_DAMAGE_SCALE_PER_LEVEL = 0.08f; // +8% damage per level
constexpr float MYTHIC_PLUS_HEALTH_REGEN_SCALE = 1.5f;      // OOC health regen multiplier

// Death Penalty
constexpr uint32 MYTHIC_PLUS_DEATH_PENALTY_SECONDS = 5; // -5 seconds per death

// Chest Rewards Thresholds
constexpr float MYTHIC_PLUS_CHEST_3_TIME_PERCENT = 0.60f; // +3 if completed in 60% of time
constexpr float MYTHIC_PLUS_CHEST_2_TIME_PERCENT = 0.80f; // +2 if completed in 80% of time
constexpr float MYTHIC_PLUS_CHEST_1_TIME_PERCENT = 1.00f; // +1 if completed in 100% of time

// Mythic+ Completion States
enum MythicPlusCompletionResult : uint8
{
    MYTHIC_PLUS_FAILED          = 0,
    MYTHIC_PLUS_COMPLETED       = 1,
    MYTHIC_PLUS_COMPLETED_2     = 2,
    MYTHIC_PLUS_COMPLETED_3     = 3,
    MYTHIC_PLUS_MAX_RESULT
};

// Mythic+ Affixes
enum MythicPlusAffix : uint8
{
    AFFIX_NONE              = 0,

    // Tier 1 Affixes (Level 4+)
    AFFIX_FORTIFIED         = 1,  // Non-boss enemies have 20% more health and inflict up to 30% increased damage
    AFFIX_TYRANNICAL        = 2,  // Boss enemies have 40% more health and inflict up to 15% increased damage

    // Tier 2 Affixes (Level 7+)
    AFFIX_BOLSTERING        = 3,  // When any non-boss enemy dies, its death cry empowers nearby allies, increasing their damage and health by 20%
    AFFIX_BURSTING          = 4,  // When slain, non-boss enemies explode, causing all players to suffer damage over 4 sec. This effect stacks
    AFFIX_INSPIRING         = 5,  // Some non-boss enemies have an inspiring presence, periodically granting their allies immunity to crowd control
    AFFIX_RAGING            = 6,  // Non-boss enemies enrage at 30% health remaining, dealing 50% increased damage until defeated
    AFFIX_SANGUINE          = 7,  // When slain, non-boss enemies leave behind a pool of ichor that heals their allies and damages players
    AFFIX_SPITEFUL          = 8,  // Fiends rise from the corpses of non-boss enemies and pursue random players
    AFFIX_VOLCANIC          = 9,  // While in combat, enemies periodically cause gouts of flame to erupt beneath the feet of distant players
    AFFIX_EXPLOSIVE         = 10, // While in combat, enemies periodically summon Explosive Orbs that will detonate if not destroyed
    AFFIX_QUAKING           = 11, // Periodically, all players emit a shockwave, inflicting damage and interrupting nearby allies
    AFFIX_GRIEVOUS          = 12, // When injured below 90% health, players are afflicted with a persistent injury
    AFFIX_NECROTIC          = 13, // All enemies' melee attacks apply a stacking damage over time effect and healing reduction
    AFFIX_STORMING          = 14, // While in combat, enemies periodically summon damaging whirlwinds

    // Tier 3 / Seasonal Affixes (Level 10+)
    AFFIX_PRIDEFUL          = 15, // Players are periodically afflicted with Pride, forcing them to contend with their own arrogance
    AFFIX_TORMENTED         = 16, // Servants of the Jailer can be found throughout the dungeon and grant powerful boons when defeated
    AFFIX_INFERNAL          = 17, // Infernal Beacons appear throughout the dungeon
    AFFIX_ENCRYPTED         = 18, // Enemies throughout the dungeon possess relics of the First Ones
    AFFIX_SHROUDED          = 19, // Nathrezim infiltrators have been placed throughout the dungeon

    AFFIX_MAX
};

// Mythic+ Dungeon IDs
enum MythicPlusDungeonId : uint16
{
    // WotLK Dungeons
    DUNGEON_UTGARDE_KEEP            = 574,
    DUNGEON_NEXUS                   = 576,
    DUNGEON_AZJOL_NERUB             = 601,
    DUNGEON_AHN_KAHET               = 619,
    DUNGEON_DRAK_THARON             = 600,
    DUNGEON_VIOLET_HOLD             = 608,
    DUNGEON_GUNDRAK                 = 604,
    DUNGEON_HALLS_OF_STONE          = 599,
    DUNGEON_HALLS_OF_LIGHTNING      = 602,
    DUNGEON_OCULUS                  = 578,
    DUNGEON_UTGARDE_PINNACLE        = 575,
    DUNGEON_CULLING_OF_STRATHOLME   = 595,
    DUNGEON_TRIAL_OF_CHAMPION       = 650,
    DUNGEON_FORGE_OF_SOULS          = 632,
    DUNGEON_PIT_OF_SARON            = 658,
    DUNGEON_HALLS_OF_REFLECTION     = 668,
};

// Mythic+ Keystone Item Entry (this would be a custom item)
constexpr uint32 ITEM_MYTHIC_KEYSTONE = 138019; // Custom item ID for keystones

// Mythic+ Timer Data (in seconds)
struct MythicPlusTimerData
{
    uint32 mapId;
    uint32 timerSeconds;          // Base timer for +2
    float enemyForces;            // Total % of trash needed (usually 100%)
    std::string dungeonName;
};

// Global timer data for all dungeons
static const std::map<uint32, MythicPlusTimerData> MYTHIC_PLUS_TIMERS =
{
    // Dungeon MapId              Timer   Forces  Name
    { DUNGEON_UTGARDE_KEEP,       { 574,  1800,   100.0f, "Utgarde Keep" } },
    { DUNGEON_NEXUS,              { 576,  1980,   100.0f, "The Nexus" } },
    { DUNGEON_AZJOL_NERUB,        { 601,  1620,   100.0f, "Azjol-Nerub" } },
    { DUNGEON_AHN_KAHET,          { 619,  1920,   100.0f, "Ahn'kahet: The Old Kingdom" } },
    { DUNGEON_DRAK_THARON,        { 600,  1980,   100.0f, "Drak'Tharon Keep" } },
    { DUNGEON_VIOLET_HOLD,        { 608,  1500,   100.0f, "The Violet Hold" } },
    { DUNGEON_GUNDRAK,            { 604,  1860,   100.0f, "Gundrak" } },
    { DUNGEON_HALLS_OF_STONE,     { 599,  1920,   100.0f, "Halls of Stone" } },
    { DUNGEON_HALLS_OF_LIGHTNING, { 602,  2040,   100.0f, "Halls of Lightning" } },
    { DUNGEON_OCULUS,             { 578,  2100,   100.0f, "The Oculus" } },
    { DUNGEON_UTGARDE_PINNACLE,   { 575,  2040,   100.0f, "Utgarde Pinnacle" } },
    { DUNGEON_CULLING_OF_STRATHOLME, { 595, 1500, 100.0f, "The Culling of Stratholme" } },
    { DUNGEON_TRIAL_OF_CHAMPION,  { 650,  900,    100.0f, "Trial of the Champion" } },
    { DUNGEON_FORGE_OF_SOULS,     { 632,  1200,   100.0f, "Forge of Souls" } },
    { DUNGEON_PIT_OF_SARON,       { 658,  1620,   100.0f, "Pit of Saron" } },
    { DUNGEON_HALLS_OF_REFLECTION,{ 668,  1500,   100.0f, "Halls of Reflection" } },
};

// Mythic+ Keystone Data
struct MythicKeystoneData
{
    ObjectGuid ownerGuid;
    uint32 dungeonId;
    uint8 level;
    std::vector<MythicPlusAffix> affixes;
    bool depleted;
    uint32 weeklyId;  // Reset every week

    MythicKeystoneData() : dungeonId(0), level(2), depleted(false), weeklyId(0) {}
};

// Mythic+ Run Data
struct MythicPlusRunData
{
    ObjectGuid keystoneOwnerGuid;
    uint8 keystoneLevel;
    uint32 dungeonId;
    std::vector<MythicPlusAffix> affixes;
    
    uint32 startTime;          // Server time when started
    uint32 timerDuration;      // Total time allowed (in seconds)
    uint32 deathCount;         // Number of deaths
    
    float currentEnemyForces;  // Current trash % killed
    float totalEnemyForces;    // Total trash % needed (usually 100%)
    
    bool isActive;
    bool isCompleted;
    MythicPlusCompletionResult completionResult;

    MythicPlusRunData() : keystoneLevel(2), dungeonId(0), startTime(0), timerDuration(0),
                          deathCount(0), currentEnemyForces(0.0f), totalEnemyForces(100.0f),
                          isActive(false), isCompleted(false), completionResult(MYTHIC_PLUS_FAILED) {}
};

// Affix Behavior Interface
struct AffixBehavior
{
    virtual ~AffixBehavior() = default;
    virtual void OnCreatureCreate(Creature* creature, MythicPlusRunData* runData) = 0;
    virtual void OnCreatureDeath(Creature* creature, MythicPlusRunData* runData) = 0;
    virtual void OnBossEngaged(Creature* boss, MythicPlusRunData* runData) = 0;
    virtual void OnPlayerDamaged(Player* player, uint32 damage, MythicPlusRunData* runData) = 0;
    virtual void Update(Map* map, MythicPlusRunData* runData, uint32 diff) = 0;
};

// Forward declarations
class MythicPlusManager;
class MythicPlusScript;

#endif // ACORE_MYTHICPLUS_H
