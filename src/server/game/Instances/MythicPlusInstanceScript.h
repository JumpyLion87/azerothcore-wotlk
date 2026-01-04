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

#ifndef ACORE_MYTHICPLUS_INSTANCE_SCRIPT_H
#define ACORE_MYTHICPLUS_INSTANCE_SCRIPT_H

#include "InstanceScript.h"
#include "MythicPlus.h"
#include "MythicPlusMgr.h"

/*
 * MythicPlusInstanceScript
 * 
 * Extended InstanceScript that provides Mythic+ functionality
 * Inherit from this class instead of InstanceScript to enable M+ features
 * 
 * Example usage:
 * 
 * class instance_utgarde_keep : public MythicPlusInstanceScript
 * {
 * public:
 *     instance_utgarde_keep(InstanceMap* map) : MythicPlusInstanceScript(map) { }
 * 
 *     void OnCreatureCreate(Creature* creature) override
 *     {
 *         MythicPlusInstanceScript::OnCreatureCreate(creature);
 *         // Your custom creature setup here
 *     }
 * };
 */
class MythicPlusInstanceScript : public InstanceScript
{
public:
    explicit MythicPlusInstanceScript(Map* map) : InstanceScript(map), 
        _mythicPlusActive(false), 
        _mythicPlusLevel(0)
    {
        // Check if this instance is running Mythic+
        if (sMythicPlusMgr->IsMapMythicPlus(map))
        {
            auto runData = sMythicPlusMgr->GetRunData(map->GetInstanceId());
            if (runData)
            {
                _mythicPlusActive = true;
                _mythicPlusLevel = runData->keystoneLevel;
            }
        }
    }

    void OnCreatureCreate(Creature* creature) override
    {
        InstanceScript::OnCreatureCreate(creature);

        if (_mythicPlusActive)
        {
            sMythicPlusMgr->OnCreatureCreate(instance, creature);
        }
    }

    void OnCreatureRemove(Creature* creature) override
    {
        InstanceScript::OnCreatureRemove(creature);
    }

    void OnUnitDeath(Unit* unit) override
    {
        InstanceScript::OnUnitDeath(unit);

        if (!_mythicPlusActive)
            return;

        if (Creature* creature = unit->ToCreature())
        {
            sMythicPlusMgr->OnCreatureDeath(instance, creature);

            // Check if it's a boss
            if (creature->IsDungeonBoss())
            {
                sMythicPlusMgr->OnBossKilled(instance, creature);
            }
        }
        else if (Player* player = unit->ToPlayer())
        {
            sMythicPlusMgr->OnPlayerDeath(instance, player);
        }
    }

    void Update(uint32 diff) override
    {
        InstanceScript::Update(diff);

        if (_mythicPlusActive)
        {
            sMythicPlusMgr->UpdateMythicPlusRun(instance, diff);
        }
    }

    void OnPlayerEnter(Player* player) override
    {
        InstanceScript::OnPlayerEnter(player);

        if (_mythicPlusActive)
        {
            // Send M+ UI data to player
            auto runData = sMythicPlusMgr->GetRunData(instance->GetInstanceId());
            if (runData)
            {
                sMythicPlusMgr->SendAffixInfo(player, runData);
            }
        }
    }

    // Mythic+ specific helpers
    bool IsMythicPlus() const { return _mythicPlusActive; }
    uint8 GetMythicPlusLevel() const { return _mythicPlusLevel; }
    
    MythicPlusRunData* GetMythicPlusData()
    {
        if (!_mythicPlusActive)
            return nullptr;
        return sMythicPlusMgr->GetRunData(instance->GetInstanceId());
    }

    // Override this to define custom enemy forces per creature
    virtual float GetCreatureForces(Creature* creature)
    {
        return sMythicPlusMgr->GetEnemyForcesForCreature(creature);
    }

    // Override this to handle affix-specific mechanics
    virtual void OnAffixTrigger(MythicPlusAffix affix, Creature* source)
    {
        // Base implementation - can be overridden per dungeon
    }

protected:
    bool _mythicPlusActive;
    uint8 _mythicPlusLevel;
};

#endif // ACORE_MYTHICPLUS_INSTANCE_SCRIPT_H
