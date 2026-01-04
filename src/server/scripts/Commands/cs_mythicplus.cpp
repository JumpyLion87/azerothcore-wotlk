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

#include "Chat.h"
#include "Language.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "MythicPlusMgr.h"
#include "ObjectMgr.h"

using namespace Acore::ChatCommands;

class mythicplus_commandscript : public CommandScript
{
public:
    mythicplus_commandscript() : CommandScript("mythicplus_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable mythicplusCommandTable =
        {
            { "enable",     HandleMythicPlusEnableCommand,     SEC_ADMINISTRATOR, Console::No },
            { "disable",    HandleMythicPlusDisableCommand,    SEC_ADMINISTRATOR, Console::No },
            { "keystone",   HandleMythicPlusKeystoneCommand,   SEC_GAMEMASTER,    Console::No },
            { "start",      HandleMythicPlusStartCommand,      SEC_GAMEMASTER,    Console::No },
            { "stop",       HandleMythicPlusStopCommand,       SEC_GAMEMASTER,    Console::No },
            { "complete",   HandleMythicPlusCompleteCommand,   SEC_GAMEMASTER,    Console::No },
            { "info",       HandleMythicPlusInfoCommand,       SEC_GAMEMASTER,    Console::No },
            { "scale",      HandleMythicPlusScaleCommand,      SEC_GAMEMASTER,    Console::No },
            { "affixes",    HandleMythicPlusAffixesCommand,    SEC_GAMEMASTER,    Console::No },
        };

        static ChatCommandTable commandTable =
        {
            { "mplus", mythicplusCommandTable }
        };
        return commandTable;
    }

    // .mplus enable
    static bool HandleMythicPlusEnableCommand(ChatHandler* handler)
    {
        sMythicPlusMgr->SetEnabled(true);
        handler->PSendSysMessage("Mythic+ system has been enabled.");
        return true;
    }

    // .mplus disable
    static bool HandleMythicPlusDisableCommand(ChatHandler* handler)
    {
        sMythicPlusMgr->SetEnabled(false);
        handler->PSendSysMessage("Mythic+ system has been disabled.");
        return true;
    }

    // .mplus keystone <dungeonId> <level>
    static bool HandleMythicPlusKeystoneCommand(ChatHandler* handler, uint32 dungeonId, uint8 level)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        if (!sMythicPlusMgr->IsEnabled())
        {
            handler->PSendSysMessage("Mythic+ system is disabled.");
            return false;
        }

        if (!sMythicPlusMgr->IsDungeonEligibleForMythicPlus(dungeonId))
        {
            handler->PSendSysMessage("Invalid dungeon ID for Mythic+: {}", dungeonId);
            return false;
        }

        if (level < MYTHIC_PLUS_MIN_LEVEL || level > MYTHIC_PLUS_MAX_LEVEL)
        {
            handler->PSendSysMessage("Keystone level must be between {} and {}.", 
                MYTHIC_PLUS_MIN_LEVEL, MYTHIC_PLUS_MAX_LEVEL);
            return false;
        }

        sMythicPlusMgr->CreateKeystone(player, dungeonId, level);
        handler->PSendSysMessage("Created Mythic+ Keystone for dungeon {} level {}.", dungeonId, level);
        return true;
    }

    // .mplus start
    static bool HandleMythicPlusStartCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        Map* map = player->GetMap();
        if (!map || !map->IsDungeon())
        {
            handler->PSendSysMessage("You must be in a dungeon instance.");
            return false;
        }

        if (sMythicPlusMgr->IsMapMythicPlus(map))
        {
            handler->PSendSysMessage("A Mythic+ run is already active in this instance.");
            return false;
        }

        // Create a test keystone data
        MythicKeystoneData keystoneData;
        keystoneData.ownerGuid = player->GetGUID();
        keystoneData.dungeonId = map->GetId();
        keystoneData.level = 10; // Default test level
        keystoneData.depleted = false;
        keystoneData.weeklyId = sMythicPlusMgr->GetCurrentWeekId();
        keystoneData.affixes = sMythicPlusMgr->GenerateAffixesForLevel(10, keystoneData.weeklyId);

        if (sMythicPlusMgr->StartMythicPlusRun(map, &keystoneData))
        {
            handler->PSendSysMessage("Started Mythic+ run (Level 10) in this instance.");
            return true;
        }

        handler->PSendSysMessage("Failed to start Mythic+ run.");
        return false;
    }

    // .mplus stop
    static bool HandleMythicPlusStopCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        Map* map = player->GetMap();
        if (!map || !map->IsDungeon())
        {
            handler->PSendSysMessage("You must be in a dungeon instance.");
            return false;
        }

        if (!sMythicPlusMgr->IsMapMythicPlus(map))
        {
            handler->PSendSysMessage("No active Mythic+ run in this instance.");
            return false;
        }

        sMythicPlusMgr->EndMythicPlusRun(map, false);
        handler->PSendSysMessage("Stopped Mythic+ run in this instance.");
        return true;
    }

    // .mplus complete
    static bool HandleMythicPlusCompleteCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        Map* map = player->GetMap();
        if (!map || !map->IsDungeon())
        {
            handler->PSendSysMessage("You must be in a dungeon instance.");
            return false;
        }

        if (!sMythicPlusMgr->IsMapMythicPlus(map))
        {
            handler->PSendSysMessage("No active Mythic+ run in this instance.");
            return false;
        }

        sMythicPlusMgr->EndMythicPlusRun(map, true);
        handler->PSendSysMessage("Completed Mythic+ run in this instance.");
        return true;
    }

    // .mplus info
    static bool HandleMythicPlusInfoCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        Map* map = player->GetMap();
        if (!map || !map->IsDungeon())
        {
            handler->PSendSysMessage("You must be in a dungeon instance.");
            return false;
        }

        auto runData = sMythicPlusMgr->GetRunData(map->GetInstanceId());
        if (!runData)
        {
            handler->PSendSysMessage("No Mythic+ run active in this instance.");
            return false;
        }

        handler->PSendSysMessage("=== Mythic+ Run Info ===");
        handler->PSendSysMessage("Dungeon ID: {}", runData->dungeonId);
        handler->PSendSysMessage("Keystone Level: +{}", runData->keystoneLevel);
        handler->PSendSysMessage("Status: {}", runData->isActive ? "Active" : "Inactive");
        handler->PSendSysMessage("Enemy Forces: {:.1f}% / {:.1f}%", 
            runData->currentEnemyForces, runData->totalEnemyForces);
        handler->PSendSysMessage("Deaths: {}", runData->deathCount);
        
        uint32 remaining = sMythicPlusMgr->GetRemainingTime(runData);
        handler->PSendSysMessage("Time Remaining: {}:{:02d}", remaining / 60, remaining % 60);

        handler->PSendSysMessage("Affixes:");
        for (auto affix : runData->affixes)
        {
            handler->PSendSysMessage("  - Affix ID: {}", uint32(affix));
        }

        return true;
    }

    // .mplus scale <level>
    static bool HandleMythicPlusScaleCommand(ChatHandler* handler, uint8 level)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        if (level < MYTHIC_PLUS_MIN_LEVEL || level > MYTHIC_PLUS_MAX_LEVEL)
        {
            handler->PSendSysMessage("Level must be between {} and {}.", 
                MYTHIC_PLUS_MIN_LEVEL, MYTHIC_PLUS_MAX_LEVEL);
            return false;
        }

        Unit* target = handler->getSelectedUnit();
        if (!target || target->GetTypeId() != TYPEID_UNIT)
        {
            handler->PSendSysMessage("You must select a creature.");
            return false;
        }

        Creature* creature = target->ToCreature();
        sMythicPlusMgr->ApplyMythicPlusScaling(creature, level);

        float hpMult = sMythicPlusMgr->GetHealthMultiplier(level, creature->IsDungeonBoss());
        float dmgMult = sMythicPlusMgr->GetDamageMultiplier(level, creature->IsDungeonBoss());

        handler->PSendSysMessage("Applied Mythic+ scaling (+{}) to creature.", level);
        handler->PSendSysMessage("Health Multiplier: {:.2f}x", hpMult);
        handler->PSendSysMessage("Damage Multiplier: {:.2f}x", dmgMult);
        return true;
    }

    // .mplus affixes
    static bool HandleMythicPlusAffixesCommand(ChatHandler* handler)
    {
        handler->PSendSysMessage("=== Current Week Affixes ===");
        
        uint32 weekId = sMythicPlusMgr->GetCurrentWeekId();
        handler->PSendSysMessage("Week ID: {}", weekId);

        for (uint8 level = 4; level <= 10; level += 3)
        {
            auto affixes = sMythicPlusMgr->GetWeeklyAffixes(level);
            handler->PSendSysMessage("Level +{}: {} affix(es)", level, affixes.size());
        }

        return true;
    }
};

void AddSC_mythicplus_commandscript()
{
    new mythicplus_commandscript();
}
