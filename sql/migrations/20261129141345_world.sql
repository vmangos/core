DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261129141345');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261129141345');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Ghamoo-ra
-- --------------------------------------------------------------------------------------------------

-- Trample at the pull. A random target keeps the AoE from firing while nobody is within its 10 yd.
DELETE FROM `creature_spells` WHERE `entry`=48870;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(48870, 'Blackfathom Deeps - Ghamoo-ra',
    5568, 100, 4, 0, 0, 0, 0, 13, 6, 15, 0); -- Trample

UPDATE `creature` SET `movement_type`=1, `wander_distance`=7 WHERE `guid`=25732;

-- --------------------------------------------------------------------------------------------------
-- Lady Sarevess
-- --------------------------------------------------------------------------------------------------

-- Forked Lightning nearly every cast tick. She patrols the north half of the pool and waits at its south end.
REPLACE INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`, `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`, `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`, `spellId_5`, `probability_5`, `castTarget_5`, `targetParam1_5`, `targetParam2_5`, `castFlags_5`, `delayInitialMin_5`, `delayInitialMax_5`, `delayRepeatMin_5`, `delayRepeatMax_5`, `scriptId_5`, `spellId_6`, `probability_6`, `castTarget_6`, `targetParam1_6`, `targetParam2_6`, `castFlags_6`, `delayInitialMin_6`, `delayInitialMax_6`, `delayRepeatMin_6`, `delayRepeatMax_6`, `scriptId_6`, `spellId_7`, `probability_7`, `castTarget_7`, `targetParam1_7`, `targetParam2_7`, `castFlags_7`, `delayInitialMin_7`, `delayInitialMax_7`, `delayRepeatMin_7`, `delayRepeatMax_7`, `scriptId_7`, `spellId_8`, `probability_8`, `castTarget_8`, `targetParam1_8`, `targetParam2_8`, `castFlags_8`, `delayInitialMin_8`, `delayInitialMax_8`, `delayRepeatMin_8`, `delayRepeatMax_8`, `scriptId_8`) VALUES (48310, 'Blackfathom Deeps - Lady Sarevess', 246, 100, 5, 0, 0, 32, 7, 9, 9, 13, 0, 865, 50, 4, 0, 0, 0, 6, 9, 9, 13, 0, 8435, 80, 1, 0, 0, 0, 2, 3, 3, 10, 0, 6660, 100, 1, 0, 0, 8, 0, 0, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

DELETE FROM `creature_movement` WHERE `id`=26129;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(26129, 1, -312.805, 407.16, -56.5854, 3.41055, 0, 0, 0, 0),
(26129, 2, -325.807, 403.323, -55.7881, 3.45767, 0, 0, 0, 0),
(26129, 3, -333.846, 406.983, -54.9061, 2.99429, 0, 0, 0, 0),
(26129, 4, -340.258, 405.888, -54.2951, 3.4349, 0, 0, 0, 0),
(26129, 5, -345.776, 402.011, -54.1311, 3.84016, 0, 0, 0, 0),
(26129, 6, -350.274, 395.867, -54.1332, 4.13469, 0, 0, 0, 0),
(26129, 7, -351.786, 390.66, -54.2861, 4.55487, 0, 0, 0, 0),
(26129, 8, -352.866, 383.857, -54.4278, 4.55487, 0, 0, 0, 0),
(26129, 9, -350.646, 380.474, -54.389, 5.29315, 0, 0, 0, 0),
(26129, 10, -346.748, 371.39, -54.5548, 5.03397, 20000, 0, 0, 0),
(26129, 11, -339.919, 376.27, -54.1613, 0.865859, 0, 0, 0, 0),
(26129, 12, -333.826, 384.731, -54.0877, 1.08499, 0, 0, 0, 0),
(26129, 13, -326.317, 393.96, -54.1919, 0.865859, 0, 0, 0, 0),
(26129, 14, -322.542, 396.938, -55.2278, 0.667939, 0, 0, 0, 0),
(26129, 15, -317.173, 404.37, -56.2554, 0.962463, 0, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Gelihast
-- --------------------------------------------------------------------------------------------------

-- Battle Stance from the spawn. Net on the victim from a spells list.
DELETE FROM `creature_ai_events` WHERE `creature_id`=6243;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 624301 AND 624399;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62430, 'Blackfathom Deeps - Gelihast',
    6533, 100, 1, 0, 0, 0, 2, 6, 7, 13, 0); -- Net
    
UPDATE `creature_template` SET `ai_name`='', `spell_list_id`=62430, `auras`='7165' WHERE `entry`=6243;

-- --------------------------------------------------------------------------------------------------
-- Lorgus Jett
-- --------------------------------------------------------------------------------------------------

-- Fourth spawn point, joins pool 12902 (one of four) by its entry.
INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2643, 12902, 0, 0, 0, 0, 48, -764.025, 4.23592, -28.7869, 6.12611, 36000, 36000, 0, 100, 100, 0, 0, 0, 0, 10);
UPDATE `creature` SET `position_x`=-475.542, `position_y`=-87.0594, `position_z`=-40.0059, `orientation`=2.96706 WHERE `guid`=27414;
UPDATE `creature` SET `position_x`=-455.844, `position_y`=-40.2594, `position_z`=-32.3325, `orientation`=2.68781 WHERE `guid`=26329;

-- --------------------------------------------------------------------------------------------------
-- Baron Aquanis
-- --------------------------------------------------------------------------------------------------

-- Summoned by the Fathom Stone, emerges with an emote and fights in melee.
DELETE FROM `creature_spells` WHERE `entry`=128760;
DELETE FROM `gameobject_scripts` WHERE `id`=32686;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(128760, 'Blackfathom Deeps - Baron Aquanis',
    15531, 100, 4, 0, 0, 0, 7, 15, 14, 19, 0,  -- Frost Nova (waits for an enemy within 10 yd)
    15043, 100, 1, 0, 0, 0, 0,  4,  5, 20, 0); -- Frostbolt

INSERT INTO `gameobject_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(32686, 0, 0, 10, 12876, 180000, 1, 50, 0, 0, 0, 0, 8, 1287601, 0, 1, -780.439, -79.3731, -44.0216, 0.680678, 502, 'Fathom Core - Summon Creature Baron Aquanis'),
(32686, 0, 1, 37, 12, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 502, 'Fathom Core - Set Data Aquanis to In Progress');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(1287601, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8304, 0, 0, 0, 0, 0, 0, 0, 0, 'Baron Aquanis - Emote Text');

-- --------------------------------------------------------------------------------------------------
-- Twilight Lord Kelris
-- --------------------------------------------------------------------------------------------------

-- Kneels and channels out of combat. Every 44-59 s he recasts the channel standing and kneels again after 14 s.
-- The core stands him up on aggro and the addon kneels him again after an evade.
DELETE FROM `creature_spells` WHERE `entry`=48320;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4832;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 483201 AND 483299;

INSERT INTO `creature_addon` (`guid`, `patch`, `stand_state`) VALUES
(27424, 0, 8);

INSERT INTO `creature_equip_template` (`entry`, `probability`, `item1`, `item2`, `item3`, `patch_min`, `patch_max`) VALUES
(4832, 1, 1155, 0, 0, 0, 10),
(4832, 1, 2763, 0, 0, 0, 10);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(48320, 'Blackfathom Deeps - Twilight Lord Kelris',
    15587, 100, 1, 0, 0, 0, 3, 11,  9, 19, 0,       -- Mind Blast
     8399, 100, 0, 0, 0, 0, 8, 13, 25, 31, 483203); -- Sleep

INSERT INTO `creature_spells_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(483203, 0, 0, 16, 5804, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Sleep - Play Sound 5804');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(483201, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6171, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Say Text'),
(483201, 0, 1, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60, 0, 0, 0, 0, 'Twilight Lord Kelris - Call for Help'),
(483201, 0, 2, 14, 8734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Remove Aura Blackfathom Channeling'),
(483202, 0, 0, 39, 483202, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Start Script Recast Blackfathom Channeling'),
(483204, 0, 0, 37, 10, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Set Instance Data'),
(483205, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6172, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(483201, 4832, 0, 4, 0, 100, 0, 0, 0, 0, 0, 483201, 0, 0, 'Twilight Lord Kelris - Yell, Call for Help and Remove Blackfathom Channeling on Aggro'),
(483202, 4832, 0, 1, 0, 100, 1, 44000, 59000, 44000, 59000, 483202, 0, 0, 'Twilight Lord Kelris - Recast Blackfathom Channeling OOC'),
(483204, 4832, 0, 6, 0, 100, 0, 0, 0, 0, 0, 483204, 0, 0, 'Twilight Lord Kelris - Set Instance Data on Death'),
(483205, 4832, 0, 5, 0, 100, 1, 15000, 15000, 0, 0, 483205, 0, 0, 'Twilight Lord Kelris - Yell on Killed Target');

-- Condition 999: source not in combat (an aggro during the 14 s keeps him standing).
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(483202, 0, 0, 15, 8734, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Cast Spell Blackfathom Channeling'),
(483202, 0, 1, 28, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Lord Kelris - Stand'),
(483202, 14, 0, 28, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 999, 'Twilight Lord Kelris - Kneel');

-- --------------------------------------------------------------------------------------------------
-- Old Serra'kis
-- --------------------------------------------------------------------------------------------------

-- Swims a loop through the deep pool without stops.
DELETE FROM `creature_movement` WHERE `id`=27402;

INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(27402, 1, -755.2222, -175.7116, -54.46347, 100, 0, 0, 0, 0),
(27402, 2, -776.4402, -185.0418, -48.6473, 100, 0, 0, 0, 0),
(27402, 3, -789.6069, -172.8139, -46.0862, 100, 0, 0, 0, 0),
(27402, 4, -782.3241, -159.3135, -46.46231, 100, 0, 0, 0, 0),
(27402, 5, -759.6483, -155.3467, -51.99196, 100, 0, 0, 0, 0),
(27402, 6, -738.5141, -154.782, -57.26837, 100, 0, 0, 0, 0),
(27402, 7, -731.264, -162.0672, -58.64145, 100, 0, 0, 0, 0),
(27402, 8, -734.154, -171.1854, -59.287, 100, 0, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Aku'mai
-- --------------------------------------------------------------------------------------------------

-- Poison Cloud waits for an enemy within its 8 yd and is not recast while the target still has it.
DELETE FROM `creature_spells` WHERE `entry`=48290;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4829;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 482901 AND 482999;
DELETE FROM `creature_movement` WHERE `id`=27433;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(48290, 'Blackfathom Deeps - Aku\'mai',
    3815, 100, 4, 0, 0, 32, 8, 21, 25, 30, 0,  -- Poison Cloud
    3490, 100, 0, 0, 0,  0, 6, 15,  6, 34, 0); -- Frenzied Rage

-- The death unlocks Morridune's area trigger (instance data 13).
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(482901, 0, 0, 37, 13, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Aku\'mai - Set Instance Data TYPE_AKUMAI to DONE');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(482901, 4829, 0, 6, 0, 100, 0, 0, 0, 0, 0, 482901, 0, 0, 'Aku\'mai - Set Instance Data on Death');

-- Swims to the north end of the pool, waits there and at the spawn.
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(27433, 1, -838.571, -437.9499, -33.89047, 100, 0, 0, 0, 0),
(27433, 2, -833.8514, -418.0174, -33.89047, 100, 0, 0, 0, 0),
(27433, 3, -833.0975, -395.7097, -33.89107, 100, 40000, 0, 0, 0),
(27433, 4, -834.429, -401.6989, -33.89047, 100, 0, 0, 0, 0),
(27433, 5, -837.9974, -432.2002, -33.89047, 100, 0, 0, 0, 0),
(27433, 6, -846.0272, -455.5674, -33.97364, 1.553343, 60000, 0, 0, 0);

-- Morridune appears once per instance, when an Alliance player enters the area trigger at the altar
-- after Aku'mai's death. He yells, walks towards the altar and offers his tale there. The cooldown keeps two players entering at the
-- same time from summoning him twice before instance data 14 is set.
DELETE FROM `creature_ai_events` WHERE `creature_id`=6729;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 672901 AND 672999;
UPDATE `creature_template` SET `ai_name`='' WHERE `entry`=6729;

INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(355, 34, 13, 3, 0, 0, 0),        -- Instance data TYPE_AKUMAI is DONE
(358, 34, 14, 0, 0, 0, 0),        -- Instance data TYPE_MORRIDUNE is NOT_STARTED
(359, -1, 3, 355, 358, 0, 0);   -- Player is Alliance (3) and 355 and 358

INSERT INTO `areatrigger_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(762, 0, 0, 10, 6729, 120000, 0, 0, 0, 0, 0, 0, 0, 672901, -1, 1, -860.375, -468.566, -33.807, 5.969, 0, 'Altar of the Deeps - Summon Creature Morridune'),
(762, 0, 1, 37, 14, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Altar of the Deeps - Set Instance Data TYPE_MORRIDUNE to DONE');

UPDATE `areatrigger_template` SET `name`='Blackfathom Deeps - Summon Morridune', `script_id`=762, `condition_id`=359, `cooldown`=10 WHERE `id`=762;

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(672901, 1, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Morridune - Emote Exclamation'),
(672901, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2848, 0, 0, 0, 0, 0, 0, 0, 0, 'Morridune - Yell Text'),
(672901, 1, 2, 3, 0, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, -840.416, -474.876, -34.052, 1.902, 0, 'Morridune - Walk to the Altar'),
(672901, 11, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2849, 0, 0, 0, 0, 0, 0, 0, 0, 'Morridune - Say Text');

-- Altar of the Deeps is usable before Aku'mai dies.
UPDATE `gameobject_template` SET `flags`=0 WHERE `entry`=103016;

-- Each fire summons one of four waves at the edges of the room. go_fire_of_akumai allows one use after Kelris' death
-- and starts a random wave not summoned yet, so a fire point gives a different wave in every instance. The waves are
-- keyed by the four fire guids, but any fire can run any of them (the C++ skips the default use).
-- The units walk into the room, Softshells and Servants to its south side, Snapjaws and Barbed Crustaceans to its
-- north side, and attack the players on sight. The instance opens the portal when all four fires are lit
-- (instance data 15) and every wave unit is dead.
INSERT INTO `gameobject_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(32930, 1, 0, 2, 9, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Set Flags Locked'),
(32930, 2, 0, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -769.717, -173.930, -24.315, 1.169, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 1, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -869.775, -163.409, -24.316, 1.780, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 2, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -766.824, -151.186, -24.303, 0.733, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 3, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -767.368, -164.428, -24.316, 5.899, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 4, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -767.067, -156.371, -24.315, 2.478, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 5, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -866.070, -156.004, -24.313, 6.039, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 6, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -767.464, -176.266, -24.315, 3.124, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 7, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -867.536, -176.770, -24.314, 1.536, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 8, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -869.373, -152.180, -24.308, 5.288, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 9, 10, 4977, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -866.951, -166.000, -24.316, 0.262, 0, 'Fire of Aku\'mai - Summon Creature Murkshallow Softshell'),
(32930, 2, 10, 37, 15, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Increment Instance Data Fires Lit'),
(32931, 1, 0, 2, 9, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Set Flags Locked'),
(32931, 2, 0, 10, 4978, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -868.361, -164.055, -24.316, 0.297, 0, 'Fire of Aku\'mai - Summon Creature Aku\'mai Servant'),
(32931, 2, 1, 10, 4978, 0, 0, 0, 0, 0, 0, 1, 0, 482902, -1, 7, -767.812, -164.873, -24.316, 0.192, 0, 'Fire of Aku\'mai - Summon Creature Aku\'mai Servant'),
(32931, 2, 2, 37, 15, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Increment Instance Data Fires Lit'),
(32932, 1, 0, 2, 9, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Set Flags Locked'),
(32932, 2, 0, 10, 4825, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -770.444, -174.124, -24.315, 1.257, 0, 'Fire of Aku\'mai - Summon Creature Aku\'mai Snapjaw'),
(32932, 2, 1, 10, 4825, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -769.239, -163.692, -24.316, 6.021, 0, 'Fire of Aku\'mai - Summon Creature Aku\'mai Snapjaw'),
(32932, 2, 2, 10, 4825, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -867.178, -153.903, -24.310, 4.957, 0, 'Fire of Aku\'mai - Summon Creature Aku\'mai Snapjaw'),
(32932, 2, 3, 37, 15, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Increment Instance Data Fires Lit'),
(32933, 1, 0, 2, 9, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Set Flags Locked'),
(32933, 2, 0, 10, 4823, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -770.273, -153.640, -24.310, 0.925, 0, 'Fire of Aku\'mai - Summon Creature Barbed Crustacean'),
(32933, 2, 1, 10, 4823, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -770.001, -174.990, -24.315, 3.840, 0, 'Fire of Aku\'mai - Summon Creature Barbed Crustacean'),
(32933, 2, 2, 10, 4823, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -866.898, -164.926, -24.316, 3.910, 0, 'Fire of Aku\'mai - Summon Creature Barbed Crustacean'),
(32933, 2, 3, 10, 4823, 0, 0, 0, 0, 0, 0, 1, 0, 482903, -1, 7, -866.688, -174.556, -24.315, 5.411, 0, 'Fire of Aku\'mai - Summon Creature Barbed Crustacean'),
(32933, 2, 4, 37, 15, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Fire of Aku\'mai - Increment Instance Data Fires Lit');

-- Idle movement first, the template random movement would pull them back to their summon point.
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(482902, 0, 0, 20, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Shrine Wave - Idle Movement'),
(482902, 1, 0, 3, 3, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, -819.5, -175.5, -25.9, 5, 0, 'Shrine Wave - Walk to a Random Point on the South Side'),
(482903, 0, 0, 20, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Shrine Wave - Idle Movement'),
(482903, 1, 0, 3, 3, 0, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, -818.5, -154.5, -25.88, 5, 0, 'Shrine Wave - Walk to a Random Point on the North Side');

-- Shrine wave adds.
REPLACE INTO `creature_spells` (`entry`, `name`, `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`, `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`, `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`, `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`, `spellId_5`, `probability_5`, `castTarget_5`, `targetParam1_5`, `targetParam2_5`, `castFlags_5`, `delayInitialMin_5`, `delayInitialMax_5`, `delayRepeatMin_5`, `delayRepeatMax_5`, `scriptId_5`, `spellId_6`, `probability_6`, `castTarget_6`, `targetParam1_6`, `targetParam2_6`, `castFlags_6`, `delayInitialMin_6`, `delayInitialMax_6`, `delayRepeatMin_6`, `delayRepeatMax_6`, `scriptId_6`, `spellId_7`, `probability_7`, `castTarget_7`, `targetParam1_7`, `targetParam2_7`, `castFlags_7`, `delayInitialMin_7`, `delayInitialMax_7`, `delayRepeatMin_7`, `delayRepeatMax_7`, `scriptId_7`, `spellId_8`, `probability_8`, `castTarget_8`, `targetParam1_8`, `targetParam2_8`, `castFlags_8`, `delayInitialMin_8`, `delayInitialMax_8`, `delayRepeatMin_8`, `delayRepeatMax_8`, `scriptId_8`) VALUES (49780, 'Blackfathom Deeps - Aku\'mai Servant', 8398, 100, 4, 0, 0, 0, 2, 4, 5, 8, 0, 865, 100, 4, 0, 0, 1, 9, 12, 12, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
UPDATE `creature_template` SET `auras`='8393' WHERE `entry`=4823;

-- --------------------------------------------------------------------------------------------------
-- Trash: Fallenroot Shadowstalker (4798), Fallenroot Hellcaller (4799), Blackfathom Sea Witch (4805),
--        Blackfathom Myrmidon (4807)
-- --------------------------------------------------------------------------------------------------

-- Sneak: stealthed and slowed until the pull.
UPDATE `creature_template` SET `auras`='7939 22766' WHERE `entry`=4798;

DELETE FROM `creature_spells` WHERE `entry` IN (47980, 47990, 48050, 48070);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(47980, 'Blackfathom Deeps - Fallenroot Shadowstalker',
    6205, 100, 1, 0, 0, 32,  0, 10, 12, 24, 0,    -- Curse of Weakness
       0,   0, 0, 0, 0,  0,  0,  0,  0,  0, 0),
(47990, 'Blackfathom Deeps - Fallenroot Hellcaller',
    8129, 100, 4, 260, 0,  0,  3, 23,  9, 18, 0,  -- Mana Burn (random mana user, no totem)
    9613, 100, 1, 0, 0,  8,  0,  0,  2,  2, 0),   -- Shadow Bolt
(48050, 'Blackfathom Deeps - Blackfathom Sea Witch',
     122, 100, 4, 0, 0,  0,  2, 10, 16, 20, 0,    -- Frost Nova (waits for an enemy within 10 yd)
       0,   0, 0, 0, 0,  0,  0,  0,  0,  0, 0),
(48070, 'Blackfathom Deeps - Blackfathom Myrmidon',
    8379, 100, 1, 0, 0,  0,  2, 15, 20, 30, 0,    -- Disarm
       0,   0, 0, 0, 0,  0,  0,  0,  0,  0, 0);

-- Frost Ward in one of ten fights.
DELETE FROM `creature_ai_events` WHERE `creature_id`=4805;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 480501 AND 480599;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(480503, 0, 0, 15, 6143, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Blackfathom Sea Witch - Cast Spell Frost Ward'),
(480504, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Blackfathom Sea Witch - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(480503, 4805, 0, 0, 0, 10, 0, 3000, 6000, 0, 0, 480503, 0, 0, 'Blackfathom Sea Witch - Cast Frost Ward'),
(480504, 4805, 0, 2, 0, 100, 4, 15, 0, 0, 0, 480504, 0, 0, 'Blackfathom Sea Witch - Flee at 15% HP');

-- --------------------------------------------------------------------------------------------------
-- Trash: Twilight Acolyte (4809), Twilight Reaver (4810), Twilight Aquamancer (4811), Twilight Loreseeker (4812),
--        Twilight Shadowmage (4813), Twilight Elementalist (4814), Aqua Guardian (6047)
-- --------------------------------------------------------------------------------------------------

-- The Acolyte heals and renews injured allies and itself. Enlarge goes on an ally, never on the Loreseeker itself.
-- The four shocks of the Elementalist share one cooldown.
DELETE FROM `creature_spells` WHERE `entry` IN (48090, 48100, 48120, 48130, 48140, 60470);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`,
    `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`) VALUES
(48090, 'Blackfathom Deeps - Twilight Acolyte',
     2055, 100, 17, 0,   50,  0,  3, 15,  3, 15, 0,    -- Heal (friendly below 50 %)
     8362, 100, 17, 0,   20,  0,  3, 20, 10, 30, 0,    -- Renew (friendly below 80 %)
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0),
(48100, 'Blackfathom Deeps - Twilight Reaver',
     8374, 100,  1, 0,    0,  0,  1, 10,  2, 12, 0,    -- Arcing Smash
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0),
(48120, 'Blackfathom Deeps - Twilight Loreseeker',
    18972, 100,  4, 0,    0, 32, 8, 20, 12, 20, 0,    -- Slow
     8365, 100, 20, 0, 8365,  0,  8, 20,  6, 12, 0,    -- Enlarge (ally without it)
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0),
(48130, 'Blackfathom Deeps - Twilight Shadowmage',
     7645, 100,  5, 0,    0, 32,  18, 26, 24, 30, 0,    -- Dominate Mind
     9613, 100,  1, 0,    0,  8,  0,  0,  2,  2, 0,    -- Shadow Bolt
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0),
(48140, 'Blackfathom Deeps - Twilight Elementalist',
     8046, 100,  4, 0,    0,  0,  7, 21,  9, 18, 0,    -- Earth Shock
     8052, 100,  4, 0,    0,  0,  5, 20, 13, 19, 0,    -- Flame Shock
     8056, 100,  1, 0,    0,  0,  5, 20, 11, 15, 0,    -- Frost Shock
     2609, 100,  1, 0,    0,  0,  5, 20,  7, 21, 0),   -- Shock
(60470, 'Blackfathom Deeps - Aqua Guardian',
      865, 100,  4, 0,    0,  0,  8, 16, 15, 30, 0,    -- Frost Nova (waits for an enemy within 10 yd)
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0,
        0,   0,  0, 0,    0,  0,  0,  0,  0,  0, 0);

-- Rises from the water for 2 s after the summon, not attackable meanwhile.
UPDATE `creature_template` SET `spawn_spell_id`=7398 WHERE `entry`=6047;

-- Every Twilight unit shares the four aggro texts. Acolyte, Reaver, Aquamancer and Loreseeker share their spawn
-- points (random entries, instance-wide section), so each of them drops the Blackfathom channel on aggro and talks
-- out of combat on the spawns of the talking groups (Talk, Talk, Question).
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(330, 52, 27398, 26324, 26315, 26316, 0),   -- DB guid: talking Twilight spawns
(331, 52, 26317, 26318, 27407, 26327, 0),   -- DB guid: talking Twilight spawns
(332, -2, 330, 331, 0, 0, 0);

-- Renew and Enlarge moved to the spells lists.
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (4809, 4810, 4811, 4812, 4813, 4814);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 480901 AND 481499;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(480903, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Acolyte - Flee'),
(480904, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Acolyte - Say Text'),
(480905, 0, 0, 14, 8734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Acolyte - Remove Aura Blackfathom Channeling'),
(480906, 0, 0, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Acolyte - Emote Talk or Question'),
(481002, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Reaver - Flee'),
(481003, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Reaver - Say Text'),
(481004, 0, 0, 14, 8734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Reaver - Remove Aura Blackfathom Channeling'),
(481005, 0, 0, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Reaver - Emote Talk or Question'),
(481101, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Aquamancer - Say Text'),
(481102, 0, 0, 15, 8372, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Aquamancer - Cast Spell Summon Aqua Guardian'),
(481103, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Aquamancer - Flee'),
(481104, 0, 0, 14, 8734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Aquamancer - Remove Aura Blackfathom Channeling'),
(481105, 0, 0, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Aquamancer - Emote Talk or Question'),
(481203, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Loreseeker - Flee'),
(481204, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Loreseeker - Say Text'),
(481205, 0, 0, 14, 8734, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Loreseeker - Remove Aura Blackfathom Channeling'),
(481206, 0, 0, 1, 1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Loreseeker - Emote Talk or Question'),
(481301, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Shadowmage - Say Text'),
(481302, 0, 0, 15, 12746, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Shadowmage - Cast Spell Summon Voidwalker'),
(481405, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Twilight Elementalist - Flee'),
(481406, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2406, 2407, 2408, 2409, 0, 0, 0, 0, 0, 'Twilight Elementalist - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(480903, 4809, 0, 2, 0, 100, 4, 15, 0, 0, 0, 480903, 0, 0, 'Twilight Acolyte - Flee at 15% HP'),
(480904, 4809, 0, 4, 0, 5, 0, 0, 0, 0, 0, 480904, 0, 0, 'Twilight Acolyte - Random Say on Aggro'),
(480905, 4809, 0, 4, 0, 100, 0, 0, 0, 0, 0, 480905, 0, 0, 'Twilight Acolyte - Remove Blackfathom Channeling on Aggro'),
(480906, 4809, 332, 1, 0, 100, 1, 1000, 26000, 11000, 26000, 480906, 0, 0, 'Twilight Acolyte - Emote Talk OOC'),
(481002, 4810, 0, 2, 0, 100, 4, 15, 0, 0, 0, 481002, 0, 0, 'Twilight Reaver - Flee at 15% HP'),
(481003, 4810, 0, 4, 0, 5, 0, 0, 0, 0, 0, 481003, 0, 0, 'Twilight Reaver - Random Say on Aggro'),
(481004, 4810, 0, 4, 0, 100, 0, 0, 0, 0, 0, 481004, 0, 0, 'Twilight Reaver - Remove Blackfathom Channeling on Aggro'),
(481005, 4810, 332, 1, 0, 100, 1, 1000, 26000, 11000, 26000, 481005, 0, 0, 'Twilight Reaver - Emote Talk OOC'),
(481101, 4811, 0, 4, 0, 5, 0, 0, 0, 0, 0, 481101, 0, 0, 'Twilight Aquamancer - Random Say on Aggro'),
(481102, 4811, 0, 1, 0, 100, 1, 1000, 1000, 0, 0, 481102, 0, 0, 'Twilight Aquamancer - Summon Aqua Guardian on Spawn'),
(481103, 4811, 0, 2, 0, 100, 4, 15, 0, 0, 0, 481103, 0, 0, 'Twilight Aquamancer - Flee at 15% HP'),
(481104, 4811, 0, 4, 0, 100, 0, 0, 0, 0, 0, 481104, 0, 0, 'Twilight Aquamancer - Remove Blackfathom Channeling on Aggro'),
(481105, 4811, 332, 1, 0, 100, 1, 1000, 26000, 11000, 26000, 481105, 0, 0, 'Twilight Aquamancer - Emote Talk OOC'),
(481203, 4812, 0, 2, 0, 100, 4, 15, 0, 0, 0, 481203, 0, 0, 'Twilight Loreseeker - Flee at 15% HP'),
(481204, 4812, 0, 4, 0, 5, 0, 0, 0, 0, 0, 481204, 0, 0, 'Twilight Loreseeker - Random Say on Aggro'),
(481205, 4812, 0, 4, 0, 100, 0, 0, 0, 0, 0, 481205, 0, 0, 'Twilight Loreseeker - Remove Blackfathom Channeling on Aggro'),
(481206, 4812, 332, 1, 0, 100, 1, 1000, 26000, 11000, 26000, 481206, 0, 0, 'Twilight Loreseeker - Emote Talk OOC'),
(481301, 4813, 0, 4, 0, 5, 0, 0, 0, 0, 0, 481301, 0, 0, 'Twilight Shadowmage - Random Say on Aggro'),
(481302, 4813, 0, 1, 0, 100, 0, 1000, 1000, 0, 0, 481302, 0, 0, 'Twilight Shadowmage - Summon Voidwalker on Spawn'),
(481405, 4814, 0, 2, 0, 100, 4, 15, 0, 0, 0, 481405, 0, 0, 'Twilight Elementalist - Flee at 15% HP'),
(481406, 4814, 0, 4, 0, 5, 0, 0, 0, 0, 0, 481406, 0, 0, 'Twilight Elementalist - Random Say on Aggro');

-- Out of combat four Twilight spawns channel (27397, 27408, 26313, 26333) and three kneel (27399, 26311, 27412).
UPDATE `creature_addon` SET `auras`=NULL WHERE `guid`=27396;

INSERT INTO `creature_addon` (`guid`, `patch`, `stand_state`) VALUES
(27412, 0, 8);

-- --------------------------------------------------------------------------------------------------
-- Trash: Murkshallow Snapclaw (4815), Blindlight Murloc (4818), Blindlight Muckdweller (4819), Blindlight Oracle (4820)
-- --------------------------------------------------------------------------------------------------

-- The Murloc takes Defensive Stance early in every fight.
DELETE FROM `creature_spells` WHERE `entry` IN (48150, 48180, 48200);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(48150, 'Blackfathom Deeps - Murkshallow Snapclaw',
    8379, 100,  1, 0,  0,  0, 10, 25,  16,  20, 0,    -- Disarm
       0,   0,  0, 0,  0,  0,  0,  0,   0,   0, 0,
       0,   0,  0, 0,  0,  0,  0,  0,   0,   0, 0),
(48180, 'Blackfathom Deeps - Blindlight Murloc',
    7405,  85,  1, 0,  0,  0,  0, 10,  8,  12, 0,    -- Sunder Armor
    7164, 100,  0, 0,  0,  0,  0, 5, 180, 180, 0,    -- Defensive Stance
       0,   0,  0, 0,  0,  0,  0,  0,   0,   0, 0),
(48190, 'Blackfathom Deeps - Blindlight Muckdweller',
    8382, 100,  1, 0,  0, 32,  5, 15,  20,  30, 0,    -- Leech Poison
       0,   0,  0, 0,  0,  0,  0,  0,   0,   0, 0,
       0,   0,  0, 0,  0,  0,  0,  0,   0,   0, 0),
(48200, 'Blackfathom Deeps - Blindlight Oracle',
    6063, 100, 17, 0, 70,  0,  5, 20,  25,  40, 0,    -- Heal (friendly below 30 %)
    8362, 100, 17, 0,  0,  0, 10, 30,  40,  55, 0,    -- Renew (friendly below 50 %)
    9532, 100,  1, 0,  0,  8,  0,  0,   2,   2, 0);   -- Lightning Bolt

UPDATE `creature_template` SET `spell_list_id`=48190 WHERE `entry`=4819;

-- Leech Poison moved to the spells list.
DELETE FROM `creature_ai_events` WHERE `creature_id`=4819;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 481901 AND 481999;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(481901, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Blindlight Muckdweller - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(481901, 4819, 0, 2, 0, 100, 4, 15, 0, 0, 0, 481901, 0, 0, 'Blindlight Muckdweller - Flee at 15% HP');

-- --------------------------------------------------------------------------------------------------
-- Trash: Skittering Crustacean (4821), Snapping Crustacean (4822), Deep Pool Threshfin (4827)
-- --------------------------------------------------------------------------------------------------

UPDATE `creature_template` SET `auras`='4161' WHERE `entry`=4822;

DELETE FROM `creature_spells` WHERE `entry`=48270;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(48270, 'Blackfathom Deeps - Deep Pool Threshfin',
    3604, 100, 1, 0, 0, 0, 3, 15, 20, 25, 0); -- Tendon Rip

-- Hyper Coward speeds the Skittering Crustacean up before it flees.
DELETE FROM `creature_ai_events` WHERE `creature_id`=4821;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 482101 AND 482199;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(482101, 0, 0, 15, 8392, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Skittering Crustacean - Cast Spell Hyper Coward'),
(482101, 0, 1, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Skittering Crustacean - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(482101, 4821, 0, 2, 0, 100, 4, 30, 0, 0, 0, 482101, 0, 0, 'Skittering Crustacean - Cast Hyper Coward and Flee at 30% HP');

-- --------------------------------------------------------------------------------------------------
-- Argent Guard Thaelrid (4787)
-- --------------------------------------------------------------------------------------------------

UPDATE `quest_template` SET `CompleteScript`=1198 WHERE `entry`=1198;

INSERT INTO `quest_end_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(1198, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1677, 0, 0, 0, 0, 0, 0, 0, 0, 'In Search of Thaelrid: Argent Guard Thaelrid - Say Text');

-- --------------------------------------------------------------------------------------------------
-- Gameobjects
-- --------------------------------------------------------------------------------------------------

-- Twelve Giant Clams, two veins and at most one of the two crates per instance.
UPDATE `pool_template` SET `max_limit`=12 WHERE `entry`=1341;
UPDATE `pool_template` SET `max_limit`=2 WHERE `entry`=14274;

INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(1091, 1, 'Blackfathom Deeps - Weapon Crate / Armor Crate (Master Pool)', 0, 0, 0, 10);

INSERT INTO `pool_pool` (`pool_id`, `mother_pool`, `chance`, `description`, `flags`) VALUES
(8840, 1091, 0, 'Weapon Crate / Armor Crate - Blackfathom Deeps', 0),
(8841, 1091, 0, 'Weapon Crate / Armor Crate - Blackfathom Deeps', 0);

-- Second campfire inside the campfire of the Argent Guard's camp.
DELETE FROM `gameobject` WHERE `guid`=846;

-- --------------------------------------------------------------------------------------------------
-- Instance-wide: random entries, spawns, patrols
-- --------------------------------------------------------------------------------------------------

-- Every spawn point of a trash family picks one of the family's entries.
UPDATE `creature` SET `id`=4798, `id2`=4799, `id3`=4805, `id4`=4807, `mana_percent`=100 WHERE `map`=48 AND `id` IN (4798, 4799, 4805, 4807);
UPDATE `creature` SET `id`=4815, `id2`=4818, `id3`=4821, `mana_percent`=100 WHERE `map`=48 AND `id` IN (4815, 4818, 4821);
UPDATE `creature` SET `id`=4809, `id2`=4810, `id3`=4811, `id4`=4812, `mana_percent`=100 WHERE `map`=48 AND `id` IN (4809, 4810, 4811, 4812);
UPDATE `creature` SET `id`=4813, `id2`=4814, `mana_percent`=100 WHERE `map`=48 AND `id` IN (4813, 4814);

-- Two Fallenroot spawns next to Lorgus' southern point and a Twilight patrol in the halls.
INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2715, 4798, 4799, 4805, 4807, 0, 48, -624.232, -14.4385, -21.8731, 0.383972, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2716, 4798, 4799, 4805, 4807, 0, 48, -618.076, -8.71146, -23.3561, 1.48353, 7200, 7200, 1, 100, 100, 1, 0, 0, 0, 10),
(2717, 4809, 4810, 4811, 4812, 0, 48, -721.9819, -83.1706, -37.7369, 1.5708, 7200, 7200, 0, 100, 100, 2, 0, 0, 0, 10);

-- The Fallenroot spawns on the old patrol paths stand still or wander around their spawn point.
DELETE FROM `creature_movement` WHERE `id` IN (26137, 26140, 26147, 26148, 26149, 26151, 26152, 26153, 26286, 26307, 26308, 26310, 26319);

UPDATE `creature` SET `movement_type`=0, `wander_distance`=0 WHERE `guid` IN (26137, 26140, 26147, 26151, 26153, 26307, 26310, 26319);
UPDATE `creature` SET `movement_type`=1, `wander_distance`=3 WHERE `guid` IN (26149, 26286, 26308);
UPDATE `creature` SET `movement_type`=1, `wander_distance`=4 WHERE `guid`=26152;
UPDATE `creature` SET `position_x`=-621.3385, `position_y`=67.29613, `position_z`=-55.72493, `movement_type`=1, `wander_distance`=2 WHERE `guid`=26148;

-- Most Twilight spawns of the halls wander around their spawn point, many Fallenroot spawns stand still.
UPDATE `creature` SET `movement_type`=1, `wander_distance`=2 WHERE `guid` IN (26312, 26320, 26322, 26325, 26328, 26330, 27352, 27409, 27410, 27413, 27415);
UPDATE `creature` SET `movement_type`=1, `wander_distance`=3 WHERE `guid` IN (26170, 26321);
UPDATE `creature` SET `movement_type`=1, `wander_distance`=4 WHERE `guid` IN (26331, 27396);
UPDATE `creature` SET `movement_type`=1, `wander_distance`=5 WHERE `guid`=27420;
UPDATE `creature` SET `movement_type`=0, `wander_distance`=0 WHERE `guid` IN (26138, 26141, 26142, 26143, 26144, 26145, 26146, 26150, 26154, 26155, 26156, 26299, 26300, 26304, 26305, 26309, 26323);

-- Patrols without stops: the swimmers of the first pools, a murloc loop at Gelihast, the Twilight halls and both
-- sides of Kelris' shrine.
DELETE FROM `creature_movement` WHERE `id` IN (26332, 27426, 27428);

UPDATE `creature` SET `movement_type`=2, `wander_distance`=0 WHERE `guid` IN (18742, 18989, 18992, 22318, 26012, 26016, 26113, 26135);

INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(18742, 1, -408.3839, 34.7331, -48.5195, 100, 0, 0, 0, 0),
(18742, 2, -419.3214, 38.4844, -48.357, 100, 0, 0, 0, 0),
(18742, 3, -429.391, 39.1384, -48.1916, 100, 0, 0, 0, 0),
(18742, 4, -437.6924, 30.4037, -48.1182, 100, 0, 0, 0, 0),
(18742, 5, -447.5919, 17.8279, -48.0673, 100, 0, 0, 0, 0),
(18742, 6, -459.0174, 11.5413, -48.1312, 100, 0, 0, 0, 0),
(18742, 7, -448.9672, 9.8782, -47.9999, 100, 0, 0, 0, 0),
(18742, 8, -441.3295, 10.139, -48.026, 100, 0, 0, 0, 0),
(18742, 9, -426.7073, 9.2655, -48.2219, 100, 0, 0, 0, 0),
(18742, 10, -415.3412, 10.5977, -48.1432, 100, 0, 0, 0, 0),
(18742, 11, -410.273, 22.8632, -48.4303, 100, 0, 0, 0, 0),
(18989, 1, -312.6897, 195.2218, -64.9234, 100, 0, 0, 0, 0),
(18989, 2, -314.3341, 204.3649, -67.6386, 100, 0, 0, 0, 0),
(18989, 3, -325.9, 206.7809, -69.1795, 100, 0, 0, 0, 0),
(18989, 4, -332.985, 212.6192, -69.7788, 100, 0, 0, 0, 0),
(18989, 5, -347.7885, 215.8291, -68.5407, 100, 0, 0, 0, 0),
(18989, 6, -365.4329, 244.2686, -68.8198, 100, 0, 0, 0, 0),
(18989, 7, -379.9201, 267.8573, -73.755, 100, 0, 0, 0, 0),
(18989, 8, -387.4745, 260.5574, -69.8282, 100, 0, 0, 0, 0),
(18989, 9, -374.0005, 239.8572, -67.4891, 100, 0, 0, 0, 0),
(18989, 10, -365.6734, 216.7673, -67.5459, 100, 0, 0, 0, 0),
(18989, 11, -341.6102, 203.9681, -68.78, 100, 0, 0, 0, 0),
(18989, 12, -327.2323, 191.6226, -66.6234, 100, 0, 0, 0, 0),
(18992, 1, -424.9546, 118.6752, -71.2631, 100, 0, 0, 0, 0),
(18992, 2, -450.5014, 132.7669, -70.9783, 100, 0, 0, 0, 0),
(18992, 3, -446.7575, 143.8771, -68.0334, 100, 0, 0, 0, 0),
(18992, 4, -475.5738, 146.88, -71.0466, 100, 0, 0, 0, 0),
(18992, 5, -492.2889, 134.7372, -73.7721, 100, 0, 0, 0, 0),
(18992, 6, -478.4159, 133.4919, -71.6593, 100, 0, 0, 0, 0),
(18992, 7, -482.5792, 118.826, -73.898, 100, 0, 0, 0, 0),
(18992, 8, -458.1884, 113.2105, -73.4887, 100, 0, 0, 0, 0),
(18992, 9, -459.3055, 101.7185, -69.9347, 100, 0, 0, 0, 0),
(18992, 10, -433.5576, 89.5358, -67.6152, 100, 0, 0, 0, 0),
(18992, 11, -420.8313, 92.84758, -67.605, 100, 0, 0, 0, 0),
(18992, 12, -420.9192, 103.289, -69.3579, 100, 0, 0, 0, 0),
(22318, 1, -351.3152, 215.5415, -68.4556, 100, 0, 0, 0, 0),
(22318, 2, -372.697, 241.5039, -67.7921, 100, 0, 0, 0, 0),
(22318, 3, -383.3884, 263.7934, -72.0701, 100, 0, 0, 0, 0),
(22318, 4, -375.8889, 277.5705, -77.9402, 100, 0, 0, 0, 0),
(22318, 5, -354.8918, 293.0571, -75.5511, 100, 0, 0, 0, 0),
(22318, 6, -338.5981, 311.4889, -61.8753, 100, 0, 0, 0, 0),
(22318, 7, -354.8918, 293.0571, -75.5511, 100, 0, 0, 0, 0),
(22318, 8, -375.8889, 277.5705, -77.9402, 100, 0, 0, 0, 0),
(22318, 9, -383.3884, 263.7934, -72.0701, 100, 0, 0, 0, 0),
(22318, 10, -372.697, 241.5039, -67.7921, 100, 0, 0, 0, 0),
(22318, 11, -351.3152, 215.5415, -68.4556, 100, 0, 0, 0, 0),
(22318, 12, -366.5403, 207.2853, -66.0858, 100, 0, 0, 0, 0),
(22318, 13, -397.4759, 177.1737, -57.10587, 100, 0, 0, 0, 0),
(22318, 14, -366.5403, 207.2853, -66.0858, 100, 0, 0, 0, 0),
(26012, 1, -520.6754, 158.7926, -77.559, 100, 0, 0, 0, 0),
(26012, 2, -504.2006, 155.4754, -75.1084, 100, 0, 0, 0, 0),
(26012, 3, -493.9902, 149.2759, -73.5016, 100, 0, 0, 0, 0),
(26012, 4, -477.1917, 139.2659, -71.4009, 100, 0, 0, 0, 0),
(26012, 5, -458.7545, 114.02, -73.5841, 100, 0, 0, 0, 0),
(26012, 6, -426.8451, 115.3924, -71.3544, 100, 0, 0, 0, 0),
(26012, 7, -440.0567, 117.9106, -71.9784, 100, 0, 0, 0, 0),
(26012, 8, -458.7545, 114.02, -73.5841, 100, 0, 0, 0, 0),
(26012, 9, -477.1917, 139.2659, -71.4009, 100, 0, 0, 0, 0),
(26012, 10, -493.9902, 149.2759, -73.5016, 100, 0, 0, 0, 0),
(26012, 11, -504.2006, 155.4754, -75.1084, 100, 0, 0, 0, 0),
(26016, 1, -491.3315, 259.8104, -63.4706, 100, 0, 0, 0, 0),
(26016, 2, -480.7609, 277.6805, -65.1262, 100, 0, 0, 0, 0),
(26016, 3, -464.0764, 289.3531, -63.2929, 100, 0, 0, 0, 0),
(26016, 4, -480.7609, 277.6805, -65.1262, 100, 0, 0, 0, 0),
(26016, 5, -491.3315, 259.8104, -63.4706, 100, 0, 0, 0, 0),
(26016, 6, -510.9908, 238.6119, -63.0753, 100, 0, 0, 0, 0),
(26016, 7, -514.9683, 222.5273, -62.8889, 100, 0, 0, 0, 0),
(26016, 8, -561.8478, 226.888, -58.99418, 100, 0, 0, 0, 0),
(26016, 9, -581.5748, 226.1233, -53.36364, 100, 0, 0, 0, 0),
(26016, 10, -561.8478, 226.888, -58.99418, 100, 0, 0, 0, 0),
(26016, 11, -514.9683, 222.5273, -62.8889, 100, 0, 0, 0, 0),
(26016, 12, -510.9908, 238.6119, -63.0753, 100, 0, 0, 0, 0),
(26113, 1, -413.5023, 346.3607, -71.514, 100, 0, 0, 0, 0),
(26113, 2, -413.0795, 313.4059, -68.2355, 100, 0, 0, 0, 0),
(26113, 3, -408.8069, 290.0817, -69.384, 100, 0, 0, 0, 0),
(26113, 4, -401.3845, 282.5573, -70.6472, 100, 0, 0, 0, 0),
(26113, 5, -391.9267, 275.1051, -73.5945, 100, 0, 0, 0, 0),
(26113, 6, -380.2917, 269.4574, -74.306, 100, 0, 0, 0, 0),
(26113, 7, -371.7225, 256.0577, -71.0883, 100, 0, 0, 0, 0),
(26113, 8, -372.4723, 233.9956, -67.2524, 100, 0, 0, 0, 0),
(26113, 9, -371.7225, 256.0577, -71.0883, 100, 0, 0, 0, 0),
(26113, 10, -380.2917, 269.4574, -74.306, 100, 0, 0, 0, 0),
(26113, 11, -391.9267, 275.1051, -73.5945, 100, 0, 0, 0, 0),
(26113, 12, -401.3845, 282.5573, -70.6472, 100, 0, 0, 0, 0),
(26113, 13, -408.8069, 290.0817, -69.384, 100, 0, 0, 0, 0),
(26113, 14, -413.0795, 313.4059, -68.2355, 100, 0, 0, 0, 0),
(26135, 1, -507.8073, 181.4942, -66.9822, 100, 0, 0, 0, 0),
(26135, 2, -518.4916, 195.3027, -64.3113, 100, 0, 0, 0, 0),
(26135, 3, -524.0177, 201.0321, -63.4054, 100, 0, 0, 0, 0),
(26135, 4, -519.2745, 210.4481, -62.8889, 100, 0, 0, 0, 0),
(26135, 5, -518.0081, 230.653, -62.88893, 100, 0, 0, 0, 0),
(26135, 6, -529.4503, 229.5154, -62.84446, 100, 0, 0, 0, 0),
(26135, 7, -548.8359, 237.1, -60.4983, 100, 0, 0, 0, 0),
(26135, 8, -562.8614, 217.1109, -58.962, 100, 0, 0, 0, 0),
(26135, 9, -544.6967, 196.5163, -61.5753, 100, 0, 0, 0, 0),
(26135, 10, -529.022, 193.4121, -65.1781, 100, 0, 0, 0, 0),
(26135, 11, -524.8867, 186.5259, -66.4584, 100, 0, 0, 0, 0),
(26135, 12, -514.6541, 169.2747, -73.9575, 100, 0, 0, 0, 0),
(26332, 1, -766.0876, -58.469, -29.9311, 100, 0, 0, 0, 0),
(26332, 2, -785.5948, -57.5816, -29.7118, 100, 0, 0, 0, 0),
(26332, 3, -800.2798, -56.9199, -29.6816, 100, 0, 0, 0, 0),
(26332, 4, -817.287, -57.9344, -29.6844, 100, 0, 0, 0, 0),
(26332, 5, -816.993, -75.599, -29.739, 100, 0, 0, 0, 0),
(26332, 6, -817.287, -57.9344, -29.6844, 100, 0, 0, 0, 0),
(26332, 7, -800.2798, -56.9199, -29.6816, 100, 0, 0, 0, 0),
(26332, 8, -785.5948, -57.5816, -29.7118, 100, 0, 0, 0, 0),
(26332, 9, -766.0876, -58.469, -29.9311, 100, 0, 0, 0, 0),
(26332, 10, -747.8793, -57.7758, -30.0393, 100, 0, 0, 0, 0),
(26332, 11, -735.8011, -58.0511, -34.1435, 100, 0, 0, 0, 0),
(26332, 12, -722.1997, -56.5699, -37.7366, 100, 0, 0, 0, 0),
(26332, 13, -720.7798, -16.8997, -37.7387, 100, 0, 0, 0, 0),
(26332, 14, -722.1997, -56.5699, -37.7366, 100, 0, 0, 0, 0),
(26332, 15, -735.8011, -58.0511, -34.1435, 100, 0, 0, 0, 0),
(26332, 16, -747.8793, -57.7758, -30.0393, 100, 0, 0, 0, 0),
(27426, 1, -785.7342, -154.8041, -25.8701, 100, 0, 0, 0, 0),
(27426, 2, -793.7449, -146.3496, -25.87, 100, 0, 0, 0, 0),
(27426, 3, -802.4468, -138.7303, -25.8603, 100, 0, 0, 0, 0),
(27426, 4, -793.7449, -146.3496, -25.87, 100, 0, 0, 0, 0),
(27426, 5, -785.7342, -154.8041, -25.8701, 100, 0, 0, 0, 0),
(27426, 6, -784.0563, -161.7755, -25.8701, 100, 0, 0, 0, 0),
(27426, 7, -784.5096, -172.494, -25.8701, 100, 0, 0, 0, 0),
(27426, 8, -793.0112, -180.1124, -25.8701, 100, 0, 0, 0, 0),
(27426, 9, -802.3135, -185.5988, -25.87, 100, 0, 0, 0, 0),
(27426, 10, -805.5164, -194.2221, -25.87, 100, 0, 0, 0, 0),
(27426, 11, -802.3135, -185.5988, -25.87, 100, 0, 0, 0, 0),
(27426, 12, -793.0112, -180.1124, -25.8701, 100, 0, 0, 0, 0),
(27426, 13, -784.5096, -172.494, -25.8701, 100, 0, 0, 0, 0),
(27426, 14, -784.0563, -161.7755, -25.8701, 100, 0, 0, 0, 0),
(27428, 1, -843.2913, -145.9669, -25.8701, 100, 0, 0, 0, 0),
(27428, 2, -853.636, -150.722, -25.8701, 100, 0, 0, 0, 0),
(27428, 3, -853.6155, -161.6433, -25.8701, 100, 0, 0, 0, 0),
(27428, 4, -851.3625, -175.4402, -25.8701, 100, 0, 0, 0, 0),
(27428, 5, -840.5754, -176.5199, -25.8701, 100, 0, 0, 0, 0),
(27428, 6, -833.7053, -184.9684, -25.8701, 100, 0, 0, 0, 0),
(27428, 7, -832.7295, -193.6315, -25.87, 100, 0, 0, 0, 0),
(27428, 8, -833.7053, -184.9684, -25.8701, 100, 0, 0, 0, 0),
(27428, 9, -840.5754, -176.5199, -25.8701, 100, 0, 0, 0, 0),
(27428, 10, -851.3625, -175.4402, -25.8701, 100, 0, 0, 0, 0),
(27428, 11, -853.6155, -161.6433, -25.8701, 100, 0, 0, 0, 0),
(27428, 12, -853.636, -150.722, -25.8701, 100, 0, 0, 0, 0),
(27428, 13, -843.2913, -145.9669, -25.8701, 100, 0, 0, 0, 0),
(27428, 14, -837.0903, -141.7831, -25.8701, 100, 0, 0, 0, 0),
(2717, 1, -721.3069, -60.5695, -37.7379, 100, 0, 0, 0, 0),
(2717, 2, -721.2563, -42.8578, -37.738, 100, 0, 0, 0, 0),
(2717, 3, -720.5421, -28.8556, -37.739, 100, 0, 0, 0, 0),
(2717, 4, -706.97, -28.572, -34.3683, 100, 0, 0, 0, 0),
(2717, 5, -696.3712, -29.4693, -30.0333, 100, 0, 0, 0, 0),
(2717, 6, -693.6689, -44.664, -30.0348, 100, 0, 0, 0, 0),
(2717, 7, -693.8522, -30.2554, -30.0333, 100, 0, 0, 0, 0),
(2717, 8, -706.6885, -29.2311, -34.2275, 100, 0, 0, 0, 0),
(2717, 9, -719.8331, -28.2034, -37.7401, 100, 0, 0, 0, 0),
(2717, 10, -721.3801, -5.7698, -33.9444, 100, 0, 0, 0, 0),
(2717, 11, -719.8331, -28.2034, -37.7401, 100, 0, 0, 0, 0),
(2717, 12, -706.6885, -29.2311, -34.2275, 100, 0, 0, 0, 0),
(2717, 13, -693.8522, -30.2554, -30.0333, 100, 0, 0, 0, 0),
(2717, 14, -693.6689, -44.664, -30.0348, 100, 0, 0, 0, 0),
(2717, 15, -696.3712, -29.4693, -30.0333, 100, 0, 0, 0, 0),
(2717, 16, -706.97, -28.572, -34.3683, 100, 0, 0, 0, 0),
(2717, 17, -720.5421, -28.8556, -37.739, 100, 0, 0, 0, 0),
(2717, 18, -721.2563, -42.8578, -37.738, 100, 0, 0, 0, 0),
(2717, 19, -721.3069, -60.5695, -37.7379, 100, 0, 0, 0, 0),
(2717, 20, -721.9819, -83.1706, -37.7369, 100, 0, 0, 0, 0),
(2717, 21, -721.1744, -98.37518, -31.89315, 100, 0, 0, 0, 0),
(2717, 22, -724.2805, -106.3816, -30.06249, 100, 0, 0, 0, 0),
(2717, 23, -721.1744, -98.37518, -31.89315, 100, 0, 0, 0, 0);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
