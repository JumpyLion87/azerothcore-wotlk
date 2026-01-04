# Mythic+ System for AzerothCore

## Overview

This implementation brings the Mythic+ dungeon system from retail World of Warcraft to AzerothCore (WotLK 3.3.5). The system includes:

- **Keystone System**: Items that unlock scaled dungeons
- **Dynamic Scaling**: NPC health and damage scale with keystone level
- **Timer System**: Complete dungeons within time limits for better rewards
- **Affix System**: Weekly rotating modifiers that change gameplay
- **Reward System**: Progressive item level rewards based on keystone level
- **Leaderboards**: Track best runs per dungeon and week

## Features

### Keystone Levels
- **Minimum Level**: +2
- **Maximum Level**: +30
- **Progression**: Complete in time to upgrade your keystone (+1, +2, or +3 levels)
- **Depletion**: Failing a run depletes the keystone (but doesn't destroy it)

### Affixes
Affixes activate at different keystone levels:
- **Level 4+**: Fortified or Tyrannical (alternates weekly)
- **Level 7+**: Secondary affix (Bolstering, Bursting, Raging, etc.)
- **Level 10+**: Seasonal/Pride affix

#### Available Affixes

**Tier 1 (Level 4+)**:
- **Fortified**: Non-boss enemies +20% HP, +30% damage
- **Tyrannical**: Boss enemies +40% HP, +15% damage

**Tier 2 (Level 7+)**:
- **Bolstering**: Dead enemies buff nearby allies (+20% HP and damage)
- **Bursting**: Dead enemies apply stacking DoT to players
- **Raging**: Enemies enrage at 30% HP (+50% damage)
- **Sanguine**: Dead enemies leave damaging/healing pools
- **Volcanic**: Periodic volcanic eruptions under players
- **Explosive**: Spawn explosive orbs that must be killed
- **Quaking**: Periodic AoE interrupt around players
- **Grievous**: Stacking DoT when below 90% HP
- **Necrotic**: Melee attacks apply stacking heal reduction
- **Storming**: Damaging whirlwinds appear

**Tier 3 (Level 10+)**:
- **Prideful**: Periodic pride manifestations (customizable)

### Scaling
- **Health Scaling**: +8% per keystone level
- **Damage Scaling**: +8% per keystone level
- **Additional Affix Bonuses**: Applied on top of base scaling

### Timers
Each dungeon has a specific timer. Complete within:
- **100% of time**: +1 keystone level
- **80% of time**: +2 keystone levels  
- **60% of time**: +3 keystone levels

### Death Penalty
Each player death reduces remaining time by 5 seconds.

### Rewards

#### End-of-Dungeon Loot
| Result | Items | Item Level |
|--------|-------|------------|
| Failed | 0 | - |
| +1 | 2 | Base + (level × 3) |
| +2 | 3 | Base + (level × 3) |
| +3 | 4 | Base + (level × 3) |

**Example**: +10 keystone gives ilvl 239 gear

#### Weekly Chest
- Automatically awarded based on highest completed keystone
- Item level = End-of-dungeon ilvl + 6
- One item per week

#### Currency Rewards
- **Base**: 2 Emblems of Frost
- **+1 per level** above +2
- **Bonus**: +1-2 emblems for beating timer

## Installation

### 1. Database Setup

```sql
-- Apply database migrations
SOURCE data/sql/updates/db_world/2025_01_04_00_mythicplus_tables.sql;
SOURCE data/sql/updates/db_world/2025_01_04_01_mythicplus_item.sql;
```

### 2. Server Configuration

Add to `worldserver.conf`:

```ini
###################################################################################################
# MYTHIC PLUS SYSTEM
#
# MythicPlus.Enabled
#     Description: Enable or disable the Mythic+ dungeon system
#     Default:     1 (enabled)

MythicPlus.Enabled = 1

# MythicPlus.MinLevel
#     Description: Minimum keystone level
#     Default:     2

MythicPlus.MinLevel = 2

# MythicPlus.MaxLevel
#     Description: Maximum keystone level
#     Default:     30

MythicPlus.MaxLevel = 30

# MythicPlus.DeathPenalty
#     Description: Time penalty (in seconds) per player death
#     Default:     5

MythicPlus.DeathPenalty = 5
###################################################################################################
```

### 3. Compile

The system is automatically included when compiling AzerothCore. No additional steps needed.

### 4. Client Patch (Required)

**You must create a custom client patch** to support Mythic+ UI elements:

#### Required Client Modifications:
1. **Keystone UI**: Display keystone level, dungeon, and affixes
2. **Timer Display**: On-screen countdown timer
3. **Progress Bar**: Enemy forces completion percentage
4. **Death Counter**: Display group deaths
5. **Affix Icons**: Visual indicators for active affixes

#### Custom Packets:
The following SMSG packets need to be added to the client:
- `SMSG_MYTHICPLUS_TIMER_UPDATE`: Timer and progress updates
- `SMSG_MYTHICPLUS_AFFIX_INFO`: Active affix data
- `SMSG_MYTHICPLUS_RUN_START`: Run initialization
- `SMSG_MYTHICPLUS_RUN_END`: Completion results

See `client_patch/` directory for detailed instructions and example code.

## GM Commands

All commands require appropriate GM level (Gamemaster or Administrator).

### Basic Commands

```
.mplus enable          - Enable Mythic+ system
.mplus disable         - Disable Mythic+ system
.mplus keystone <dungeonId> <level> - Create a keystone
.mplus start           - Start a Mythic+ run (test mode)
.mplus stop            - Stop current run
.mplus complete        - Force complete current run
.mplus info            - Display current run information
.mplus scale <level>   - Apply scaling to selected creature
.mplus affixes         - Show current week's affixes
```

### Examples

```bash
# Give yourself a +10 keystone for Utgarde Keep
.mplus keystone 574 10

# Start a test run in current dungeon
.mplus start

# Check run status
.mplus info

# Apply +15 scaling to selected boss (for testing)
.target Boss Name
.mplus scale 15
```

## Dungeon IDs

| Dungeon | Map ID |
|---------|--------|
| Utgarde Keep | 574 |
| The Nexus | 576 |
| Azjol-Nerub | 601 |
| Ahn'kahet | 619 |
| Drak'Tharon Keep | 600 |
| The Violet Hold | 608 |
| Gundrak | 604 |
| Halls of Stone | 599 |
| Halls of Lightning | 602 |
| The Oculus | 578 |
| Utgarde Pinnacle | 575 |
| The Culling of Stratholme | 595 |
| Trial of the Champion | 650 |
| Forge of Souls | 632 |
| Pit of Saron | 658 |
| Halls of Reflection | 668 |

## Developer Guide

### Creating Custom Dungeon Scripts

To add Mythic+ support to a dungeon script:

```cpp
#include "MythicPlusInstanceScript.h"

class instance_my_dungeon : public MythicPlusInstanceScript
{
public:
    instance_my_dungeon(InstanceMap* map) : MythicPlusInstanceScript(map) { }

    void OnCreatureCreate(Creature* creature) override
    {
        // Call parent to apply M+ scaling
        MythicPlusInstanceScript::OnCreatureCreate(creature);
        
        // Your custom logic here
    }
    
    // Optional: Override enemy forces per creature
    float GetCreatureForces(Creature* creature) override
    {
        switch (creature->GetEntry())
        {
            case NPC_BIG_BOSS: return 10.0f;  // Worth 10% forces
            case NPC_ELITE_MOB: return 4.0f;   // Worth 4% forces
            default: return 1.0f;               // Default 1% forces
        }
    }
};
```

### Creating Custom Affixes

```cpp
#include "Affixes/MythicPlusAffixes.h"

class MyCustomAffix : public AffixHandler
{
public:
    void OnCreatureCreate(Creature* creature, MythicPlusRunData* runData) override
    {
        // Apply effects when creature spawns
    }
    
    void Update(Map* map, MythicPlusRunData* runData, uint32 diff) override
    {
        // Periodic affix logic
    }
    
    MythicPlusAffix GetAffixType() const override { return AFFIX_CUSTOM; }
    std::string GetAffixName() const override { return "My Custom Affix"; }
    std::string GetAffixDescription() const override 
    { 
        return "Description of what the affix does."; 
    }
};

// Register in MythicPlusAffixFactory
```

### Database Schema

#### mythicplus_keystones
Stores active keystone data.

#### mythicplus_runs
Historical run data for statistics and leaderboards.

#### mythicplus_affix_rotation
Weekly affix rotations (customizable).

#### mythicplus_dungeon_forces
Configure enemy forces per creature entry.

## Troubleshooting

### Keystone Not Working
1. Check if Mythic+ system is enabled: `.mplus info`
2. Verify you're in the correct dungeon
3. Ensure you're the group leader

### Scaling Not Applied
1. Run `.mplus start` after entering dungeon
2. Check creature is properly created in instance
3. Verify scaling multipliers in config

### Timer Not Showing
1. Requires custom client patch
2. Check packet handlers are implemented
3. Verify SMSG packets are being sent

### Affixes Not Active
1. Check keystone level (affixes start at +4)
2. Verify affix rotation table has entries
3. Check server logs for affix initialization

## Performance Considerations

- System adds minimal overhead (~0.1ms per update)
- Affix checks are optimized with caching
- Database queries use prepared statements
- Scaling applied once on creature creation

## Future Enhancements

- [ ] Seasonal affixes rotation system
- [ ] Cross-realm leaderboards
- [ ] Mythic+ rating system (Rio score)
- [ ] Automated tournament mode
- [ ] Additional affixes (Inspiring, Spiteful, etc.)
- [ ] Dungeon-specific mechanics tweaks
- [ ] Weekly chest UI interface

## Credits

Developed for AzerothCore by the community.
Based on retail WoW Mythic+ system (Legion+).

## Support

For issues, questions, or contributions:
- GitHub: [AzerothCore Repository]
- Discord: [AzerothCore Discord]
- Forums: [AzerothCore Forums]

## License

This implementation is licensed under the GNU GPL v2, consistent with AzerothCore.
