DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261228154400');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261228154400');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Tuten'kash (Tomb Fiend, Tomb Reaver, Gong)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73490, 73510, 73550);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (7349, 7351);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 734901 AND 734999;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 735101 AND 735199;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73510, 'Razorfen Downs - Tomb Reaver',
    745, 100, 1, 0, 0, 0, 3, 18, 23, 31, 0); -- Web

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(73550, 'Razorfen Downs - Tuten\'kash',
    12252, 100, 4, 0, 0, 32, 3, 5, 16, 22, 0,  -- Web Spray
    12255, 100, 0, 0, 0, 1, 6, 12, 30, 45, 0); -- Curse of Tuten'kash

UPDATE `creature_template` SET `auras`='3616', `ai_name`='', `spell_list_id`=0 WHERE `entry`=7349;
UPDATE `creature_template` SET `auras`='12254', `ai_name`='' WHERE `entry`=7351;

-- The gong is used three times. It must neither despawn nor start a respawn time after a use.
UPDATE `gameobject` SET `spawntimesecsmin`=0, `spawntimesecsmax`=0, `animprogress`=0 WHERE `guid`=32045;

-- --------------------------------------------------------------------------------------------------
-- Belnistrasz (8516)
-- --------------------------------------------------------------------------------------------------

-- Frost Nova comes first, otherwise Fireball holds it back. It is a self AoE, target 4 lets it wait for an enemy within its radius.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(85160, 'Razorfen Downs - Belnistrasz',
    11831, 100, 4, 0, 0, 0, 6, 6, 10, 15, 0,  -- Frost Nova
    9053, 100, 1, 0, 0, 0, 1, 1, 2, 3, 0); -- Fireball

UPDATE `creature_template` SET `spell_list_id`=85160 WHERE `entry`=8516;

-- --------------------------------------------------------------------------------------------------
-- Plaguemaw the Rotting
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=73560;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73560, 'Razorfen Downs - Plaguemaw the Rotting',
    12946, 100, 4, 0, 0, 0, 3, 7, 11, 17, 0); -- Putrid Stench

-- --------------------------------------------------------------------------------------------------
-- Mordresh Fire Eye
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=73570;
DELETE FROM `creature_ai_events` WHERE `creature_id`=7357;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 735701 AND 735799;

-- Fire Nova is a self AoE, target 4 lets it wait for an enemy within its radius.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(73570, 'Razorfen Downs - Mordresh Fire Eye',
    12470, 100, 4, 0, 0, 0, 8, 12, 11, 16, 0,  -- Fire Nova
    12466, 80, 1, 0, 0, 8, 0, 0, 2, 2, 0); -- Fireball

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(735701, 0, 0, 39, 735701, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 'Mordresh Fire Eye - Start Script Speech'),
(735702, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6184, 0, 0, 0, 0, 0, 0, 0, 0, 'Mordresh Fire Eye - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(735701, 7357, 0, 1, 0, 100, 1, 5000, 5000, 36000, 36000, 735701, 0, 0, 'Mordresh Fire Eye - Speech to his Skeletons OOC'),
(735702, 7357, 0, 4, 0, 100, 0, 0, 0, 0, 0, 735702, 0, 0, 'Mordresh Fire Eye - Yell on Aggro');

-- Condition: the source is not in combat
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(735701, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4435, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Say Text'),
(735701, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Emote'),
(735701, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4436, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Say Text'),
(735701, 6, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Emote'),
(735701, 10, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Emote'),
(735701, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4437, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Say Text'),
(735701, 16, 1, 1, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 999, 'Mordresh Fire Eye - Emote');

-- --------------------------------------------------------------------------------------------------
-- Glutton
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_ai_events` WHERE `creature_id`=8567;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 856701 AND 856799;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(856701, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6185, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Yell Text'),
(856702, 0, 0, 15, 12787, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Cast Spell Thrash'),
(856702, 0, 1, 14, 8876, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Remove Aura 8876'),
(856702, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4515, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Say Text'),
(856703, 0, 0, 15, 12795, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Cast Spell Enrage'),
(856703, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4516, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Say Text'),
(856704, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6186, 0, 0, 0, 0, 0, 0, 0, 0, 'Glutton - Yell Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(856701, 8567, 0, 4, 0, 100, 0, 0, 0, 0, 0, 856701, 0, 0, 'Glutton - Yell on Aggro'),
(856702, 8567, 0, 2, 0, 100, 0, 50, 0, 0, 0, 856702, 0, 0, 'Glutton - Cast Thrash at 50% HP'),
(856703, 8567, 0, 2, 0, 100, 0, 15, 0, 0, 0, 856703, 0, 0, 'Glutton - Cast Enrage at 15% HP'),
(856704, 8567, 0, 5, 0, 100, 1, 0, 0, 1, 0, 856704, 0, 0, 'Glutton - Yell on Kill');

-- --------------------------------------------------------------------------------------------------
-- Amnennar the Coldbringer (Frost Spectre)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=73580;
DELETE FROM `creature_ai_events` WHERE `creature_id`=8585;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 858501 AND 858599;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`,
    `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`) VALUES
(73580, 'Razorfen Downs - Amnennar the Coldbringer',
    15530, 100, 1, 0, 0, 128, 0, 0, 2, 2, 0,  -- Frostbolt (range)
    15530, 80, 1, 0, 0, 64, 0, 0, 2, 6, 0,  -- Frostbolt (melee)
    15531, 100, 1, 0, 0, 64, 8, 12, 10, 15, 0,  -- Frost Nova
    13009, 100, 4, 0, 0, 0, 20, 26, 20, 30, 0); -- Amnennar's Wrath

-- Frost Spectre: despawns on evade, dies with Amnennar (generic script 8585 is started by his death event)
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(858501, 0, 0, 18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Spectre - Despawn');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(858501, 8585, 0, 7, 0, 100, 0, 0, 0, 0, 0, 858501, 0, 0, 'Frost Spectre - Despawn on Evade');

DELETE FROM `generic_scripts` WHERE `id`=8585;
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(8585, 0, 0, 15, 3617, 2, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Spectre - Cast Spell Quiet Suicide'),
(8585, 0, 1, 18, 4000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Frost Spectre - Despawn');

UPDATE `creature_ai_scripts` SET `datalong4`=100 WHERE `id`=735807; -- search radius

-- --------------------------------------------------------------------------------------------------
-- Lady Falther'ess (Holding Pen)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=146860;
DELETE FROM `creature_ai_events` WHERE `creature_id`=14686;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 1468601 AND 1468699;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`,
    `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`) VALUES
(146860, 'Razorfen Downs - Lady Falther\'ess',
    16838, 100, 1, 0, 0, 0, 12, 42, 16, 34, 0,  -- Banshee Shriek
    17105, 100, 1, 0, 0, 0, 6, 30, 13, 34, 0,  -- Banshee Curse
    22743, 100, 4, 0, 0, 0, 0, 25, 5, 25, 0,  -- Ribbon of Souls
    7645, 100, 4, 0, 0, 0, 10, 30, 30, 60, 0); -- Dominate Mind

-- She drops her disguise when the door of her pen (157819) opens.
INSERT INTO `gameobject_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(32024, 0, 0, 14, 28533, 0, 0, 0, 14686, 40, 10, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holding Pen - Lady Falther\'ess Remove Aura Transform'),
(32024, 0, 1, 15, 28126, 2, 0, 0, 14686, 40, 10, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holding Pen - Lady Falther\'ess Cast Spell Spirit Particles (purple)'),
(32024, 0, 2, 22, 21, 1, 0, 0, 14686, 40, 10, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holding Pen - Lady Falther\'ess Set Faction'),
(32024, 0, 3, 0, 0, 0, 0, 0, 14686, 40, 10, 18, 12429, 0, 0, 0, 0, 0, 0, 0, 0, 'Holding Pen - Lady Falther\'ess Yell Text');

-- An evade brings back her template aura
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(1468601, 0, 0, 14, 28533, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Falther\'ess - Remove Aura Transform'),
(1468601, 0, 1, 15, 28126, 2, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Lady Falther\'ess - Cast Spell Spirit Particles (purple)');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(1468601, 14686, 0, 21, 0, 100, 0, 0, 0, 0, 0, 1468601, 0, 0, 'Lady Falther\'ess - Stay Transformed on Reached Home');

-- --------------------------------------------------------------------------------------------------
-- Trash: Withered Warrior (7327), Withered Reaver (7328), Withered Quilguard (7329), Withered Spearhide (7332)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73270, 73280, 73320);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (7327, 7328, 7329, 7332);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 732701 AND 732799;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 732801 AND 732899;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 732901 AND 732999;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 733201 AND 733299;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73280, 'Razorfen Downs - Withered Reaver',
    11427, 100, 1, 0, 0, 0, 8, 21, 11, 21, 0); -- Cleave

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(73320, 'Razorfen Downs - Withered Spearhide',
    11397, 100, 4, 0, 0, 0, 8, 12, 6, 17, 0,  -- Diseased Shot
    6660, 100, 1, 0, 0, 8, 0, 0, 2, 4, 0); -- Shoot

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(732701, 0, 0, 15, 8599, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Warrior - Cast Spell Enrage'),
(732701, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7798, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Warrior - Say Text'),
(732702, 0, 0, 15, 6268, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Warrior - Cast Spell Rushing Charge'),
(732801, 0, 0, 15, 8599, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Reaver - Cast Spell Enrage'),
(732801, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7798, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Reaver - Say Text'),
(732901, 0, 0, 15, 8599, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Quilguard - Cast Spell Enrage'),
(732901, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7798, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Quilguard - Say Text'),
(733201, 0, 0, 15, 8599, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Spearhide - Cast Spell Enrage'),
(733201, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7798, 0, 0, 0, 0, 0, 0, 0, 0, 'Withered Spearhide - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(732701, 7327, 0, 2, 0, 100, 5, 25, 0, 120000, 125000, 732701, 0, 0, 'Withered Warrior - Cast Enrage at 25% HP'),
(732702, 7327, 0, 9, 0, 100, 13, 10, 60, 7000, 9000, 732702, 0, 0, 'Withered Warrior - Cast Rushing Charge'),
(732801, 7328, 0, 2, 0, 100, 5, 25, 0, 120000, 125000, 732801, 0, 0, 'Withered Reaver - Cast Enrage at 25% HP'),
(732901, 7329, 0, 2, 0, 100, 5, 25, 0, 120000, 125000, 732901, 0, 0, 'Withered Quilguard - Cast Enrage at 25% HP'),
(733201, 7332, 0, 2, 0, 100, 5, 25, 0, 120000, 125000, 733201, 0, 0, 'Withered Spearhide - Cast Enrage at 25% HP');

UPDATE `creature_template` SET `spell_list_id`=0 WHERE `entry`=7327;
UPDATE `creature_template` SET `auras`='11441' WHERE `entry`=7329;

-- --------------------------------------------------------------------------------------------------
-- Trash: Death's Head Geomancer (7335), Death's Head Necromancer (7337)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73350, 73370);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (7335, 7337);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 733501 AND 733599;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 733701 AND 733799;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(73350, 'Razorfen Downs - Death\'s Head Geomancer',
    11436, 100, 4, 0, 0, 0, 5, 19, 8, 20, 0,  -- Slow
    8814, 100, 4, 0, 0, 0, 4, 15, 18, 29, 0,  -- Flame Spike
    9053, 100, 1, 0, 0, 8, 0, 0, 2, 2, 0),  -- Fireball
(73370, 'Razorfen Downs - Death\'s Head Necromancer',
    11443, 100, 1, 0, 0, 0, 5, 19, 7, 22, 0,  -- Cripple
    11445, 100, 0, 0, 0, 0, 8, 22, 8, 21, 0,  -- Bone Armor
    9613, 100, 1, 0, 0, 8, 0, 0, 2, 2, 0); -- Shadow Bolt

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(733501, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Geomancer - Flee'),
(733701, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Necromancer - Flee'),
(733702, 0, 0, 15, 12420, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Necromancer - Cast Spell Summon Skeletal Servant');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(733501, 7335, 0, 2, 0, 100, 4, 15, 0, 0, 0, 733501, 0, 0, 'Death\'s Head Geomancer - Flee at 15% HP'),
(733701, 7337, 0, 2, 0, 100, 4, 15, 0, 0, 0, 733701, 0, 0, 'Death\'s Head Necromancer - Flee at 15% HP'),
(733702, 7337, 0, 1, 0, 100, 0, 1000, 1000, 0, 0, 733702, 0, 0, 'Death\'s Head Necromancer - Summon Skeletal Servant on Spawn');

-- --------------------------------------------------------------------------------------------------
-- Trash: Skeletal Shadowcaster (7340), Skeletal Summoner (7342)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73400, 73420);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(73400, 'Razorfen Downs - Skeletal Shadowcaster',
    12248, 100, 4, 0, 0, 32, 5, 10, 20, 30, 0,  -- Amplify Damage
    9613, 100, 1, 0, 0, 8, 0, 1, 2, 2, 0); -- Shadow Bolt

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(73420, 'Razorfen Downs - Skeletal Summoner',
    11980, 100, 1, 0, 0, 32, 6, 10, 18, 31, 0,  -- Curse of Weakness
    12258, 100, 0, 0, 0, 0, 10, 20, 40, 45, 734201,  -- Summon Shadowcaster
    9532, 100, 1, 0, 0, 8, 0, 0, 2, 2, 0); -- Lightning Bolt

INSERT INTO `creature_spells_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(734201, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 741, 0, 0, 0, 0, 0, 0, 0, 0, 'Skeletal Summoner - Say Text');

-- --------------------------------------------------------------------------------------------------
-- Trash: Splinterbone Skeleton (7343), Splinterbone Warrior (7344), Splinterbone Captain (7345), Splinterbone Centurion (7346)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73450, 73460);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (7344, 7345);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 734401 AND 734499;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 734501 AND 734599;

-- Thunderclap is a self AoE, target 4 lets it wait for an enemy within its radius.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73440, 'Razorfen Downs - Splinterbone Warrior',
    11971, 100, 1, 0, 0, 0, 4, 16, 5, 19, 0),  -- Sunder Armor
(73460, 'Razorfen Downs - Splinterbone Centurion',
    8078, 100, 4, 0, 0, 0, 4, 19, 14, 29, 0); -- Thunderclap

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(73450, 'Razorfen Downs - Splinterbone Captain',
    12461, 100, 1, 0, 0, 0, 5, 9, 7, 12, 0,  -- Backhand
    9128, 100, 0, 0, 0, 0, 5, 18, 31, 35, 0); -- Battle Shout

UPDATE `creature_template` SET `ai_name`='', `spell_list_id`=73440 WHERE `entry`=7344;
UPDATE `creature_template` SET `ai_name`='' WHERE `entry`=7345;

-- The patrols run
UPDATE `creature_template` SET `flags_extra`=64 WHERE `entry`=7343;

-- --------------------------------------------------------------------------------------------------
-- Trash: Boneflayer Ghoul (7347), Thorn Eater Ghoul (7348)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73470, 73480);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73470, 'Razorfen Downs - Boneflayer Ghoul',
    11427, 100, 1, 0, 0, 0, 4, 16, 6, 12, 0),  -- Cleave
(73480, 'Razorfen Downs - Thorn Eater Ghoul',
    12538, 100, 1, 0, 0, 0, 4, 12, 8, 13, 0); -- Ravenous Claw

UPDATE `creature_template` SET `auras`='12539' WHERE `entry` IN (7347, 7348);

-- --------------------------------------------------------------------------------------------------
-- Trash: Frozen Soul (7352), Freezing Spirit (7353)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (73520, 73530);

-- Both are self AoEs, target 4 lets them wait for an enemy within their radius.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(73520, 'Razorfen Downs - Frozen Soul',
    12528, 100, 4, 0, 0, 0, 5, 18, 16, 23, 0),  -- Silence
(73530, 'Razorfen Downs - Freezing Spirit',
    15532, 100, 4, 0, 0, 0, 4, 19, 11, 18, 0); -- Frost Nova

UPDATE `creature_template` SET `auras`='12529 8278' WHERE `entry` IN (7352, 7353);

-- --------------------------------------------------------------------------------------------------
-- Trash: Battle Boar Horror (7334)
-- --------------------------------------------------------------------------------------------------

-- One or two boars per pack: a spawn brings a second one along with a chance of 20%
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(540, 52, 31980, 0, 0, 0, 0),
(541, 52, 42787, 0, 0, 0, 0);

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(733401, 0, 0, 39, 733401, 0, 0, 0, 0, 0, 0, 4, 100, 0, 0, 0, 0, 0, 0, 0, 0, 'Battle Boar Horror - Start Script Second Boar');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(733401, 7334, 0, 11, 0, 100, 1, 0, 0, 0, 0, 733401, 0, 0, 'Battle Boar Horror - Second Boar on Spawn');

-- Condition 1000: the source is alive
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(733401, 1, 0, 39, 733402, 0, 0, 0, 0, 0, 0, 4, 20, 0, 0, 0, 0, 0, 0, 0, 1000, 'Battle Boar Horror - Start Script Summon Second Boar'),
(733402, 0, 0, 10, 7334, 0, 1, 100, 0, 0, 0, 4, 8, 733403, -1, 7, 2528.647, 955.65, 49.467, 0.157, 540, 'Battle Boar Horror - Summon Second Boar (north)'),
(733402, 0, 1, 10, 7334, 0, 1, 100, 0, 0, 0, 4, 8, 733403, -1, 7, 2494.628, 748.792, 42.933, 4.59, 541, 'Battle Boar Horror - Summon Second Boar (south)'),
(733403, 0, 0, 78, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 1.571, 0, 'Battle Boar Horror - Join the First Boar');

-- The boars run
UPDATE `creature_template` SET `ai_name`='EventAI', `flags_extra`=64 WHERE `entry`=7334;

-- --------------------------------------------------------------------------------------------------
-- Instance: Spawns
-- --------------------------------------------------------------------------------------------------

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`) VALUES
(8021, 7327, 7332, 7335, 129, 2566.5, 968, 51.12, 5.6127, 7200, 7200, 0, 100, 100, 0),
(8164, 7327, 7332, 7335, 129, 2568.02, 951.3, 52.81, 5.3175, 7200, 7200, 0, 100, 100, 0),
(8510, 7328, 7329, 7337, 129, 2535.8, 756.9, 55, 3.1212, 7200, 7200, 0, 100, 100, 0);

-- Below the floor
UPDATE `creature` SET `position_z`=44.75 WHERE `guid`=42725;

-- Wander distance
UPDATE `creature` SET `wander_distance`=1, `movement_type`=1 WHERE `guid` IN (13363, 31957);
UPDATE `creature` SET `wander_distance`=3, `movement_type`=1 WHERE `guid` IN (31962, 31978, 31979, 42788, 42789);
UPDATE `creature` SET `wander_distance`=4 WHERE `guid`=31776;

-- --------------------------------------------------------------------------------------------------
-- Instance: Random entries per spawn
-- --------------------------------------------------------------------------------------------------

UPDATE `creature` SET `id`=7327, `id2`=7332, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (28776, 31766, 31953);
UPDATE `creature` SET `id`=7327, `id2`=7332, `id3`=7335, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (28777, 31767, 31775, 31780, 31955, 31956, 31968);
UPDATE `creature` SET `id`=7327, `id2`=7335, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid`=31969;
UPDATE `creature` SET `id`=7328, `id2`=7329, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (42699, 42701, 42712, 87159);
UPDATE `creature` SET `id`=7328, `id2`=7329, `id3`=7337, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31966, 33694, 42672, 42673, 42674, 42677, 42700, 42702, 42713, 42718, 42790, 42794, 44452, 44467, 45091, 45538, 85583);
UPDATE `creature` SET `id`=7328, `id2`=7337, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31974, 31979, 32009, 42675, 42786, 87160);
UPDATE `creature` SET `id`=7329, `id2`=7337, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31975, 42671, 42711, 42717, 42791);
UPDATE `creature` SET `id`=7332, `id2`=7333, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (13365, 31957, 31961);
UPDATE `creature` SET `id`=7341, `id2`=7344, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid`=87279;
UPDATE `creature` SET `id`=7341, `id2`=7344, `id3`=7348, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42684, 42690, 42698, 42705, 87196, 87199, 87220, 87221, 87222, 87270);
UPDATE `creature` SET `id`=7341, `id2`=7344, `id3`=7348, `id4`=7352, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31976, 42687, 42703, 87198, 87268, 87281);
UPDATE `creature` SET `id`=7341, `id2`=7344, `id3`=7352, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid`=87224;
UPDATE `creature` SET `id`=7341, `id2`=7348, `id3`=7352, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42678, 42681, 42696, 42716, 87226, 87227);
UPDATE `creature` SET `id`=7342, `id2`=7345, `id3`=7346, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (87203, 87229, 87231, 87243);
UPDATE `creature` SET `id`=7342, `id2`=7346, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (87202, 87204, 87213, 87233, 87235);
UPDATE `creature` SET `id`=7342, `id2`=7346, `id3`=7347, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42721, 87215, 87228);
UPDATE `creature` SET `id`=7342, `id2`=7346, `id3`=7347, `id4`=7353, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42724, 87255);
UPDATE `creature` SET `id`=7342, `id2`=7346, `id3`=7353, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid`=87271;
UPDATE `creature` SET `id`=7342, `id2`=7347, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid`=13358;
UPDATE `creature` SET `id`=7342, `id2`=7347, `id3`=7353, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (13360, 13362, 87205, 87206);
UPDATE `creature` SET `id`=7344, `id2`=7348, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (31977, 42706, 42707, 87269, 87282);
UPDATE `creature` SET `id`=7344, `id2`=7348, `id3`=7352, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42689, 42704, 87197, 87223, 87258, 87260, 87261, 87276, 87277, 87280);
UPDATE `creature` SET `id`=7344, `id2`=7352, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42691, 87259);
UPDATE `creature` SET `id`=7345, `id2`=7346, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (42723, 42725, 87201, 87232);
UPDATE `creature` SET `id`=7346, `id2`=7347, `id3`=0, `id4`=0, `id5`=0 WHERE `guid` IN (31972, 42682, 42720, 87212, 87216, 87237, 87248, 87256, 87267, 87278);
UPDATE `creature` SET `id`=7346, `id2`=7347, `id3`=7353, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31764, 31765, 42692, 42694, 87217, 87218, 87238, 87240, 87244, 87247, 87253, 87265, 87266);
UPDATE `creature` SET `id`=7346, `id2`=7353, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (31763, 87239, 87245, 87264);
UPDATE `creature` SET `id`=7347, `id2`=7353, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (13359, 28783, 42693);
UPDATE `creature` SET `id`=7348, `id2`=7352, `id3`=0, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (42695, 42715);

-- --------------------------------------------------------------------------------------------------
-- Instance: Patrols and linked groups
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_movement` WHERE `id` IN (28777, 31980, 42678, 42681, 42709, 42710, 42787, 87205, 87206, 87210, 87211, 87226, 87227);

-- Patrol at the entrance
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(28777, 1, 2581.99, 1030.58, 50.9, 100, 0, 0, 0, 0),
(28777, 2, 2575.91, 1022.24, 51.34, 100, 0, 0, 0, 0),
(28777, 3, 2574.52, 1018.79, 51.75, 100, 0, 0, 0, 0),
(28777, 4, 2573.53, 1012.51, 52.83, 100, 0, 0, 0, 0),
(28777, 5, 2574.42, 1004.95, 53.01, 100, 0, 0, 0, 0),
(28777, 6, 2578.06, 1000.97, 53.75, 100, 0, 0, 0, 0),
(28777, 7, 2585.56, 994.67, 54.38, 100, 0, 0, 0, 0),
(28777, 8, 2589.77, 990.06, 54.55, 100, 0, 0, 0, 0),
(28777, 9, 2596.69, 979.73, 53.53, 100, 0, 0, 0, 0),
(28777, 10, 2598.51, 971.71, 53.07, 100, 0, 0, 0, 0),
(28777, 11, 2594.41, 984.44, 53.87, 100, 0, 0, 0, 0),
(28777, 12, 2587.03, 994.36, 54.52, 100, 0, 0, 0, 0),
(28777, 13, 2581.69, 999.03, 54.15, 100, 0, 0, 0, 0),
(28777, 14, 2576.57, 1002.45, 53.51, 100, 0, 0, 0, 0),
(28777, 15, 2574.03, 1007.9, 53.06, 100, 0, 0, 0, 0),
(28777, 16, 2574.04, 1014.23, 52.52, 100, 0, 0, 0, 0),
(28777, 17, 2574.77, 1018.09, 51.84, 100, 0, 0, 0, 0),
(28777, 18, 2577.26, 1024.27, 51.05, 100, 0, 0, 0, 0),
(28777, 19, 2589.68, 1036.61, 50.91, 100, 0, 0, 0, 0),
(28777, 20, 2596.92, 1049.96, 53.7, 100, 0, 0, 0, 0),
(28777, 21, 2597.69, 1057.74, 54.49, 100, 0, 0, 0, 0),
(28777, 22, 2595.76, 1067.48, 54.78, 100, 0, 0, 0, 0),
(28777, 23, 2597.69, 1057.74, 54.49, 100, 0, 0, 0, 0),
(28777, 24, 2596.92, 1049.96, 53.7, 100, 0, 0, 0, 0),
(28777, 25, 2594.79, 1042.95, 52.51, 100, 0, 0, 0, 0),
(28777, 26, 2589.68, 1036.61, 50.91, 100, 0, 0, 0, 0);

-- Battle Boar Horror, north
UPDATE `creature` SET `position_x`=2528.647, `position_y`=955.65, `position_z`=49.467, `orientation`=0.157, `spawntimesecsmin`=90, `spawntimesecsmax`=900, `movement_type`=2 WHERE `guid`=31980;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(31980, 1, 2525.71, 947.63, 49.1, 100, 0, 0, 0, 0),
(31980, 2, 2522.64, 938.4, 48.06, 100, 0, 0, 0, 0),
(31980, 3, 2518.92, 930.34, 47.32, 100, 0, 0, 0, 0),
(31980, 4, 2522.18, 921.8, 46.13, 100, 0, 0, 0, 0),
(31980, 5, 2529.75, 917.42, 46, 100, 0, 0, 0, 0),
(31980, 6, 2540.7, 910.1, 46.28, 100, 0, 0, 0, 0),
(31980, 7, 2548.02, 898.42, 47.8, 100, 0, 0, 0, 0),
(31980, 8, 2542.31, 909.5, 46.27, 100, 0, 0, 0, 0),
(31980, 9, 2528.88, 918.21, 46, 100, 0, 0, 0, 0),
(31980, 10, 2519.72, 924.55, 46.49, 100, 0, 0, 0, 0),
(31980, 11, 2520.46, 933.33, 47.74, 100, 0, 0, 0, 0),
(31980, 12, 2522.64, 938.4, 48.06, 100, 0, 0, 0, 0),
(31980, 13, 2527.27, 951.06, 49.31, 100, 0, 0, 0, 0),
(31980, 14, 2533.26, 962.23, 49.63, 100, 0, 0, 0, 0),
(31980, 15, 2540.54, 972.89, 50.26, 100, 0, 0, 0, 0),
(31980, 16, 2549.9, 975.15, 50.35, 100, 0, 0, 0, 0),
(31980, 17, 2557.7, 969.74, 50.78, 100, 0, 0, 0, 0),
(31980, 18, 2565.26, 965.25, 51.4, 100, 0, 0, 0, 0),
(31980, 19, 2577.78, 959.08, 51.99, 100, 0, 0, 0, 0),
(31980, 20, 2584.46, 957.25, 52.26, 100, 0, 0, 0, 0),
(31980, 21, 2594.35, 963.77, 52.52, 100, 0, 0, 0, 0),
(31980, 22, 2596.49, 972.78, 52.91, 100, 0, 0, 0, 0),
(31980, 23, 2595.78, 981.59, 53.85, 100, 0, 0, 0, 0),
(31980, 24, 2590.62, 989.79, 54.5, 100, 0, 0, 0, 0),
(31980, 25, 2580.21, 998.58, 54.1, 100, 0, 0, 0, 0),
(31980, 26, 2570.53, 1008.28, 52.7, 100, 0, 0, 0, 0),
(31980, 27, 2580.53, 998.66, 54.14, 100, 0, 0, 0, 0),
(31980, 28, 2589.86, 991.53, 54.62, 100, 0, 0, 0, 0),
(31980, 29, 2595.6, 982.66, 53.93, 100, 0, 0, 0, 0),
(31980, 30, 2598.22, 973.06, 53.12, 100, 0, 0, 0, 0),
(31980, 31, 2594.23, 963.46, 52.48, 100, 0, 0, 0, 0),
(31980, 32, 2587.02, 955.03, 52.43, 100, 0, 0, 0, 0),
(31980, 33, 2579.44, 951.98, 52.77, 100, 0, 0, 0, 0),
(31980, 34, 2565.24, 963.17, 51.66, 100, 0, 0, 0, 0),
(31980, 35, 2553.34, 972.9, 50.68, 100, 0, 0, 0, 0),
(31980, 36, 2545.23, 976.04, 50.24, 100, 0, 0, 0, 0),
(31980, 37, 2539.62, 972.41, 50.1, 100, 0, 0, 0, 0),
(31980, 38, 2532.34, 960.47, 49.59, 100, 0, 0, 0, 0);

-- Battle Boar Horror, south
UPDATE `creature` SET `position_x`=2494.628, `position_y`=748.792, `position_z`=42.933, `orientation`=4.59, `spawntimesecsmin`=90, `spawntimesecsmax`=900, `movement_type`=2 WHERE `guid`=42787;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(42787, 1, 2495.41, 748.62, 42.88, 100, 0, 0, 0, 0),
(42787, 2, 2504.47, 753.48, 39.96, 100, 0, 0, 0, 0),
(42787, 3, 2517.79, 746.63, 40.25, 100, 0, 0, 0, 0),
(42787, 4, 2520.21, 724.11, 41.02, 100, 0, 0, 0, 0),
(42787, 5, 2516.43, 713.21, 43.81, 100, 0, 0, 0, 0),
(42787, 6, 2513.32, 704.33, 46.96, 100, 0, 0, 0, 0),
(42787, 7, 2517.96, 717.4, 42.71, 100, 0, 0, 0, 0),
(42787, 8, 2521.52, 728.47, 40.44, 100, 0, 0, 0, 0),
(42787, 9, 2516.89, 746.32, 40.25, 100, 0, 0, 0, 0),
(42787, 10, 2514.1, 752.16, 39.91, 100, 0, 0, 0, 0),
(42787, 11, 2503.79, 771.08, 39.66, 100, 0, 0, 0, 0),
(42787, 12, 2500.95, 788.82, 39.7, 100, 0, 0, 0, 0),
(42787, 13, 2508.1, 791.29, 41.21, 100, 0, 0, 0, 0),
(42787, 14, 2519.83, 796.83, 44.4, 100, 0, 0, 0, 0),
(42787, 15, 2533.24, 786.56, 46.76, 100, 0, 0, 0, 0),
(42787, 16, 2535.55, 779.59, 46.54, 100, 0, 0, 0, 0),
(42787, 17, 2544.17, 769.32, 48.37, 100, 0, 0, 0, 0),
(42787, 18, 2552.21, 756.18, 52.5, 100, 0, 0, 0, 0),
(42787, 19, 2547.26, 764.59, 49.84, 100, 0, 0, 0, 0),
(42787, 20, 2536.21, 780.68, 46.77, 100, 0, 0, 0, 0),
(42787, 21, 2533.18, 788.21, 46.7, 100, 0, 0, 0, 0),
(42787, 22, 2526.57, 799.27, 45.09, 100, 0, 0, 0, 0),
(42787, 23, 2507, 792.31, 41, 100, 0, 0, 0, 0),
(42787, 24, 2497.76, 788.51, 39.44, 100, 0, 0, 0, 0),
(42787, 25, 2493.94, 792.41, 40.13, 100, 0, 0, 0, 0),
(42787, 26, 2489.35, 799.53, 42.07, 100, 0, 0, 0, 0),
(42787, 27, 2486.5, 809.05, 43.07, 100, 0, 0, 0, 0),
(42787, 28, 2486.58, 816.27, 43.21, 100, 0, 0, 0, 0),
(42787, 29, 2488.61, 800.66, 42.43, 100, 0, 0, 0, 0),
(42787, 30, 2491.81, 795.85, 40.85, 100, 0, 0, 0, 0),
(42787, 31, 2495.31, 788.53, 39.45, 100, 0, 0, 0, 0),
(42787, 32, 2500.84, 777.95, 39.45, 100, 0, 0, 0, 0),
(42787, 33, 2505.9, 766.95, 39.62, 100, 0, 0, 0, 0),
(42787, 34, 2506.7, 755.25, 39.65, 100, 0, 0, 0, 0);

-- Room below the ramp
UPDATE `creature` SET `position_x`=2479.27, `position_y`=979.22, `position_z`=23.43, `orientation`=4.819, `movement_type`=2 WHERE `guid`=42678;
UPDATE `creature` SET `position_x`=2481.259, `position_y`=979.433, `position_z`=23.43, `orientation`=4.819, `movement_type`=0 WHERE `guid`=42681;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(42678, 1, 2480.04, 972.03, 23.5, 100, 0, 0, 0, 0),
(42678, 2, 2480.81, 962.82, 23.47, 100, 0, 0, 0, 0),
(42678, 3, 2477.92, 948.64, 23.57, 100, 0, 0, 0, 0),
(42678, 4, 2472.72, 932.66, 23.77, 100, 0, 0, 0, 0),
(42678, 5, 2477.92, 948.64, 23.57, 100, 0, 0, 0, 0),
(42678, 6, 2480.81, 962.82, 23.47, 100, 0, 0, 0, 0),
(42678, 7, 2480.04, 972.03, 23.5, 100, 0, 0, 0, 0),
(42678, 8, 2479.27, 979.22, 23.43, 100, 0, 0, 0, 0);

-- Ramp
UPDATE `creature` SET `position_x`=2467.09, `position_y`=893.7, `position_z`=28.31, `orientation`=4.417, `movement_type`=2 WHERE `guid`=42695;
UPDATE `creature` SET `position_x`=2469.003, `position_y`=893.117, `position_z`=28.31, `orientation`=4.417, `movement_type`=0 WHERE `guid`=42715;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(42695, 1, 2463.21, 880.97, 30.01, 100, 0, 0, 0, 0),
(42695, 2, 2455.34, 869.6, 34.74, 100, 0, 0, 0, 0),
(42695, 3, 2451.46, 855.72, 38.82, 100, 0, 0, 0, 0),
(42695, 4, 2447.02, 847.36, 40.61, 100, 0, 0, 0, 0),
(42695, 5, 2444.33, 838.12, 41.96, 100, 0, 0, 0, 0),
(42695, 6, 2443.28, 831.99, 42, 100, 0, 0, 0, 0),
(42695, 7, 2442.38, 823.15, 42.1, 100, 0, 0, 0, 0),
(42695, 8, 2441.92, 817.15, 42.22, 100, 0, 0, 0, 0),
(42695, 9, 2442.42, 798.1, 42.45, 100, 0, 0, 0, 0),
(42695, 10, 2441.92, 817.15, 42.22, 100, 0, 0, 0, 0),
(42695, 11, 2442.38, 823.15, 42.1, 100, 0, 0, 0, 0),
(42695, 12, 2443.28, 831.99, 42, 100, 0, 0, 0, 0),
(42695, 13, 2444.33, 838.12, 41.96, 100, 0, 0, 0, 0),
(42695, 14, 2447.02, 847.36, 40.61, 100, 0, 0, 0, 0),
(42695, 15, 2451.46, 855.72, 38.82, 100, 0, 0, 0, 0),
(42695, 16, 2455.34, 869.6, 34.74, 100, 0, 0, 0, 0),
(42695, 17, 2463.21, 880.97, 30.01, 100, 0, 0, 0, 0),
(42695, 18, 2467.09, 893.7, 28.31, 100, 0, 0, 0, 0);

-- Upper ring and side arm
UPDATE `creature` SET `position_x`=2393.1, `position_y`=993.04, `position_z`=53.03, `orientation`=6.269, `movement_type`=2 WHERE `guid`=87206;
UPDATE `creature` SET `position_x`=2393.128, `position_y`=995.04, `position_z`=53.03, `orientation`=6.269, `movement_type`=0 WHERE `guid`=87205;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(87206, 1, 2405.92, 992.86, 51.51, 100, 0, 0, 0, 0),
(87206, 2, 2416.83, 995.36, 49.7, 100, 0, 0, 0, 0),
(87206, 3, 2426.18, 991.04, 49.24, 100, 0, 0, 0, 0),
(87206, 4, 2429.7, 982.89, 48.35, 100, 0, 0, 0, 0),
(87206, 5, 2427.61, 974.25, 48.02, 100, 0, 0, 0, 0),
(87206, 6, 2424.76, 961.66, 46.1, 100, 0, 0, 0, 0),
(87206, 7, 2423.55, 949.87, 45.43, 100, 0, 0, 0, 0),
(87206, 8, 2419.68, 941.52, 45.13, 100, 0, 0, 0, 0),
(87206, 9, 2415.44, 931.6, 43.96, 100, 0, 0, 0, 0),
(87206, 10, 2403.72, 928.13, 42.63, 100, 0, 0, 0, 0),
(87206, 11, 2391.64, 927.3, 41.28, 100, 0, 0, 0, 0),
(87206, 12, 2378.76, 934.45, 42.02, 100, 0, 0, 0, 0),
(87206, 13, 2367.06, 941.58, 42.12, 100, 0, 0, 0, 0),
(87206, 14, 2358.13, 948.8, 41.71, 100, 0, 0, 0, 0),
(87206, 15, 2350.24, 960.29, 42.38, 100, 0, 0, 0, 0),
(87206, 16, 2349.08, 970.89, 41.17, 100, 0, 0, 0, 0),
(87206, 17, 2354.7, 982.77, 39.43, 100, 0, 0, 0, 0),
(87206, 18, 2360.89, 995.26, 38.38, 100, 0, 0, 0, 0),
(87206, 19, 2367.26, 1004.19, 38.26, 100, 0, 0, 0, 0),
(87206, 20, 2373.77, 1009.86, 38.08, 100, 0, 0, 0, 0),
(87206, 21, 2382.41, 1011.62, 38.4, 100, 0, 0, 0, 0),
(87206, 22, 2396.7, 1011.17, 38.24, 100, 0, 0, 0, 0),
(87206, 23, 2409.51, 1012.39, 37.6, 100, 0, 0, 0, 0),
(87206, 24, 2421.82, 1016.15, 37.28, 100, 0, 0, 0, 0),
(87206, 25, 2430.43, 1014.67, 36.97, 100, 0, 0, 0, 0),
(87206, 26, 2437.46, 1010.64, 37.83, 100, 0, 0, 0, 0),
(87206, 27, 2443.79, 1003.34, 38.76, 100, 0, 0, 0, 0),
(87206, 28, 2448.87, 990.78, 36.87, 100, 0, 0, 0, 0),
(87206, 29, 2443.79, 1003.34, 38.76, 100, 0, 0, 0, 0),
(87206, 30, 2437.46, 1010.64, 37.83, 100, 0, 0, 0, 0),
(87206, 31, 2430.43, 1014.67, 36.97, 100, 0, 0, 0, 0),
(87206, 32, 2421.82, 1016.15, 37.28, 100, 0, 0, 0, 0),
(87206, 33, 2409.51, 1012.39, 37.6, 100, 0, 0, 0, 0),
(87206, 34, 2396.7, 1011.17, 38.24, 100, 0, 0, 0, 0),
(87206, 35, 2382.41, 1011.62, 38.4, 100, 0, 0, 0, 0),
(87206, 36, 2373.77, 1009.86, 38.08, 100, 0, 0, 0, 0),
(87206, 37, 2367.26, 1004.19, 38.26, 100, 0, 0, 0, 0),
(87206, 38, 2360.89, 995.26, 38.38, 100, 0, 0, 0, 0),
(87206, 39, 2354.7, 982.77, 39.43, 100, 0, 0, 0, 0),
(87206, 40, 2349.08, 970.89, 41.17, 100, 0, 0, 0, 0),
(87206, 41, 2350.24, 960.29, 42.38, 100, 0, 0, 0, 0),
(87206, 42, 2358.13, 948.8, 41.71, 100, 0, 0, 0, 0),
(87206, 43, 2367.06, 941.58, 42.12, 100, 0, 0, 0, 0),
(87206, 44, 2378.76, 934.45, 42.02, 100, 0, 0, 0, 0),
(87206, 45, 2391.64, 927.3, 41.28, 100, 0, 0, 0, 0),
(87206, 46, 2403.72, 928.13, 42.63, 100, 0, 0, 0, 0),
(87206, 47, 2415.44, 931.6, 43.96, 100, 0, 0, 0, 0),
(87206, 48, 2419.68, 941.52, 45.13, 100, 0, 0, 0, 0),
(87206, 49, 2423.55, 949.87, 45.43, 100, 0, 0, 0, 0),
(87206, 50, 2424.76, 961.66, 46.1, 100, 0, 0, 0, 0),
(87206, 51, 2427.61, 974.25, 48.02, 100, 0, 0, 0, 0),
(87206, 52, 2429.7, 982.89, 48.35, 100, 0, 0, 0, 0),
(87206, 53, 2426.18, 991.04, 49.24, 100, 0, 0, 0, 0),
(87206, 54, 2416.83, 995.36, 49.7, 100, 0, 0, 0, 0),
(87206, 55, 2405.92, 992.86, 51.51, 100, 0, 0, 0, 0),
(87206, 56, 2393.1, 993.04, 53.03, 100, 0, 0, 0, 0);

-- Splinterbone Skeletons, upper ring
UPDATE `creature` SET `position_x`=2421.882, `position_y`=940.375, `position_z`=44.765, `orientation`=4.346, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=2 WHERE `guid`=87210;
UPDATE `creature` SET `position_x`=2419.727, `position_y`=941.148, `position_z`=45.139, `orientation`=4.346, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=0 WHERE `guid`=87211;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(87210, 1, 2417.72, 941.46, 45.31, 100, 0, 0, 0, 0),
(87210, 2, 2405.5, 927.8, 42.93, 100, 0, 0, 0, 0),
(87210, 3, 2387.96, 932.2, 41.89, 100, 0, 0, 0, 0),
(87210, 4, 2375.3, 936.29, 41.83, 100, 0, 0, 0, 0),
(87210, 5, 2364.34, 944.89, 42, 100, 0, 0, 0, 0),
(87210, 6, 2357.52, 953.06, 41.47, 100, 0, 0, 0, 0),
(87210, 7, 2349.11, 960.72, 42.8, 100, 0, 0, 0, 0),
(87210, 8, 2349.32, 968.87, 41.44, 100, 0, 0, 0, 0),
(87210, 9, 2357.71, 985.75, 39.48, 100, 0, 0, 0, 0),
(87210, 10, 2362.8, 998.74, 38.62, 100, 0, 0, 0, 0),
(87210, 11, 2373.41, 1009.39, 38.23, 100, 0, 0, 0, 0),
(87210, 12, 2385.53, 1011.09, 38.62, 100, 0, 0, 0, 0),
(87210, 13, 2405.06, 1011.87, 37.82, 100, 0, 0, 0, 0),
(87210, 14, 2421.21, 1014.22, 37.77, 100, 0, 0, 0, 0),
(87210, 15, 2433.45, 1012.57, 37.51, 100, 0, 0, 0, 0),
(87210, 16, 2441.63, 1005.84, 38.45, 100, 0, 0, 0, 0),
(87210, 17, 2450.41, 987.43, 36.66, 100, 0, 0, 0, 0),
(87210, 18, 2445.19, 969.49, 36.42, 100, 0, 0, 0, 0),
(87210, 19, 2439.31, 955.96, 36.46, 100, 0, 0, 0, 0),
(87210, 20, 2450.41, 987.43, 36.66, 100, 0, 0, 0, 0),
(87210, 21, 2441.7, 1005.69, 38.44, 100, 0, 0, 0, 0),
(87210, 22, 2433.45, 1012.57, 37.51, 100, 0, 0, 0, 0),
(87210, 23, 2421.21, 1014.22, 37.77, 100, 0, 0, 0, 0),
(87210, 24, 2405.09, 1011.87, 37.84, 100, 0, 0, 0, 0),
(87210, 25, 2385.53, 1011.09, 38.62, 100, 0, 0, 0, 0),
(87210, 26, 2373.41, 1009.39, 38.23, 100, 0, 0, 0, 0),
(87210, 27, 2362.8, 998.74, 38.62, 100, 0, 0, 0, 0),
(87210, 28, 2357.71, 985.75, 39.48, 100, 0, 0, 0, 0),
(87210, 29, 2349.4, 969.02, 41.4, 100, 0, 0, 0, 0),
(87210, 30, 2349.11, 960.72, 42.8, 100, 0, 0, 0, 0),
(87210, 31, 2357.45, 953.14, 41.41, 100, 0, 0, 0, 0),
(87210, 32, 2364.26, 944.98, 42.1, 100, 0, 0, 0, 0),
(87210, 33, 2375.3, 936.29, 41.83, 100, 0, 0, 0, 0),
(87210, 34, 2387.83, 932.23, 41.91, 100, 0, 0, 0, 0),
(87210, 35, 2405.5, 927.8, 42.93, 100, 0, 0, 0, 0),
(87210, 36, 2415.61, 930.59, 44.13, 100, 0, 0, 0, 0);

-- Splinterbone Skeletons, lower ledge
UPDATE `creature` SET `position_x`=2411.997, `position_y`=905.895, `position_z`=31.581, `orientation`=3.12, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=2 WHERE `guid`=87207;
UPDATE `creature` SET `position_x`=2411.411, `position_y`=907.33, `position_z`=31.867, `orientation`=3.12, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=0 WHERE `guid`=87208;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(87207, 1, 2395.22, 906.22, 29.77, 100, 0, 0, 0, 0),
(87207, 2, 2378.48, 908.44, 28.95, 100, 0, 0, 0, 0),
(87207, 3, 2363.52, 918.96, 29.12, 100, 0, 0, 0, 0),
(87207, 4, 2346.78, 933.04, 28.34, 100, 0, 0, 0, 0),
(87207, 5, 2332.62, 947.03, 27.2, 100, 0, 0, 0, 0),
(87207, 6, 2329.47, 952.83, 26.99, 100, 0, 0, 0, 0),
(87207, 7, 2346.78, 933.04, 28.34, 100, 0, 0, 0, 0),
(87207, 8, 2363.43, 919.02, 29.12, 100, 0, 0, 0, 0),
(87207, 9, 2378.48, 908.44, 28.95, 100, 0, 0, 0, 0),
(87207, 10, 2395.22, 906.22, 29.77, 100, 0, 0, 0, 0),
(87207, 11, 2409.01, 906.32, 31.53, 100, 0, 0, 0, 0);

-- Splinterbone Skeletons, cellar and ramp
UPDATE `creature` SET `position_x`=2328.911, `position_y`=988.097, `position_z`=26.207, `orientation`=4.538, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=2 WHERE `guid`=42709;
UPDATE `creature` SET `position_x`=2327.72, `position_y`=989.908, `position_z`=26.32, `orientation`=4.538, `spawntimesecsmin`=90, `spawntimesecsmax`=480, `movement_type`=0 WHERE `guid`=42710;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(42709, 1, 2329.43, 990.41, 26.29, 100, 0, 0, 0, 0),
(42709, 2, 2339.54, 1006.88, 25.72, 100, 0, 0, 0, 0),
(42709, 3, 2348.28, 1020.99, 25.27, 100, 0, 0, 0, 0),
(42709, 4, 2355.96, 1032.2, 25.2, 100, 0, 0, 0, 0),
(42709, 5, 2369.79, 1036.04, 25.19, 100, 0, 0, 0, 0),
(42709, 6, 2390.98, 1041.81, 24.91, 100, 0, 0, 0, 0),
(42709, 7, 2407.87, 1042.92, 25.44, 100, 0, 0, 0, 0),
(42709, 8, 2429.96, 1040.69, 24.83, 100, 0, 0, 0, 0),
(42709, 9, 2444, 1035.61, 24.58, 100, 0, 0, 0, 0),
(42709, 10, 2454.78, 1020.09, 25.56, 100, 0, 0, 0, 0),
(42709, 11, 2464.63, 999.61, 24.66, 100, 0, 0, 0, 0),
(42709, 12, 2472.59, 973.82, 24.14, 100, 0, 0, 0, 0),
(42709, 13, 2474.61, 958.78, 24.25, 100, 0, 0, 0, 0),
(42709, 14, 2468.76, 938.13, 24.27, 100, 0, 0, 0, 0),
(42709, 15, 2469.18, 924.04, 25.15, 100, 0, 0, 0, 0),
(42709, 16, 2468.5, 906.75, 27.22, 100, 0, 0, 0, 0),
(42709, 17, 2465.29, 887.69, 29.05, 100, 0, 0, 0, 0),
(42709, 18, 2453.26, 868.44, 35.81, 100, 0, 0, 0, 0),
(42709, 19, 2445.26, 842.13, 41.56, 100, 0, 0, 0, 0),
(42709, 20, 2440.16, 812.27, 42.6, 100, 0, 0, 0, 0),
(42709, 21, 2446.53, 787.34, 43, 100, 0, 0, 0, 0),
(42709, 22, 2451.08, 780.87, 43.31, 100, 0, 0, 0, 0),
(42709, 23, 2446.53, 787.34, 43, 100, 0, 0, 0, 0),
(42709, 24, 2440.16, 812.27, 42.6, 100, 0, 0, 0, 0),
(42709, 25, 2445.26, 842.13, 41.56, 100, 0, 0, 0, 0),
(42709, 26, 2453.26, 868.44, 35.81, 100, 0, 0, 0, 0),
(42709, 27, 2465.29, 887.69, 29.05, 100, 0, 0, 0, 0),
(42709, 28, 2468.5, 906.75, 27.22, 100, 0, 0, 0, 0),
(42709, 29, 2469.18, 924.04, 25.15, 100, 0, 0, 0, 0),
(42709, 30, 2468.76, 938.13, 24.27, 100, 0, 0, 0, 0),
(42709, 31, 2474.61, 958.78, 24.25, 100, 0, 0, 0, 0),
(42709, 32, 2472.59, 973.82, 24.14, 100, 0, 0, 0, 0),
(42709, 33, 2464.63, 999.61, 24.66, 100, 0, 0, 0, 0),
(42709, 34, 2454.78, 1020.09, 25.56, 100, 0, 0, 0, 0),
(42709, 35, 2444, 1035.61, 24.58, 100, 0, 0, 0, 0),
(42709, 36, 2429.96, 1040.69, 24.83, 100, 0, 0, 0, 0),
(42709, 37, 2407.87, 1042.92, 25.44, 100, 0, 0, 0, 0),
(42709, 38, 2390.98, 1041.81, 24.91, 100, 0, 0, 0, 0),
(42709, 39, 2369.79, 1036.04, 25.19, 100, 0, 0, 0, 0),
(42709, 40, 2355.96, 1032.2, 25.2, 100, 0, 0, 0, 0),
(42709, 41, 2348.28, 1020.99, 25.27, 100, 0, 0, 0, 0),
(42709, 42, 2339.54, 1006.88, 25.72, 100, 0, 0, 0, 0);

-- Cellar, first pair
UPDATE `creature` SET `position_x`=2466.64, `position_y`=887.75, `position_z`=28.82, `orientation`=1.442, `movement_type`=2 WHERE `guid`=87226;
UPDATE `creature` SET `position_x`=2464.656, `position_y`=888.006, `position_z`=28.82, `orientation`=1.442, `movement_type`=0 WHERE `guid`=87227;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(87226, 1, 2468.27, 900.35, 27.84, 100, 0, 0, 0, 0),
(87226, 2, 2467.92, 913.87, 26.57, 100, 0, 0, 0, 0),
(87226, 3, 2469.02, 926.46, 24.8, 100, 0, 0, 0, 0),
(87226, 4, 2473.2, 938.45, 23.85, 100, 0, 0, 0, 0),
(87226, 5, 2479.77, 947.32, 23.42, 100, 0, 0, 0, 0),
(87226, 6, 2480.1, 961.48, 23.61, 100, 0, 0, 0, 0),
(87226, 7, 2478.81, 974.85, 23.48, 100, 0, 0, 0, 0),
(87226, 8, 2470.83, 997.12, 23.66, 100, 0, 0, 0, 0),
(87226, 9, 2461.24, 1014, 24.87, 100, 0, 0, 0, 0),
(87226, 10, 2458.03, 1021.31, 24.91, 100, 0, 0, 0, 0),
(87226, 11, 2451.27, 1032.16, 24.72, 100, 0, 0, 0, 0),
(87226, 12, 2440.14, 1037.93, 24.45, 100, 0, 0, 0, 0),
(87226, 13, 2425.61, 1041.42, 24.72, 100, 0, 0, 0, 0),
(87226, 14, 2410.05, 1042.23, 25.48, 100, 0, 0, 0, 0),
(87226, 15, 2385.36, 1041.91, 24.11, 100, 0, 0, 0, 0),
(87226, 16, 2371.03, 1037.83, 25.04, 100, 0, 0, 0, 0),
(87226, 17, 2355.05, 1026.52, 25.23, 100, 0, 0, 0, 0),
(87226, 18, 2347.55, 1018.54, 25.38, 100, 0, 0, 0, 0),
(87226, 19, 2336.43, 1000.76, 25.83, 100, 0, 0, 0, 0),
(87226, 20, 2328.93, 985.95, 26.13, 100, 0, 0, 0, 0),
(87226, 21, 2322.68, 962.85, 26.76, 100, 0, 0, 0, 0),
(87226, 22, 2329, 950.85, 27, 100, 0, 0, 0, 0),
(87226, 23, 2341.35, 934.01, 27.75, 100, 0, 0, 0, 0),
(87226, 24, 2359.03, 921.85, 28.85, 100, 0, 0, 0, 0),
(87226, 25, 2367.87, 916.51, 29.05, 100, 0, 0, 0, 0),
(87226, 26, 2389.33, 906.96, 29.31, 100, 0, 0, 0, 0),
(87226, 27, 2414.86, 904.6, 31.25, 100, 0, 0, 0, 0),
(87226, 28, 2389.33, 906.96, 29.31, 100, 0, 0, 0, 0),
(87226, 29, 2367.87, 916.51, 29.05, 100, 0, 0, 0, 0),
(87226, 30, 2359.03, 921.85, 28.85, 100, 0, 0, 0, 0),
(87226, 31, 2341.35, 934.01, 27.75, 100, 0, 0, 0, 0),
(87226, 32, 2329, 950.85, 27, 100, 0, 0, 0, 0),
(87226, 33, 2322.68, 962.85, 26.76, 100, 0, 0, 0, 0),
(87226, 34, 2328.93, 985.95, 26.13, 100, 0, 0, 0, 0),
(87226, 35, 2336.43, 1000.76, 25.83, 100, 0, 0, 0, 0),
(87226, 36, 2347.55, 1018.54, 25.38, 100, 0, 0, 0, 0),
(87226, 37, 2355.05, 1026.52, 25.23, 100, 0, 0, 0, 0),
(87226, 38, 2371.03, 1037.83, 25.04, 100, 0, 0, 0, 0),
(87226, 39, 2385.36, 1041.91, 24.11, 100, 0, 0, 0, 0),
(87226, 40, 2410.05, 1042.23, 25.48, 100, 0, 0, 0, 0),
(87226, 41, 2425.61, 1041.42, 24.72, 100, 0, 0, 0, 0),
(87226, 42, 2440.14, 1037.93, 24.45, 100, 0, 0, 0, 0),
(87226, 43, 2451.27, 1032.16, 24.72, 100, 0, 0, 0, 0),
(87226, 44, 2458.03, 1021.31, 24.91, 100, 0, 0, 0, 0),
(87226, 45, 2461.24, 1014, 24.87, 100, 0, 0, 0, 0),
(87226, 46, 2470.83, 997.12, 23.66, 100, 0, 0, 0, 0),
(87226, 47, 2478.81, 974.85, 23.48, 100, 0, 0, 0, 0),
(87226, 48, 2480.1, 961.48, 23.61, 100, 0, 0, 0, 0),
(87226, 49, 2479.77, 947.32, 23.42, 100, 0, 0, 0, 0),
(87226, 50, 2473.2, 938.45, 23.85, 100, 0, 0, 0, 0),
(87226, 51, 2469.02, 926.46, 24.8, 100, 0, 0, 0, 0),
(87226, 52, 2467.92, 913.87, 26.57, 100, 0, 0, 0, 0),
(87226, 53, 2468.27, 900.35, 27.84, 100, 0, 0, 0, 0),
(87226, 54, 2466.64, 887.75, 28.82, 100, 0, 0, 0, 0);

-- Cellar, second pair
UPDATE `creature` SET `position_x`=2322.68, `position_y`=962.85, `position_z`=26.76, `orientation`=5.197, `movement_type`=2 WHERE `guid`=42696;
UPDATE `creature` SET `position_x`=2324.449, `position_y`=963.782, `position_z`=26.76, `orientation`=5.197, `movement_type`=0 WHERE `guid`=42716;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(42696, 1, 2329, 950.85, 27, 100, 0, 0, 0, 0),
(42696, 2, 2341.35, 934.01, 27.75, 100, 0, 0, 0, 0),
(42696, 3, 2359.03, 921.85, 28.85, 100, 0, 0, 0, 0),
(42696, 4, 2367.87, 916.51, 29.05, 100, 0, 0, 0, 0),
(42696, 5, 2389.33, 906.96, 29.31, 100, 0, 0, 0, 0),
(42696, 6, 2414.86, 904.6, 31.25, 100, 0, 0, 0, 0),
(42696, 7, 2389.33, 906.96, 29.31, 100, 0, 0, 0, 0),
(42696, 8, 2367.87, 916.51, 29.05, 100, 0, 0, 0, 0),
(42696, 9, 2359.03, 921.85, 28.85, 100, 0, 0, 0, 0),
(42696, 10, 2341.35, 934.01, 27.75, 100, 0, 0, 0, 0),
(42696, 11, 2329, 950.85, 27, 100, 0, 0, 0, 0),
(42696, 12, 2322.68, 962.85, 26.76, 100, 0, 0, 0, 0),
(42696, 13, 2328.93, 985.95, 26.13, 100, 0, 0, 0, 0),
(42696, 14, 2336.43, 1000.76, 25.83, 100, 0, 0, 0, 0),
(42696, 15, 2347.55, 1018.54, 25.38, 100, 0, 0, 0, 0),
(42696, 16, 2355.05, 1026.52, 25.23, 100, 0, 0, 0, 0),
(42696, 17, 2371.03, 1037.83, 25.04, 100, 0, 0, 0, 0),
(42696, 18, 2385.36, 1041.91, 24.11, 100, 0, 0, 0, 0),
(42696, 19, 2410.05, 1042.23, 25.48, 100, 0, 0, 0, 0),
(42696, 20, 2425.61, 1041.42, 24.72, 100, 0, 0, 0, 0),
(42696, 21, 2440.14, 1037.93, 24.45, 100, 0, 0, 0, 0),
(42696, 22, 2451.27, 1032.16, 24.72, 100, 0, 0, 0, 0),
(42696, 23, 2458.03, 1021.31, 24.91, 100, 0, 0, 0, 0),
(42696, 24, 2461.24, 1014, 24.87, 100, 0, 0, 0, 0),
(42696, 25, 2470.83, 997.12, 23.66, 100, 0, 0, 0, 0),
(42696, 26, 2478.81, 974.85, 23.48, 100, 0, 0, 0, 0),
(42696, 27, 2480.1, 961.48, 23.61, 100, 0, 0, 0, 0),
(42696, 28, 2479.77, 947.32, 23.42, 100, 0, 0, 0, 0),
(42696, 29, 2473.2, 938.45, 23.85, 100, 0, 0, 0, 0),
(42696, 30, 2469.02, 926.46, 24.8, 100, 0, 0, 0, 0),
(42696, 31, 2467.92, 913.87, 26.57, 100, 0, 0, 0, 0),
(42696, 32, 2468.27, 900.35, 27.84, 100, 0, 0, 0, 0),
(42696, 33, 2466.64, 887.75, 28.82, 100, 0, 0, 0, 0),
(42696, 34, 2468.27, 900.35, 27.84, 100, 0, 0, 0, 0),
(42696, 35, 2467.92, 913.87, 26.57, 100, 0, 0, 0, 0),
(42696, 36, 2469.02, 926.46, 24.8, 100, 0, 0, 0, 0),
(42696, 37, 2473.2, 938.45, 23.85, 100, 0, 0, 0, 0),
(42696, 38, 2479.77, 947.32, 23.42, 100, 0, 0, 0, 0),
(42696, 39, 2480.1, 961.48, 23.61, 100, 0, 0, 0, 0),
(42696, 40, 2478.81, 974.85, 23.48, 100, 0, 0, 0, 0),
(42696, 41, 2470.83, 997.12, 23.66, 100, 0, 0, 0, 0),
(42696, 42, 2461.24, 1014, 24.87, 100, 0, 0, 0, 0),
(42696, 43, 2458.03, 1021.31, 24.91, 100, 0, 0, 0, 0),
(42696, 44, 2451.27, 1032.16, 24.72, 100, 0, 0, 0, 0),
(42696, 45, 2440.14, 1037.93, 24.45, 100, 0, 0, 0, 0),
(42696, 46, 2425.61, 1041.42, 24.72, 100, 0, 0, 0, 0),
(42696, 47, 2410.05, 1042.23, 25.48, 100, 0, 0, 0, 0),
(42696, 48, 2385.36, 1041.91, 24.11, 100, 0, 0, 0, 0),
(42696, 49, 2371.03, 1037.83, 25.04, 100, 0, 0, 0, 0),
(42696, 50, 2355.05, 1026.52, 25.23, 100, 0, 0, 0, 0),
(42696, 51, 2347.55, 1018.54, 25.38, 100, 0, 0, 0, 0),
(42696, 52, 2336.43, 1000.76, 25.83, 100, 0, 0, 0, 0),
(42696, 53, 2328.93, 985.95, 26.13, 100, 0, 0, 0, 0),
(42696, 54, 2322.68, 962.85, 26.76, 100, 0, 0, 0, 0);

INSERT INTO `creature_groups` (`leader_guid`, `member_guid`, `dist`, `angle`, `flags`) VALUES
-- Patrols: formation, aggro together
(42678, 42678, 0, 0, 3),
(42678, 42681, 3, 1.571, 3),
(42695, 42695, 0, 0, 3),
(42695, 42715, 3, 1.571, 3),
(87206, 87206, 0, 0, 3),
(87206, 87205, 3, 1.571, 3),
(87210, 87210, 0, 0, 11),
(87210, 87211, 3, 1.571, 11),
(87207, 87207, 0, 0, 11),
(87207, 87208, 3, 1.571, 11),
(42709, 42709, 0, 0, 11),
(42709, 42710, 3, 1.571, 11),
(87226, 87226, 0, 0, 3),
(87226, 87227, 3, 1.571, 3),
(42696, 42696, 0, 0, 3),
(42696, 42716, 3, 1.571, 3),
-- Too far apart for the assist call: aggro together
(42701, 42701, 0, 0, 2),
(42701, 42702, 0, 0, 2),
(42701, 42717, 0, 0, 2),
(42701, 42718, 0, 0, 2),
(42700, 42700, 0, 0, 2),
(42700, 42711, 0, 0, 2),
(42700, 42712, 0, 0, 2),
(42700, 42713, 0, 0, 2),
(42790, 42790, 0, 0, 2),
(42790, 42791, 0, 0, 2),
(42790, 42794, 0, 0, 2),
(45538, 45538, 0, 0, 2),
(45538, 87160, 0, 0, 2),
(45538, 8510, 0, 0, 2),
(31780, 31780, 0, 0, 2),
(31780, 31953, 0, 0, 2),
(31780, 31955, 0, 0, 2),
(31780, 8021, 0, 0, 2),
(31966, 31966, 0, 0, 2),
(31966, 31974, 0, 0, 2),
(31966, 31975, 0, 0, 2),
(87258, 87258, 0, 0, 2),
(87258, 87259, 0, 0, 2),
(87258, 87260, 0, 0, 2),
(87258, 87261, 0, 0, 2),
(87268, 87268, 0, 0, 2),
(87268, 87269, 0, 0, 2),
(87268, 87270, 0, 0, 2),
(87268, 87279, 0, 0, 2),
(87268, 87280, 0, 0, 2),
(87276, 87276, 0, 0, 2),
(87276, 87277, 0, 0, 2),
(87276, 87281, 0, 0, 2),
(87276, 87282, 0, 0, 2),
(87196, 87196, 0, 0, 2),
(87196, 87197, 0, 0, 2),
(87196, 87198, 0, 0, 2),
(87196, 87199, 0, 0, 2),
(42703, 42703, 0, 0, 2),
(42703, 42704, 0, 0, 2),
(42703, 42705, 0, 0, 2),
(42703, 42706, 0, 0, 2),
(42703, 42707, 0, 0, 2),
(42682, 42682, 0, 0, 2),
(42682, 42692, 0, 0, 2),
(42682, 42693, 0, 0, 2),
(42682, 42694, 0, 0, 2),
(87212, 87212, 0, 0, 2),
(87212, 87217, 0, 0, 2),
(87212, 87218, 0, 0, 2),
(87212, 87219, 0, 0, 2),
(87215, 87215, 0, 0, 2),
(87215, 87216, 0, 0, 2),
(87215, 87228, 0, 0, 2),
(87215, 87235, 0, 0, 2),
(87255, 87255, 0, 0, 2),
(87255, 87271, 0, 0, 2),
(87255, 87272, 0, 0, 2),
(87255, 87273, 0, 0, 2),
(87265, 87265, 0, 0, 2),
(87265, 87266, 0, 0, 2),
(87265, 87267, 0, 0, 2),
(87265, 87278, 0, 0, 2),
(42723, 42723, 0, 0, 2),
(42723, 87201, 0, 0, 2),
(42723, 87202, 0, 0, 2),
(42723, 87203, 0, 0, 2),
(42723, 87204, 0, 0, 2),
(42720, 42720, 0, 0, 2),
(42720, 42721, 0, 0, 2),
(42720, 42724, 0, 0, 2),
(42720, 87213, 0, 0, 2),
(87229, 87229, 0, 0, 2),
(87229, 87230, 0, 0, 2),
(87229, 87231, 0, 0, 2),
(87229, 87232, 0, 0, 2),
(87229, 87233, 0, 0, 2),
(87229, 87243, 0, 0, 2);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
