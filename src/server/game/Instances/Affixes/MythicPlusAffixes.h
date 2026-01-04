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

#ifndef ACORE_MYTHICPLUS_AFFIXES_H
#define ACORE_MYTHICPLUS_AFFIXES_H

#include "MythicPlus.h"
#include "Creature.h"
#include "Player.h"
#include "Map.h"
#include "SpellMgr.h"

// Affix-related spell IDs (custom spells would need to be created)
namespace MythicPlusSpells
{
    constexpr uint32 SPELL_BOLSTERING_AURA      = 209859;  // Custom: Bolstering buff
    constexpr uint32 SPELL_BURSTING             = 240443;  // Custom: Bursting debuff
    constexpr uint32 SPELL_SANGUINE_POOL        = 226510;  // Custom: Sanguine ground effect
    constexpr uint32 SPELL_RAGING               = 228318;  // Custom: Raging buff at 30% HP
    constexpr uint32 SPELL_NECROTIC             = 209858;  // Custom: Necrotic stacking debuff
    constexpr uint32 SPELL_GRIEVOUS_WOUND       = 240559;  // Custom: Grievous stacking debuff
    constexpr uint32 SPELL_VOLCANIC             = 209862;  // Custom: Volcanic damage
    constexpr uint32 SPELL_QUAKING              = 240447;  // Custom: Quaking interrupt
    constexpr uint32 SPELL_EXPLOSIVE            = 240446;  // Custom: Explosive damage
    constexpr uint32 SPELL_INSPIRING            = 209859;  // Custom: Inspiring immunity
    constexpr uint32 SPELL_SPITEFUL_FIXATE      = 350163;  // Custom: Spiteful spirit fixate
    constexpr uint32 SPELL_STORMING             = 343520;  // Custom: Storming whirlwind
}

// Base Affix Handler
class AffixHandler
{
public:
    virtual ~AffixHandler() = default;
    
    virtual void OnCreatureCreate(Creature* creature, MythicPlusRunData* runData) { }
    virtual void OnCreatureDeath(Creature* creature, Map* map, MythicPlusRunData* runData) { }
    virtual void OnBossEngaged(Creature* boss, MythicPlusRunData* runData) { }
    virtual void OnPlayerDamaged(Player* player, uint32 damage, MythicPlusRunData* runData) { }
    virtual void OnCreatureDamaged(Creature* creature, uint32 damage, MythicPlusRunData* runData) { }
    virtual void Update(Map* map, MythicPlusRunData* runData, uint32 diff) { }
    
    virtual MythicPlusAffix GetAffixType() const = 0;
    virtual std::string GetAffixName() const = 0;
    virtual std::string GetAffixDescription() const = 0;
};

// Fortified Affix - Non-boss enemies +20% HP, +30% damage
class FortifiedAffix : public AffixHandler
{
public:
    void OnCreatureCreate(Creature* creature, MythicPlusRunData* /*runData*/) override
    {
        if (!creature->IsDungeonBoss())
        {
            float hpBonus = 1.20f;
            float dmgBonus = 1.30f;
            
            uint32 newHealth = uint32(creature->GetMaxHealth() * hpBonus);
            creature->SetMaxHealth(newHealth);
            creature->SetHealth(newHealth);
            
            creature->SetFloatValue(UNIT_FIELD_MINDAMAGE, creature->GetFloatValue(UNIT_FIELD_MINDAMAGE) * dmgBonus);
            creature->SetFloatValue(UNIT_FIELD_MAXDAMAGE, creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE) * dmgBonus);
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_FORTIFIED; }
    std::string GetAffixName() const override { return "Fortified"; }
    std::string GetAffixDescription() const override 
    { 
        return "Non-boss enemies have 20% more health and inflict up to 30% increased damage."; 
    }
};

// Tyrannical Affix - Boss enemies +40% HP, +15% damage
class TyrannicalAffix : public AffixHandler
{
public:
    void OnCreatureCreate(Creature* creature, MythicPlusRunData* /*runData*/) override
    {
        if (creature->IsDungeonBoss())
        {
            float hpBonus = 1.40f;
            float dmgBonus = 1.15f;
            
            uint32 newHealth = uint32(creature->GetMaxHealth() * hpBonus);
            creature->SetMaxHealth(newHealth);
            creature->SetHealth(newHealth);
            
            creature->SetFloatValue(UNIT_FIELD_MINDAMAGE, creature->GetFloatValue(UNIT_FIELD_MINDAMAGE) * dmgBonus);
            creature->SetFloatValue(UNIT_FIELD_MAXDAMAGE, creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE) * dmgBonus);
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_TYRANNICAL; }
    std::string GetAffixName() const override { return "Tyrannical"; }
    std::string GetAffixDescription() const override 
    { 
        return "Boss enemies have 40% more health and inflict up to 15% increased damage."; 
    }
};

// Bolstering Affix - Dead mobs buff nearby allies
class BolsteringAffix : public AffixHandler
{
public:
    void OnCreatureDeath(Creature* creature, Map* map, MythicPlusRunData* /*runData*/) override
    {
        if (creature->IsDungeonBoss())
            return;

        // Find nearby non-boss creatures and buff them
        std::list<Creature*> nearbyCreatures;
        Acore::AnyUnitInObjectRangeCheck check(creature, 30.0f);
        Acore::CreatureListSearcher<Acore::AnyUnitInObjectRangeCheck> searcher(creature, nearbyCreatures, check);
        Cell::VisitGridObjects(creature, searcher, 30.0f);

        for (Creature* ally : nearbyCreatures)
        {
            if (ally && ally->IsAlive() && !ally->IsDungeonBoss() && creature->IsHostileTo(ally) == false)
            {
                // Apply bolstering buff (20% HP and damage increase)
                float hpBonus = 1.20f;
                float dmgBonus = 1.20f;
                
                uint32 newMaxHealth = uint32(ally->GetMaxHealth() * hpBonus);
                uint32 currentHealth = ally->GetHealth();
                ally->SetMaxHealth(newMaxHealth);
                ally->SetHealth(uint32(currentHealth * hpBonus));
                
                ally->SetFloatValue(UNIT_FIELD_MINDAMAGE, ally->GetFloatValue(UNIT_FIELD_MINDAMAGE) * dmgBonus);
                ally->SetFloatValue(UNIT_FIELD_MAXDAMAGE, ally->GetFloatValue(UNIT_FIELD_MAXDAMAGE) * dmgBonus);
            }
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_BOLSTERING; }
    std::string GetAffixName() const override { return "Bolstering"; }
    std::string GetAffixDescription() const override 
    { 
        return "When any non-boss enemy dies, its death empowers nearby allies, increasing their damage and health by 20%."; 
    }
};

// Raging Affix - Mobs enrage at 30% HP
class RagingAffix : public AffixHandler
{
public:
    void OnCreatureDamaged(Creature* creature, uint32 /*damage*/, MythicPlusRunData* /*runData*/) override
    {
        if (creature->IsDungeonBoss())
            return;

        float healthPercent = creature->GetHealthPct();
        if (healthPercent <= 30.0f && !creature->HasAura(MythicPlusSpells::SPELL_RAGING))
        {
            // Apply enrage effect (50% increased damage, immune to CC)
            // This would need a proper spell implementation
            float dmgBonus = 1.50f;
            creature->SetFloatValue(UNIT_FIELD_MINDAMAGE, creature->GetFloatValue(UNIT_FIELD_MINDAMAGE) * dmgBonus);
            creature->SetFloatValue(UNIT_FIELD_MAXDAMAGE, creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE) * dmgBonus);
            
            // Visual effect placeholder
            creature->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY2HL);
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_RAGING; }
    std::string GetAffixName() const override { return "Raging"; }
    std::string GetAffixDescription() const override 
    { 
        return "Non-boss enemies enrage at 30% health remaining, dealing 50% increased damage until defeated."; 
    }
};

// Sanguine Affix - Dead mobs leave healing/damaging pools
class SanguineAffix : public AffixHandler
{
public:
    void OnCreatureDeath(Creature* creature, Map* map, MythicPlusRunData* /*runData*/) override
    {
        if (creature->IsDungeonBoss())
            return;

        // Spawn a sanguine pool at death location
        // This would spawn a custom GameObject or AreaTrigger
        Position pos = creature->GetPosition();
        
        // Placeholder: In full implementation, this would create a persistent ground effect
        // that heals enemies and damages players
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_SANGUINE; }
    std::string GetAffixName() const override { return "Sanguine"; }
    std::string GetAffixDescription() const override 
    { 
        return "When slain, non-boss enemies leave behind a pool of ichor that heals their allies and damages players."; 
    }
};

// Volcanic Affix - Periodic volcanic eruptions
class VolcanicAffix : public AffixHandler
{
public:
    void Update(Map* map, MythicPlusRunData* /*runData*/, uint32 diff) override
    {
        _timer += diff;
        if (_timer >= 5000) // Every 5 seconds
        {
            _timer = 0;
            
            // Spawn volcanic plumes under random players
            auto const& players = map->GetPlayers();
            for (auto const& ref : players)
            {
                if (Player* player = ref.GetSource())
                {
                    if (player->IsInCombat() && urand(0, 100) < 30) // 30% chance per player
                    {
                        // Would spawn volcanic plume at player location
                        // Plume explodes after 2 seconds dealing heavy damage
                    }
                }
            }
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_VOLCANIC; }
    std::string GetAffixName() const override { return "Volcanic"; }
    std::string GetAffixDescription() const override 
    { 
        return "While in combat, enemies periodically cause gouts of flame to erupt beneath the feet of distant players."; 
    }

private:
    uint32 _timer = 0;
};

// Bursting Affix - Stacking DoT on mob death
class BurstingAffix : public AffixHandler
{
public:
    void OnCreatureDeath(Creature* creature, Map* map, MythicPlusRunData* /*runData*/) override
    {
        if (creature->IsDungeonBoss())
            return;

        // Apply bursting debuff to all players
        auto const& players = map->GetPlayers();
        for (auto const& ref : players)
        {
            if (Player* player = ref.GetSource())
            {
                // Apply stacking bursting debuff
                // Each stack deals damage over 4 seconds
                // Would use SPELL_BURSTING
            }
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_BURSTING; }
    std::string GetAffixName() const override { return "Bursting"; }
    std::string GetAffixDescription() const override 
    { 
        return "When slain, non-boss enemies explode, causing all players to suffer damage over 4 seconds. This effect stacks."; 
    }
};

// Necrotic Affix - Stacking healing reduction
class NecroticAffix : public AffixHandler
{
public:
    // Would hook into melee damage system to apply stacking debuff
    MythicPlusAffix GetAffixType() const override { return AFFIX_NECROTIC; }
    std::string GetAffixName() const override { return "Necrotic"; }
    std::string GetAffixDescription() const override 
    { 
        return "All enemies' melee attacks apply a stacking damage over time effect and healing reduction."; 
    }
};

// Explosive Affix - Spawn explosive orbs
class ExplosiveAffix : public AffixHandler
{
public:
    void Update(Map* map, MythicPlusRunData* /*runData*/, uint32 diff) override
    {
        _timer += diff;
        if (_timer >= 10000) // Every 10 seconds
        {
            _timer = 0;
            
            // Spawn explosive orbs near players in combat
            auto const& players = map->GetPlayers();
            for (auto const& ref : players)
            {
                if (Player* player = ref.GetSource())
                {
                    if (player->IsInCombat())
                    {
                        // Spawn explosive orb creature that must be killed
                        // If not killed in 8 seconds, deals massive AoE damage
                    }
                }
            }
        }
    }

    MythicPlusAffix GetAffixType() const override { return AFFIX_EXPLOSIVE; }
    std::string GetAffixName() const override { return "Explosive"; }
    std::string GetAffixDescription() const override 
    { 
        return "While in combat, enemies periodically summon Explosive Orbs that will detonate if not destroyed."; 
    }

private:
    uint32 _timer = 0;
};

// Affix Factory
class MythicPlusAffixFactory
{
public:
    static std::unique_ptr<AffixHandler> CreateAffix(MythicPlusAffix affix)
    {
        switch (affix)
        {
            case AFFIX_FORTIFIED:   return std::make_unique<FortifiedAffix>();
            case AFFIX_TYRANNICAL:  return std::make_unique<TyrannicalAffix>();
            case AFFIX_BOLSTERING:  return std::make_unique<BolsteringAffix>();
            case AFFIX_RAGING:      return std::make_unique<RagingAffix>();
            case AFFIX_SANGUINE:    return std::make_unique<SanguineAffix>();
            case AFFIX_VOLCANIC:    return std::make_unique<VolcanicAffix>();
            case AFFIX_BURSTING:    return std::make_unique<BurstingAffix>();
            case AFFIX_NECROTIC:    return std::make_unique<NecroticAffix>();
            case AFFIX_EXPLOSIVE:   return std::make_unique<ExplosiveAffix>();
            default:                return nullptr;
        }
    }
};

#endif // ACORE_MYTHICPLUS_AFFIXES_H
