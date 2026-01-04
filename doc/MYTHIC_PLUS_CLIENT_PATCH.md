# Mythic+ Client Patch Guide for WotLK 3.3.5a

## Overview

This guide explains how to create a custom client patch to support the Mythic+ UI and features for WotLK 3.3.5a clients.

## Required Client Modifications

### 1. Custom SMSG Opcodes

Add these new opcodes to your client's `Opcodes.h`:

```cpp
// Mythic+ Custom Opcodes
#define SMSG_MYTHICPLUS_TIMER_UPDATE        0xF001  // Custom opcode
#define SMSG_MYTHICPLUS_AFFIX_INFO          0xF002
#define SMSG_MYTHICPLUS_PROGRESS_UPDATE     0xF003
#define SMSG_MYTHICPLUS_RUN_START           0xF004
#define SMSG_MYTHICPLUS_RUN_END             0xF005
#define CMSG_MYTHICPLUS_USE_KEYSTONE        0xF006
```

### 2. Packet Structures

#### SMSG_MYTHICPLUS_TIMER_UPDATE
```cpp
struct MythicPlusTimerPacket
{
    uint32 remainingTime;      // Seconds remaining
    uint32 totalTime;          // Total time for dungeon
    uint32 deathCount;         // Total deaths
    float  enemyForces;        // Current enemy forces %
    float  totalForces;        // Total forces needed %
};
```

#### SMSG_MYTHICPLUS_AFFIX_INFO
```cpp
struct MythicPlusAffixPacket
{
    uint8  keystoneLevel;
    uint8  numAffixes;
    struct {
        uint8  affixId;
        char   affixName[64];
        char   affixDesc[256];
    } affixes[4];  // Max 4 affixes
};
```

#### SMSG_MYTHICPLUS_PROGRESS_UPDATE
```cpp
struct MythicPlusProgressPacket
{
    float currentForces;
    float totalForces;
    bool  forcesComplete;
};
```

#### SMSG_MYTHICPLUS_RUN_START
```cpp
struct MythicPlusRunStartPacket
{
    uint32 dungeonId;
    uint8  keystoneLevel;
    uint32 timerDuration;
    uint8  numAffixes;
    uint8  affixes[4];
};
```

#### SMSG_MYTHICPLUS_RUN_END
```cpp
struct MythicPlusRunEndPacket
{
    bool   success;
    uint8  completionResult;  // 0=failed, 1=+1, 2=+2, 3=+3
    uint32 finalTime;
    uint32 deathCount;
    float  enemyForcesCompleted;
};
```

### 3. UI Components

#### 3.1 Mythic+ Timer Frame

Create a new frame in `FrameXML/MythicPlusTimer.xml`:

```xml
<Ui xmlns="http://www.blizzard.com/wow/ui/" 
    xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" 
    xsi:schemaLocation="http://www.blizzard.com/wow/ui/">
    
    <Frame name="MythicPlusTimerFrame" parent="UIParent" hidden="true">
        <Size x="250" y="100"/>
        <Anchors>
            <Anchor point="TOP" relativePoint="TOP">
                <Offset x="0" y="-100"/>
            </Anchor>
        </Anchors>
        
        <Backdrop bgFile="Interface\DialogFrame\UI-DialogBox-Background" 
                  edgeFile="Interface\DialogFrame\UI-DialogBox-Border" tile="true">
            <BackgroundInsets left="11" right="12" top="12" bottom="11"/>
            <TileSize val="32"/>
            <EdgeSize val="32"/>
        </Backdrop>
        
        <Layers>
            <Layer level="ARTWORK">
                <!-- Timer Text -->
                <FontString name="$parent_TimerText" inherits="GameFontNormalLarge">
                    <Anchors>
                        <Anchor point="TOP">
                            <Offset x="0" y="-15"/>
                        </Anchor>
                    </Anchors>
                </FontString>
                
                <!-- Enemy Forces Text -->
                <FontString name="$parent_ForcesText" inherits="GameFontNormal">
                    <Anchors>
                        <Anchor point="TOP">
                            <Offset x="0" y="-40"/>
                        </Anchor>
                    </Anchors>
                </FontString>
                
                <!-- Death Counter -->
                <FontString name="$parent_DeathText" inherits="GameFontNormal">
                    <Anchors>
                        <Anchor point="TOP">
                            <Offset x="0" y="-60"/>
                        </Anchor>
                    </Anchors>
                </FontString>
            </Layer>
        </Layers>
        
        <Scripts>
            <OnLoad>
                MythicPlusTimerFrame_OnLoad(self);
            </OnLoad>
            <OnUpdate>
                MythicPlusTimerFrame_OnUpdate(self, elapsed);
            </OnUpdate>
        </Scripts>
    </Frame>
</Ui>
```

#### 3.2 Mythic+ Timer Lua Script

Create `FrameXML/MythicPlusTimer.lua`:

```lua
-- MythicPlusTimer.lua

local MYTHICPLUS_UPDATE_INTERVAL = 0.5;
local timeSinceLastUpdate = 0;

-- Timer data
MythicPlusData = {
    isActive = false,
    remainingTime = 0,
    totalTime = 0,
    deathCount = 0,
    currentForces = 0,
    totalForces = 100,
    keystoneLevel = 0,
    affixes = {}
};

function MythicPlusTimerFrame_OnLoad(self)
    self:RegisterEvent("PLAYER_ENTERING_WORLD");
    self:RegisterEvent("MYTHICPLUS_TIMER_UPDATE");
    self:RegisterEvent("MYTHICPLUS_RUN_START");
    self:RegisterEvent("MYTHICPLUS_RUN_END");
    self:RegisterEvent("MYTHICPLUS_PROGRESS_UPDATE");
    self:Hide();
end

function MythicPlusTimerFrame_OnEvent(self, event, ...)
    if event == "MYTHICPLUS_RUN_START" then
        local dungeonId, level, duration, affixes = ...;
        MythicPlusData.isActive = true;
        MythicPlusData.keystoneLevel = level;
        MythicPlusData.totalTime = duration;
        MythicPlusData.remainingTime = duration;
        self:Show();
        
    elseif event == "MYTHICPLUS_RUN_END" then
        local success, result = ...;
        MythicPlusData.isActive = false;
        -- Show completion UI
        MythicPlusTimerFrame_ShowCompletion(success, result);
        
    elseif event == "MYTHICPLUS_TIMER_UPDATE" then
        local remaining, deaths, forces = ...;
        MythicPlusData.remainingTime = remaining;
        MythicPlusData.deathCount = deaths;
        MythicPlusData.currentForces = forces;
        MythicPlusTimerFrame_Update();
        
    elseif event == "MYTHICPLUS_PROGRESS_UPDATE" then
        local current, total = ...;
        MythicPlusData.currentForces = current;
        MythicPlusData.totalForces = total;
        MythicPlusTimerFrame_Update();
        
    elseif event == "PLAYER_ENTERING_WORLD" then
        if not MythicPlusData.isActive then
            self:Hide();
        end
    end
end

function MythicPlusTimerFrame_Update()
    local frame = MythicPlusTimerFrame;
    
    -- Update timer text
    local minutes = math.floor(MythicPlusData.remainingTime / 60);
    local seconds = MythicPlusData.remainingTime % 60;
    local timerText = frame:GetName() .. "_TimerText";
    
    -- Color based on time remaining
    local color = "|cff00ff00"; -- Green
    if MythicPlusData.remainingTime < MythicPlusData.totalTime * 0.3 then
        color = "|cffff0000"; -- Red
    elseif MythicPlusData.remainingTime < MythicPlusData.totalTime * 0.5 then
        color = "|cffffff00"; -- Yellow
    end
    
    _G[timerText]:SetText(color .. string.format("%d:%02d", minutes, seconds));
    
    -- Update enemy forces
    local forcesText = frame:GetName() .. "_ForcesText";
    local forcesColor = "|cffffffff";
    if MythicPlusData.currentForces >= MythicPlusData.totalForces then
        forcesColor = "|cff00ff00";
    end
    _G[forcesText]:SetText(
        forcesColor .. string.format("Enemy Forces: %.1f%%", MythicPlusData.currentForces)
    );
    
    -- Update death counter
    local deathText = frame:GetName() .. "_DeathText";
    _G[deathText]:SetText("|cffff0000Deaths: " .. MythicPlusData.deathCount);
end

function MythicPlusTimerFrame_OnUpdate(self, elapsed)
    if not MythicPlusData.isActive then
        return;
    end
    
    timeSinceLastUpdate = timeSinceLastUpdate + elapsed;
    if timeSinceLastUpdate >= MYTHICPLUS_UPDATE_INTERVAL then
        MythicPlusTimerFrame_Update();
        timeSinceLastUpdate = 0;
    end
end

function MythicPlusTimerFrame_ShowCompletion(success, result)
    -- Show completion message
    if success then
        local upgradeText = "";
        if result == 1 then
            upgradeText = "Keystone upgraded by 1!";
        elseif result == 2 then
            upgradeText = "Keystone upgraded by 2!";
        elseif result == 3 then
            upgradeText = "Keystone upgraded by 3!";
        end
        
        DEFAULT_CHAT_FRAME:AddMessage(
            "|cff00ff00Mythic+ Completed! " .. upgradeText,
            1, 1, 1
        );
    else
        DEFAULT_CHAT_FRAME:AddMessage(
            "|cffff0000Mythic+ Failed!",
            1, 1, 1
        );
    end
    
    -- Hide frame after 5 seconds
    C_Timer.After(5, function()
        MythicPlusTimerFrame:Hide();
    end);
end
```

#### 3.3 Affix Display Frame

Create `FrameXML/MythicPlusAffixes.xml`:

```xml
<Ui xmlns="http://www.blizzard.com/wow/ui/">
    <Frame name="MythicPlusAffixFrame" parent="UIParent" hidden="true">
        <Size x="300" y="150"/>
        <Anchors>
            <Anchor point="TOPRIGHT" relativePoint="TOPRIGHT">
                <Offset x="-20" y="-200"/>
            </Anchor>
        </Anchors>
        
        <Backdrop bgFile="Interface\DialogFrame\UI-DialogBox-Background" 
                  edgeFile="Interface\DialogFrame\UI-DialogBox-Border" tile="true">
            <BackgroundInsets left="11" right="12" top="12" bottom="11"/>
            <TileSize val="32"/>
            <EdgeSize val="32"/>
        </Backdrop>
        
        <Layers>
            <Layer level="ARTWORK">
                <FontString name="$parent_Title" inherits="GameFontNormalLarge">
                    <Anchors>
                        <Anchor point="TOP">
                            <Offset x="0" y="-10"/>
                        </Anchor>
                    </Anchors>
                </FontString>
            </Layer>
        </Layers>
        
        <Frames>
            <!-- Affix icons will be created dynamically -->
        </Frames>
    </Frame>
</Ui>
```

### 4. Packet Handlers

Add packet handlers in your client's `PacketHandlers.cpp`:

```cpp
void WorldSession::HandleMythicPlusTimerUpdate(WorldPacket& packet)
{
    uint32 remainingTime, totalTime, deathCount;
    float enemyForces, totalForces;
    
    packet >> remainingTime >> totalTime >> deathCount;
    packet >> enemyForces >> totalForces;
    
    // Send to UI via Lua event
    sScriptMgr->OnMythicPlusTimerUpdate(remainingTime, deathCount, enemyForces);
}

void WorldSession::HandleMythicPlusRunStart(WorldPacket& packet)
{
    uint32 dungeonId, timerDuration;
    uint8 keystoneLevel, numAffixes;
    
    packet >> dungeonId >> keystoneLevel >> timerDuration >> numAffixes;
    
    std::vector<uint8> affixes;
    for (uint8 i = 0; i < numAffixes; ++i)
    {
        uint8 affixId;
        packet >> affixId;
        affixes.push_back(affixId);
    }
    
    sScriptMgr->OnMythicPlusRunStart(dungeonId, keystoneLevel, timerDuration, affixes);
}

// Similar handlers for other packets...
```

### 5. Item Tooltip Modification

Modify `ItemTooltip.lua` to show keystone information:

```lua
-- Add to GameTooltip_SetDefaultAnchor or similar

if itemId == 138019 then  -- Mythic Keystone
    -- Parse item data to get keystone info
    local level, dungeonName, depleted = ParseKeystoneData(item);
    
    GameTooltip:AddLine("Mythic Keystone", 1, 1, 1);
    GameTooltip:AddLine(" ");
    GameTooltip:AddLine(dungeonName .. " +" .. level, 0, 1, 0);
    
    if depleted then
        GameTooltip:AddLine("Depleted", 1, 0, 0);
    end
    
    -- Show affixes
    local affixes = GetKeystoneAffixes(level);
    if #affixes > 0 then
        GameTooltip:AddLine(" ");
        GameTooltip:AddLine("Affixes:", 1, 0.82, 0);
        for _, affix in ipairs(affixes) do
            GameTooltip:AddLine("  " .. affix.name, 1, 1, 1);
        end
    end
    
    GameTooltip:AddLine(" ");
    GameTooltip:AddLine("Right-click to activate", 0, 1, 0);
end
```

## Building the Patch

### Method 1: MPQ Patch

1. Extract WoW client files
2. Modify `FrameXML.toc` to include new files
3. Add new files to `FrameXML/` folder
4. Rebuild `patch-4.MPQ` using MPQ editor
5. Place in WoW client's `Data/` folder

### Method 2: Loose Files (Development)

1. Create `Interface/FrameXML/` in WoW directory
2. Place modified files there
3. Client will load loose files over MPQ

### Required Files

```
Interface/
  FrameXML/
    MythicPlusTimer.xml
    MythicPlusTimer.lua
    MythicPlusAffixes.xml
    MythicPlusAffixes.lua
    FrameXML.toc (modified)
```

## Testing

1. Login to server with patched client
2. Use `.mplus keystone 574 10` to get a keystone
3. Enter Utgarde Keep
4. Right-click keystone to start run
5. Verify UI appears with timer and progress

## Troubleshooting

### UI Not Showing
- Check `FrameXML.toc` includes new files
- Verify MPQ patch is loaded
- Check Lua errors: `/console scriptErrors 1`

### Packets Not Received
- Verify opcodes match server implementation
- Check packet handlers are registered
- Enable network logging

### Timer Desyncs
- Server sends updates every 30 seconds
- Client should interpolate between updates
- Reset on MYTHICPLUS_TIMER_UPDATE event

## Additional Resources

- WoW UI Reference: https://wowwiki-archive.fandom.com/wiki/UI_beginner%27s_guide
- MPQ Tools: http://www.zezula.net/en/mpq/download.html
- Lua Reference: https://www.lua.org/manual/5.1/

## Credits

UI design based on retail WoW Mythic+ interface.
Adapted for WotLK 3.3.5a client by the community.
