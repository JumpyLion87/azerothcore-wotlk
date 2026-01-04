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

/*
 * Example: Mythic+ Enabled Dungeon Script
 * 
 * This example shows how to convert a standard dungeon script to support Mythic+
 * Using Utgarde Keep as an example
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "MythicPlusInstanceScript.h"
#include "Player.h"

enum UtgardeKeepData
{
    // Bosses
    DATA_PRINCE_KELESETH        = 0,
    DATA_SKARVALD_DALRONN       = 1,
    DATA_INGVAR_THE_PLUNDERER   = 2,
    MAX_ENCOUNTER               = 3,

    // Creatures
    NPC_PRINCE_KELESETH         = 23953,
    NPC_SKARVALD                = 24200,
    NPC_DALRONN                 = 24201,
    NPC_INGVAR                  = 23954,
    
    // Trash
    NPC_DRAGONFLAYER_WEAPONSMITH = 23961,
    NPC_DRAGONFLAYER_FORGE_MASTER = 24079,
    NPC_DRAGONFLAYER_IRONHELM   = 23961,
};

// Mythic+ enabled instance script for Utgarde Keep
class instance_utgarde_keep_mythicplus : public MythicPlusInstanceScript
{
public:
    instance_utgarde_keep_mythicplus(InstanceMap* map) : MythicPlusInstanceScript(map) 
    {
        SetBossNumber(MAX_ENCOUNTER);
    }

    void OnCreatureCreate(Creature* creature) override
    {
        // Call parent to apply Mythic+ scaling
        MythicPlusInstanceScript::OnCreatureCreate(creature);

        switch (creature->GetEntry())
        {
            case NPC_PRINCE_KELESETH:
                _princeKelesethGUID = creature->GetGUID();
                break;
            case NPC_SKARVALD:
                _skarvaldGUID = creature->GetGUID();
                break;
            case NPC_DALRONN:
                _dalronnGUID = creature->GetGUID();
                break;
            case NPC_INGVAR:
                _ingvarGUID = creature->GetGUID();
                break;
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        switch (type)
        {
            case DATA_PRINCE_KELESETH:
            case DATA_SKARVALD_DALRONN:
            case DATA_INGVAR_THE_PLUNDERER:
                if (data == DONE)
                    SaveToDB();
                break;
        }

        // Standard encounter tracking
        if (data == DONE)
            SetBossState(type, DONE);
        else if (data == IN_PROGRESS)
            SetBossState(type, IN_PROGRESS);
        else
            SetBossState(type, NOT_STARTED);
    }

    // MYTHIC+ SPECIFIC: Override enemy forces per creature
    float GetCreatureForces(Creature* creature) override
    {
        // Customize forces based on creature type and difficulty
        switch (creature->GetEntry())
        {
            // Bosses don't count toward forces
            case NPC_PRINCE_KELESETH:
            case NPC_SKARVALD:
            case NPC_DALRONN:
            case NPC_INGVAR:
                return 0.0f;

            // Elite trash - worth more
            case NPC_DRAGONFLAYER_FORGE_MASTER:
                return 4.0f;  // 4% of total forces
            case NPC_DRAGONFLAYER_WEAPONSMITH:
                return 3.0f;  // 3% of total forces
            case NPC_DRAGONFLAYER_IRONHELM:
                return 2.5f;  // 2.5% of total forces

            // Regular trash
            default:
                return 1.0f;  // 1% of total forces (default)
        }
    }

    // MYTHIC+ SPECIFIC: Handle affix-specific events
    void OnAffixTrigger(MythicPlusAffix affix, Creature* source) override
    {
        switch (affix)
        {
            case AFFIX_BOLSTERING:
                // Special handling for bolstering in this dungeon
                // For example, prevent bolstering on certain packs
                break;

            case AFFIX_SANGUINE:
                // Custom sanguine pool placement
                break;

            default:
                // Use default affix behavior
                MythicPlusInstanceScript::OnAffixTrigger(affix, source);
                break;
        }
    }

    ObjectGuid GetGuidData(uint32 type) const override
    {
        switch (type)
        {
            case DATA_PRINCE_KELESETH:
                return _princeKelesethGUID;
            case DATA_SKARVALD_DALRONN:
                return _skarvaldGUID;
            case DATA_INGVAR_THE_PLUNDERER:
                return _ingvarGUID;
        }
        return ObjectGuid::Empty;
    }

private:
    ObjectGuid _princeKelesethGUID;
    ObjectGuid _skarvaldGUID;
    ObjectGuid _dalronnGUID;
    ObjectGuid _ingvarGUID;
};

// Example boss script with Mythic+ awareness
class boss_ingvar_mythicplus : public CreatureScript
{
public:
    boss_ingvar_mythicplus() : CreatureScript("boss_ingvar_mythicplus") { }

    struct boss_ingvar_mythicplusAI : public ScriptedAI
    {
        boss_ingvar_mythicplusAI(Creature* creature) : ScriptedAI(creature), 
            _instance(creature->GetInstanceScript())
        {
        }

        void Reset() override
        {
            _phase = 1;
            _smashTimer = 5000;
            _roarTimer = 10000;
        }

        void JustEngagedWith(Unit* /*who*/) override
        {
            // Check if this is a Mythic+ run
            if (MythicPlusInstanceScript* mpInstance = dynamic_cast<MythicPlusInstanceScript*>(_instance))
            {
                if (mpInstance->IsMythicPlus())
                {
                    uint8 level = mpInstance->GetMythicPlusLevel();
                    
                    // Scale timers based on keystone level (faster on higher keys)
                    float timerScale = 1.0f - (level * 0.02f); // 2% faster per level
                    timerScale = std::max(timerScale, 0.5f);   // Cap at 50% reduction
                    
                    _smashTimer = uint32(_smashTimer * timerScale);
                    _roarTimer = uint32(_roarTimer * timerScale);

                    // Announce in Mythic+
                    me->Yell("Face the wrath of Mythic+ Ingvar!", LANG_UNIVERSAL);
                }
            }
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
        {
            // Phase transition at 50% (if not already in phase 2)
            if (_phase == 1 && me->HealthBelowPctDamaged(50, damage))
            {
                _phase = 2;
                
                // Mythic+ enhancement: Faster phase 2 on higher keys
                if (MythicPlusInstanceScript* mpInstance = dynamic_cast<MythicPlusInstanceScript*>(_instance))
                {
                    if (mpInstance->IsMythicPlus())
                    {
                        me->SetSpeed(MOVE_RUN, me->GetSpeed(MOVE_RUN) * 1.2f);
                        me->Yell("Mythic power flows through me!", LANG_UNIVERSAL);
                    }
                }
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            if (_instance)
                _instance->SetData(DATA_INGVAR_THE_PLUNDERER, DONE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            // Smash ability
            if (_smashTimer <= diff)
            {
                DoCastVictim(42723); // Smash (example spell ID)
                _smashTimer = urand(8000, 12000);
            }
            else
                _smashTimer -= diff;

            // Roar ability
            if (_roarTimer <= diff)
            {
                DoCastAOE(42708); // Dreadful Roar
                _roarTimer = urand(15000, 20000);
            }
            else
                _roarTimer -= diff;

            DoMeleeAttackIfReady();
        }

    private:
        InstanceScript* _instance;
        uint32 _smashTimer;
        uint32 _roarTimer;
        uint8 _phase;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_ingvar_mythicplusAI(creature);
    }
};

void AddSC_instance_utgarde_keep_mythicplus()
{
    new instance_utgarde_keep_mythicplus();
    new boss_ingvar_mythicplus();
}
