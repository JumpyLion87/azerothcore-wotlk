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

#ifndef ACORE_MYTHICPLUS_REWARDS_H
#define ACORE_MYTHICPLUS_REWARDS_H

#include "MythicPlus.h"
#include <map>

// Item Level rewards based on keystone level (for WotLK 3.3.5)
// These values should be balanced for your server
struct MythicPlusItemLevelRewards
{
    static uint32 GetEndOfDungeonItemLevel(uint8 keystoneLevel)
    {
        // Base item levels for WotLK Heroics: ~200 ilvl
        // Scale up from there
        static const std::map<uint8, uint32> itemLevels = 
        {
            {2,  213},  // +2: Heroic baseline + some
            {3,  216},
            {4,  219},
            {5,  222},
            {6,  226},
            {7,  229},
            {8,  232},
            {9,  235},
            {10, 239},  // +10: ICC Normal quality
            {11, 242},
            {12, 245},
            {13, 248},
            {14, 251},
            {15, 255},  // +15: ICC Heroic quality
            {16, 258},
            {17, 261},
            {18, 264},
            {19, 267},
            {20, 271},  // +20: Beyond ICC
            {21, 274},
            {22, 277},
            {23, 280},
            {24, 283},
            {25, 287},
            {26, 290},
            {27, 293},
            {28, 296},
            {29, 299},
            {30, 303},  // +30: Maximum
        };

        auto it = itemLevels.find(keystoneLevel);
        if (it != itemLevels.end())
            return it->second;

        // Fallback formula for levels not in table
        return 213 + (keystoneLevel - 2) * 3;
    }

    static uint32 GetWeeklyChestItemLevel(uint8 highestCompletedLevel)
    {
        // Weekly chest gives better loot (6 ilvls higher)
        return GetEndOfDungeonItemLevel(highestCompletedLevel) + 6;
    }

    static uint32 GetKeystoneUpgradeLevel(MythicPlusCompletionResult result, uint8 currentLevel)
    {
        uint8 newLevel = currentLevel;

        switch (result)
        {
            case MYTHIC_PLUS_COMPLETED:
                newLevel += 1;
                break;
            case MYTHIC_PLUS_COMPLETED_2:
                newLevel += 2;
                break;
            case MYTHIC_PLUS_COMPLETED_3:
                newLevel += 3;
                break;
            default:
                break;
        }

        // Clamp to max level
        if (newLevel > MYTHIC_PLUS_MAX_LEVEL)
            newLevel = MYTHIC_PLUS_MAX_LEVEL;

        return newLevel;
    }
};

// Reward Configuration
struct MythicPlusRewardConfig
{
    // Number of items dropped at end of dungeon based on completion
    static uint32 GetNumberOfItems(MythicPlusCompletionResult result)
    {
        switch (result)
        {
            case MYTHIC_PLUS_COMPLETED:     return 2; // +1: 2 items
            case MYTHIC_PLUS_COMPLETED_2:   return 3; // +2: 3 items
            case MYTHIC_PLUS_COMPLETED_3:   return 4; // +3: 4 items
            default:                        return 0; // Failed: no loot
        }
    }

    // Bonus currency/badges (Emblems of Frost for WotLK)
    static uint32 GetBonusCurrency(uint8 keystoneLevel, MythicPlusCompletionResult result)
    {
        if (result == MYTHIC_PLUS_FAILED)
            return 0;

        // Base emblems
        uint32 baseEmblems = 2;
        
        // +1 emblem per keystone level above 2
        uint32 levelBonus = (keystoneLevel > 2) ? (keystoneLevel - 2) : 0;
        
        // Bonus for beating timer
        uint32 completionBonus = 0;
        switch (result)
        {
            case MYTHIC_PLUS_COMPLETED:     completionBonus = 0; break;
            case MYTHIC_PLUS_COMPLETED_2:   completionBonus = 1; break;
            case MYTHIC_PLUS_COMPLETED_3:   completionBonus = 2; break;
            default: break;
        }

        return baseEmblems + levelBonus + completionBonus;
    }

    // Gold reward scaling
    static uint32 GetBonusGold(uint8 keystoneLevel)
    {
        // Base gold in copper (50g = 500000 copper)
        uint32 baseGold = 500000; // 50g
        
        // +10g per level
        uint32 levelBonus = keystoneLevel * 100000; // 10g per level
        
        return baseGold + levelBonus;
    }

    // Experience for lower level players (if enabled)
    static uint32 GetBonusExperience(uint8 keystoneLevel, uint8 playerLevel)
    {
        if (playerLevel >= 80)
            return 0;

        // Base XP
        uint32 baseXP = 50000;
        
        // Scale with keystone level
        uint32 levelBonus = keystoneLevel * 5000;
        
        return baseXP + levelBonus;
    }
};

// Weekly best tracking
struct MythicPlusWeeklyBest
{
    uint8 highestLevel;
    uint32 bestTime;
    uint32 dungeonId;
    
    MythicPlusWeeklyBest() : highestLevel(0), bestTime(0), dungeonId(0) {}
};

#endif // ACORE_MYTHICPLUS_REWARDS_H
