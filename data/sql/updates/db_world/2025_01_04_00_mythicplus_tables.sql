-- --------------------------------------------------------
-- Mythic+ System Tables
-- Created: 2025-01-04
-- --------------------------------------------------------

-- Table for storing keystone data
DROP TABLE IF EXISTS `mythicplus_keystones`;
CREATE TABLE `mythicplus_keystones` (
  `keystoneGuid` bigint unsigned NOT NULL,
  `ownerGuid` bigint unsigned NOT NULL,
  `dungeonId` int unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL DEFAULT '2',
  `affixes` varchar(255) DEFAULT NULL COMMENT 'Comma-separated list of affix IDs',
  `depleted` tinyint(1) NOT NULL DEFAULT '0',
  `weeklyId` int unsigned NOT NULL,
  `created` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`keystoneGuid`),
  KEY `idx_owner` (`ownerGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Stores Mythic+ Keystone data';

-- Table for storing mythic+ run history
DROP TABLE IF EXISTS `mythicplus_runs`;
CREATE TABLE `mythicplus_runs` (
  `id` int unsigned NOT NULL AUTO_INCREMENT,
  `instanceId` int unsigned NOT NULL,
  `dungeonId` int unsigned NOT NULL,
  `keystoneLevel` tinyint unsigned NOT NULL,
  `affixes` varchar(255) DEFAULT NULL,
  `startTime` int unsigned NOT NULL,
  `endTime` int unsigned DEFAULT NULL,
  `completionTime` int unsigned DEFAULT NULL,
  `deathCount` int unsigned DEFAULT '0',
  `enemyForcesCompleted` float DEFAULT '0',
  `completionResult` tinyint unsigned DEFAULT '0' COMMENT '0=Failed, 1=+1, 2=+2, 3=+3',
  `keystoneOwnerGuid` bigint unsigned NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_dungeon_level` (`dungeonId`,`keystoneLevel`),
  KEY `idx_owner` (`keystoneOwnerGuid`),
  KEY `idx_completion` (`completionResult`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Stores Mythic+ run history';

-- Table for storing participant information in runs
DROP TABLE IF EXISTS `mythicplus_run_participants`;
CREATE TABLE `mythicplus_run_participants` (
  `runId` int unsigned NOT NULL,
  `playerGuid` bigint unsigned NOT NULL,
  `characterName` varchar(12) NOT NULL,
  `class` tinyint unsigned NOT NULL,
  `spec` tinyint unsigned NOT NULL,
  `itemLevel` smallint unsigned NOT NULL,
  `deaths` int unsigned DEFAULT '0',
  PRIMARY KEY (`runId`,`playerGuid`),
  KEY `idx_player` (`playerGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Stores participant data for Mythic+ runs';

-- Table for weekly affix rotations
DROP TABLE IF EXISTS `mythicplus_affix_rotation`;
CREATE TABLE `mythicplus_affix_rotation` (
  `weekId` int unsigned NOT NULL,
  `affix1` tinyint unsigned NOT NULL COMMENT 'Fortified/Tyrannical',
  `affix2` tinyint unsigned NOT NULL COMMENT 'Level 7+ affix',
  `affix3` tinyint unsigned NOT NULL COMMENT 'Level 10+ seasonal affix',
  PRIMARY KEY (`weekId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Defines weekly affix rotations';

-- Insert default affix rotation (12 week cycle)
INSERT INTO `mythicplus_affix_rotation` (`weekId`, `affix1`, `affix2`, `affix3`) VALUES
(0, 1, 3, 15),  -- Fortified, Bolstering, Prideful
(1, 2, 4, 15),  -- Tyrannical, Bursting, Prideful
(2, 1, 5, 15),  -- Fortified, Inspiring, Prideful
(3, 2, 6, 15),  -- Tyrannical, Raging, Prideful
(4, 1, 7, 15),  -- Fortified, Sanguine, Prideful
(5, 2, 8, 15),  -- Tyrannical, Spiteful, Prideful
(6, 1, 9, 15),  -- Fortified, Volcanic, Prideful
(7, 2, 10, 15), -- Tyrannical, Explosive, Prideful
(8, 1, 11, 15), -- Fortified, Quaking, Prideful
(9, 2, 12, 15), -- Tyrannical, Grievous, Prideful
(10, 1, 13, 15),-- Fortified, Necrotic, Prideful
(11, 2, 14, 15);-- Tyrannical, Storming, Prideful

-- Table for dungeon enemy forces configuration
DROP TABLE IF EXISTS `mythicplus_dungeon_forces`;
CREATE TABLE `mythicplus_dungeon_forces` (
  `dungeonId` int unsigned NOT NULL,
  `creatureEntry` int unsigned NOT NULL,
  `forces` float NOT NULL DEFAULT '1.0' COMMENT 'Percentage of total forces this creature grants',
  PRIMARY KEY (`dungeonId`,`creatureEntry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Configures enemy forces per creature in dungeons';

-- Table for seasonal/weekly best runs (leaderboard)
DROP TABLE IF EXISTS `mythicplus_leaderboard`;
CREATE TABLE `mythicplus_leaderboard` (
  `dungeonId` int unsigned NOT NULL,
  `weeklyId` int unsigned NOT NULL,
  `keystoneLevel` tinyint unsigned NOT NULL,
  `completionTime` int unsigned NOT NULL COMMENT 'Time in seconds',
  `runId` int unsigned NOT NULL,
  `ranking` int unsigned NOT NULL AUTO_INCREMENT,
  PRIMARY KEY (`dungeonId`,`weeklyId`,`ranking`),
  UNIQUE KEY `idx_ranking` (`ranking`),
  KEY `idx_run` (`runId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Tracks best Mythic+ runs for leaderboards';

-- Configuration table
DROP TABLE IF EXISTS `mythicplus_config`;
CREATE TABLE `mythicplus_config` (
  `configKey` varchar(50) NOT NULL,
  `configValue` varchar(255) NOT NULL,
  `description` text,
  PRIMARY KEY (`configKey`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Mythic+ system configuration';

INSERT INTO `mythicplus_config` (`configKey`, `configValue`, `description`) VALUES
('enabled', '1', 'Enable/disable Mythic+ system globally'),
('min_level', '2', 'Minimum keystone level'),
('max_level', '30', 'Maximum keystone level'),
('death_penalty_seconds', '5', 'Time penalty per death in seconds'),
('hp_scale_per_level', '0.08', 'Health scaling multiplier per keystone level'),
('damage_scale_per_level', '0.08', 'Damage scaling multiplier per keystone level'),
('chest_3_time_percent', '0.60', 'Time percentage for +3 chest (60%)'),
('chest_2_time_percent', '0.80', 'Time percentage for +2 chest (80%)'),
('chest_1_time_percent', '1.00', 'Time percentage for +1 chest (100%)');
