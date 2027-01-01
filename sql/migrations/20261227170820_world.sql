DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261227170820');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261227170820');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Aggem Thorncurse
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=44240;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4424;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 442401 AND 442499;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44240, 'Razorfen Kraul - Aggem Thorncurse',
    6192, 100, 0, 0, 0, 0, 10, 20, 40, 60, 0,  -- Battle Shout
    8286, 100, 0, 0, 0, 1, 4, 15, 30, 45, 0); -- Summon Boar Spirit

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(442401, 0, 0, 15, 14900, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Aggem Thorncurse - Cast Spell Chain Heal');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(442401, 4424, 0, 2, 0, 100, 1, 75, 0, 13000, 18000, 442401, 0, 0, 'Aggem Thorncurse - Cast Chain Heal at 75% HP');

-- Boar Spirit
UPDATE `creature_template` SET `level_min`=16 WHERE `entry`=6021;

-- --------------------------------------------------------------------------------------------------
-- Death Speaker Jargba
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=44280;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44280, 'Razorfen Kraul - Death Speaker Jargba',
    14515, 100, 5, 0, 0, 0, 7, 12, 10, 15, 0,  -- Dominate Mind
    9613, 100, 1, 0, 0, 8, 0, 0, 2, 2, 0); -- Shadow Bolt

-- --------------------------------------------------------------------------------------------------
-- Overlord Ramtusk
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=44200;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4420;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 442001 AND 442099;

-- Thunderclap is a self AoE, target 4 lets it wait for an enemy within its radius.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44200, 'Razorfen Kraul - Overlord Ramtusk',
    9128, 100, 0, 0, 0, 0, 5, 15, 30, 45, 0,  -- Battle Shout
    15548, 100, 4, 0, 0, 0, 6, 18, 13, 21, 0); -- Thunderclap

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(442001, 0, 0, 15, 7165, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Overlord Ramtusk - Cast Spell Battle Stance'),
(442002, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6178, 0, 0, 0, 0, 0, 0, 0, 0, 'Overlord Ramtusk - Say Text'),
(442002, 0, 1, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 'Overlord Ramtusk - Call for Help');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(442001, 4420, 0, 11, 0, 100, 0, 0, 0, 0, 0, 442001, 0, 0, 'Overlord Ramtusk - Cast Battle Stance on Spawn'),
(442002, 4420, 0, 4, 0, 100, 0, 0, 0, 0, 0, 442002, 0, 0, 'Overlord Ramtusk - Yell and Call For Help on Aggro');

-- --------------------------------------------------------------------------------------------------
-- Agathelos the Raging (Ward Guardian, Death's Head Ward Keeper)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=44220;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4422;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 442201 AND 442299;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44220, 'Razorfen Kraul - Agathelos the Raging',
    8285, 100, 0, 0, 0, 0, 7, 14, 25, 31, 0,  -- Rampage
    8555, 100, 1, 0, 0, 0, 60, 90, 30, 60, 0); -- Left for Dead

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(442201, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0, 'Agathelos the Raging - Call for Help'),
(442202, 0, 0, 15, 8260, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Agathelos the Raging - Cast Spell Rushing Charge'),
(442203, 0, 0, 15, 8269, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Agathelos the Raging - Cast Spell Enrage');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(442201, 4422, 0, 4, 0, 100, 0, 0, 0, 0, 0, 442201, 0, 0, 'Agathelos the Raging - Call For Help on Aggro'),
(442202, 4422, 0, 9, 0, 100, 13, 5, 60, 10000, 20000, 442202, 0, 0, 'Agathelos the Raging - Cast Rushing Charge'),
(442203, 4422, 0, 0, 0, 100, 0, 40000, 80000, 0, 0, 442203, 0, 0, 'Agathelos the Raging - Cast Enrage');

-- Left for Dead: the target feigns death (8359).
UPDATE `spell_template` SET `script_name`='spell_left_for_dead' WHERE `entry`=8555;

-- Ward Guardian
DELETE FROM `creature_spells` WHERE `entry`=44270;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4427;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 442701 AND 442799;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(44270, 'Razorfen Kraul - Ward Guardian',
    959, 100, 17, 0, 0, 0, 0, 0, 8, 18, 0); -- Healing Wave

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(442701, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Ward Guardian - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(442701, 4427, 0, 2, 0, 100, 4, 15, 0, 0, 0, 442701, 0, 0, 'Ward Guardian - Flee at 15% HP');

-- Death's Head Ward Keeper: casts the channeling again and again out of combat, no permanent aura
DELETE FROM `creature_ai_events` WHERE `creature_id`=4625;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 462501 AND 462599;

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(462501, 0, 0, 15, 7083, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Ward Keeper - Cast Spell Quillboar Channeling');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(462501, 4625, 0, 1, 0, 100, 1, 0, 0, 2000, 2000, 462501, 0, 0, 'Death\'s Head Ward Keeper - Cast Quillboar Channeling OOC');

UPDATE `creature_template` SET `auras`=NULL WHERE `entry`=4625;

-- The instance script summons Agathelos when the last Ward Keeper dies. He runs off when a player comes near his cave.
DELETE FROM `creature` WHERE `guid`=87486;
UPDATE `creature_template` SET `movement_type`=0 WHERE `entry`=4422;
UPDATE `areatrigger_template` SET `script_name`='at_agathelos_cave' WHERE `id`=262;

-- --------------------------------------------------------------------------------------------------
-- Charlga Razorflank
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=44210;
DELETE FROM `creature_ai_events` WHERE `creature_id`=4421;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 442101 AND 442199;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`,
    `spellId_4`, `probability_4`, `castTarget_4`, `targetParam1_4`, `targetParam2_4`, `castFlags_4`, `delayInitialMin_4`, `delayInitialMax_4`, `delayRepeatMin_4`, `delayRepeatMax_4`, `scriptId_4`) VALUES
(44210, 'Razorfen Kraul - Charlga Razorflank',
    6077, 100, 0, 0, 0, 0, 10, 13, 15, 30, 0,  -- Renew
    8361, 100, 0, 0, 0, 0, 2, 14, 15, 30, 0,  -- Purity
    8292, 50, 1, 0, 0, 64, 0, 0, 2, 4, 0,  -- Chain Bolt (melee)
    8292, 100, 1, 0, 0, 136, 0, 0, 2, 4, 0); -- Chain Bolt (range)

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(442101, 0, 0, 15, 8358, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Cast Spell Mana Spike'),
(442102, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6179, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Say Text'),
(442103, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6181, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Say Text'),
(442104, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6182, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Say Text'),
(442105, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6183, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Say Text'),
(442106, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6180, 0, 0, 0, 0, 0, 0, 0, 0, 'Charlga Razorflank - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(442101, 4421, 0, 3, 0, 100, 0, 10, 0, 0, 0, 442101, 0, 0, 'Charlga Razorflank - Cast Mana Spike at 10% Mana'),
(442102, 4421, 0, 4, 0, 100, 0, 0, 0, 0, 0, 442102, 0, 0, 'Charlga Razorflank - Yell on Aggro'),
(442103, 4421, 0, 2, 0, 100, 0, 75, 0, 0, 0, 442103, 0, 0, 'Charlga Razorflank - Yell at 75% HP'),
(442104, 4421, 0, 2, 0, 100, 0, 50, 0, 0, 0, 442104, 0, 0, 'Charlga Razorflank - Yell at 50% HP'),
(442105, 4421, 0, 2, 0, 100, 0, 25, 0, 0, 0, 442105, 0, 0, 'Charlga Razorflank - Yell at 25% HP'),
(442106, 4421, 0, 5, 0, 100, 0, 0, 0, 1, 0, 442106, 0, 0, 'Charlga Razorflank - Yell on Killed Player');

-- The instance script summons Charlga when the first player enters the bat cave
DELETE FROM `creature` WHERE `guid`=87487;
UPDATE `creature_template` SET `movement_type`=0 WHERE `entry`=4421;
UPDATE `areatrigger_template` SET `script_name`='at_charlga_bat_cave' WHERE `id`=463;

-- --------------------------------------------------------------------------------------------------
-- Trash: Razorfen Quilguard (4436), Razorfen Warden (4437), Razorfen Spearhide (4438), Razorfen Defender (4442), Quilguard Champion (4623)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (44360, 44370, 44380, 44420);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (4436, 4437, 4438, 4442, 4623);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 443601 AND 443699;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 443701 AND 443799;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 443801 AND 443899;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 444201 AND 444299;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 462301 AND 462399;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(44370, 'Razorfen Kraul - Razorfen Warden',
    6533, 100, 1, 0, 0, 0, 5, 20, 18, 34, 0); -- Net

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44360, 'Razorfen Kraul - Razorfen Quilguard',
    8258, 100, 0, 0, 0, 0, 1, 10, 240, 240, 0,  -- Devotion Aura
    15548, 100, 4, 0, 0, 0, 0, 18, 15, 30, 0),  -- Thunderclap
(44380, 'Razorfen Kraul - Razorfen Spearhide',
    8148, 100, 0, 0, 0, 0, 1, 3, 60, 70, 0,  -- Thorns Aura
    8259, 100, 0, 0, 0, 0, 10, 15, 10, 30, 0); -- Whirling Barrage

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(44420, 'Razorfen Kraul - Razorfen Defender',
    7164, 100, 0, 0, 0, 0, 0, 12, 180, 190, 0,  -- Defensive Stance
    3248, 100, 0, 0, 0, 0, 6, 14, 10, 30, 0,  -- Improved Blocking
    11972, 100, 1, 0, 0, 0, 2, 16, 10, 20, 0),  -- Shield Bash
(46230, 'Razorfen Kraul - Quilguard Champion',
    7164, 100, 0, 0, 0, 0, 0, 15, 180, 190, 0,  -- Defensive Stance
    15572, 100, 1, 0, 0, 0, 5, 20, 6, 16, 0,  -- Sunder Armor
    8258, 100, 0, 0, 0, 0, 3, 15, 240, 240, 0); -- Devotion Aura

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(443601, 0, 0, 15, 7165, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Quilguard - Cast Spell Battle Stance'),
(443602, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Quilguard - Flee'),
(443701, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Warden - Flee'),
(443801, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Spearhide - Flee'),
(444201, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Defender - Flee'),
(462301, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Quilguard Champion - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(443601, 4436, 0, 11, 0, 100, 0, 0, 0, 0, 0, 443601, 0, 0, 'Razorfen Quilguard - Cast Battle Stance on Spawn'),
(443602, 4436, 0, 2, 0, 100, 4, 15, 0, 0, 0, 443602, 0, 0, 'Razorfen Quilguard - Flee at 15% HP'),
(443701, 4437, 0, 2, 0, 100, 4, 15, 0, 0, 0, 443701, 0, 0, 'Razorfen Warden - Flee at 15% HP'),
(443801, 4438, 0, 2, 0, 100, 4, 15, 0, 0, 0, 443801, 0, 0, 'Razorfen Spearhide - Flee at 15% HP'),
(444201, 4442, 0, 2, 0, 100, 4, 15, 0, 0, 0, 444201, 0, 0, 'Razorfen Defender - Flee at 15% HP'),
(462301, 4623, 0, 2, 0, 100, 4, 15, 0, 0, 0, 462301, 0, 0, 'Quilguard Champion - Flee at 15% HP');

UPDATE `creature_template` SET `spell_list_id`=46230 WHERE `entry`=4623;

-- --------------------------------------------------------------------------------------------------
-- Trash: Razorfen Totemic (4440), Death's Head Acolyte (4515), Death's Head Adept (4516), Death's Head Sage (4518), Death's Head Seer (4519), Razorfen Groundshaker (4523), Razorfen Earthbreaker (4525)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (44400, 45150, 45160, 45180, 45190);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (4440, 4515, 4516, 4518, 4519, 4523, 4525);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 444001 AND 444099;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451501 AND 451599;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451601 AND 451699;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451801 AND 451899;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451901 AND 451999;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 452301 AND 452399;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 452501 AND 452599;

-- Mana Burn: random target with mana
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(44400, 'Razorfen Kraul - Razorfen Totemic',
    4971, 100, 0, 0, 0, 0, 6, 17, 30, 40, 0,  -- Healing Ward
    8376, 100, 0, 0, 0, 0, 7, 20, 20, 35, 0),  -- Earthgrab Totem
(45150, 'Razorfen Kraul - Death\'s Head Acolyte',
    8362, 100, 17, 0, 20, 0, 0, 0, 14, 19, 0,  -- Renew
    15785, 100, 4, 4, 0, 0, 3, 22, 9, 15, 0),  -- Mana Burn
(45160, 'Razorfen Kraul - Death\'s Head Adept',
    113, 100, 1, 0, 0, 0, 3, 20, 12, 28, 0,  -- Chains of Ice
    9672, 100, 1, 0, 0, 8, 0, 0, 2, 2, 0),  -- Frostbolt
(45180, 'Razorfen Kraul - Death\'s Head Sage',
    8262, 100, 0, 0, 0, 0, 6, 20, 30, 40, 0,  -- Elemental Protection Totem
    4971, 100, 0, 0, 0, 1, 8, 20, 30, 40, 0),  -- Healing Ward
(45190, 'Razorfen Kraul - Death\'s Head Seer',
    8264, 100, 0, 0, 0, 0, 5, 21, 20, 30, 0,  -- Lava Spout Totem
    4971, 100, 0, 0, 0, 1, 2, 20, 30, 40, 0),  -- Healing Ward
(45230, 'Razorfen Kraul - Razorfen Groundshaker',
    8046, 100, 1, 0, 0, 0, 4, 14, 13, 20, 0,  -- Earth Shock
    6524, 100, 4, 0, 0, 0, 8, 21, 9, 12, 0),  -- Ground Tremor
(45250, 'Razorfen Kraul - Razorfen Earthbreaker',
    8046, 100, 4, 0, 0, 0, 5, 21, 19, 30, 0,  -- Earth Shock
    8272, 100, 4, 0, 0, 32, 14, 24, 20, 35, 0); -- Mind Tremor

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(444001, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Totemic - Flee'),
(451501, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Acolyte - Flee'),
(451601, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Adept - Flee'),
(451801, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Sage - Flee'),
(451901, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Death\'s Head Seer - Flee'),
(452301, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Groundshaker - Flee'),
(452501, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Earthbreaker - Flee');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(444001, 4440, 0, 2, 0, 100, 4, 15, 0, 0, 0, 444001, 0, 0, 'Razorfen Totemic - Flee at 15% HP'),
(451501, 4515, 0, 2, 0, 100, 4, 15, 0, 0, 0, 451501, 0, 0, 'Death\'s Head Acolyte - Flee at 15% HP'),
(451601, 4516, 0, 2, 0, 100, 4, 15, 0, 0, 0, 451601, 0, 0, 'Death\'s Head Adept - Flee at 15% HP'),
(451801, 4518, 0, 2, 0, 100, 4, 15, 0, 0, 0, 451801, 0, 0, 'Death\'s Head Sage - Flee at 15% HP'),
(451901, 4519, 0, 2, 0, 100, 4, 15, 0, 0, 0, 451901, 0, 0, 'Death\'s Head Seer - Flee at 15% HP'),
(452301, 4523, 0, 2, 0, 100, 4, 15, 0, 0, 0, 452301, 0, 0, 'Razorfen Groundshaker - Flee at 15% HP'),
(452501, 4525, 0, 2, 0, 100, 4, 15, 0, 0, 0, 452501, 0, 0, 'Razorfen Earthbreaker - Flee at 15% HP');

UPDATE `creature_template` SET `spell_list_id`=45230 WHERE `entry`=4523;
UPDATE `creature_template` SET `spell_list_id`=45250 WHERE `entry`=4525;

-- --------------------------------------------------------------------------------------------------
-- Trash: Razorfen Beast Trainer (4531), Razorfen Beastmaster (4532), Tamed Battleboar (4535)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=45320;
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (4531, 4532, 4535);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 453101 AND 453199;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 453201 AND 453299;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 453501 AND 453599;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(45310, 'Razorfen Kraul - Razorfen Beast Trainer',
    6984, 100, 1, 0, 0, 0, 5, 16, 6, 14, 0,  -- Frost Shot
    6660, 100, 1, 0, 0, 8, 0, 0, 2, 4, 0),  -- Shoot
(45320, 'Razorfen Kraul - Razorfen Beastmaster',
    8275, 100, 1, 0, 0, 32, 7, 20, 12, 18, 0,  -- Poisoned Shot
    6660, 100, 1, 0, 0, 8, 0, 0, 2, 4, 0); -- Shoot

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(453101, 0, 0, 15, 8274, 7, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Beast Trainer - Cast Spell Summon Tamed Battleboar'),
(453102, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Beast Trainer - Flee'),
(453201, 0, 0, 15, 8276, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Beastmaster - Cast Spell Summon Tamed Hyena'),
(453202, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Razorfen Beastmaster - Flee'),
(453501, 0, 0, 15, 6268, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Tamed Battleboar - Cast Spell Rushing Charge');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(453101, 4531, 0, 11, 0, 100, 1, 0, 0, 0, 0, 453101, 0, 0, 'Razorfen Beast Trainer - Summon Tamed Battleboar on Spawn'),
(453102, 4531, 0, 2, 0, 100, 4, 15, 0, 0, 0, 453102, 0, 0, 'Razorfen Beast Trainer - Flee at 15% HP'),
(453201, 4532, 0, 1, 0, 100, 0, 1000, 1000, 0, 0, 453201, 0, 0, 'Razorfen Beastmaster - Summon Tamed Hyena on Spawn'),
(453202, 4532, 0, 2, 0, 100, 4, 15, 0, 0, 0, 453202, 0, 0, 'Razorfen Beastmaster - Flee at 15% HP'),
(453501, 4535, 0, 9, 0, 100, 13, 8, 60, 19000, 26000, 453501, 0, 0, 'Tamed Battleboar - Cast Rushing Charge');

UPDATE `creature_template` SET `spell_list_id`=45310 WHERE `entry`=4531;

-- --------------------------------------------------------------------------------------------------
-- Trash: Agam'ar (4511), Rotting Agam'ar (4512), Raging Agam'ar (4514), Greater Kraul Bat (4539), Blood of Agamaggan (4541)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_ai_events` WHERE `creature_id` IN (4511, 4512, 4514, 4539, 4541);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451101 AND 451199;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451201 AND 451299;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 451401 AND 451499;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 453901 AND 453999;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 454101 AND 454199;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(45390, 'Razorfen Kraul - Greater Kraul Bat',
    8281, 100, 4, 0, 0, 0, 5, 15, 12, 24, 0),  -- Sonic Burst
(45410, 'Razorfen Kraul - Blood of Agamaggan',
    8282, 100, 4, 0, 0, 32, 20, 35, 8, 15, 0); -- Curse of Blood

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(451101, 0, 0, 15, 6268, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Agam\'ar - Cast Spell Rushing Charge'),
(451201, 0, 0, 15, 8267, 7, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Rotting Agam\'ar - Cast Spell Cursed Blood'),
(451201, 0, 1, 15, 8268, 7, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Rotting Agam\'ar - Cast Spell Cursed Blood'),
(451401, 0, 0, 15, 8269, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Raging Agam\'ar - Cast Spell Enrage'),
(451401, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2125, 0, 0, 0, 0, 0, 0, 0, 0, 'Raging Agam\'ar - Say Text');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(451101, 4511, 0, 9, 0, 100, 13, 8, 60, 19000, 26000, 451101, 0, 0, 'Agam\'ar - Cast Rushing Charge'),
(451201, 4512, 0, 6, 0, 100, 0, 0, 0, 0, 0, 451201, 0, 0, 'Rotting Agam\'ar - Cast Cursed Blood on Death'),
(451401, 4514, 0, 2, 0, 100, 0, 30, 0, 0, 0, 451401, 0, 0, 'Raging Agam\'ar - Cast Enrage at 30% HP');

UPDATE `creature_template` SET `ai_name`='', `spell_list_id`=45390 WHERE `entry`=4539;
UPDATE `creature_template` SET `ai_name`='', `spell_list_id`=45410 WHERE `entry`=4541;

-- --------------------------------------------------------------------------------------------------
-- Trash: Razorfen Stalker (6035)
-- --------------------------------------------------------------------------------------------------

-- Sneak instead of Faded. The spawn auras would replace the template auras.
UPDATE `creature_template` SET `auras`='7939 22766' WHERE `entry`=6035;
DELETE FROM `creature_addon` WHERE `guid` IN (87421, 87488);

-- --------------------------------------------------------------------------------------------------
-- Willix the Importer (4508)
-- --------------------------------------------------------------------------------------------------

UPDATE `creature_template` SET `npc_flags`=2, `ai_name`='EventAI', `script_name`='' WHERE `entry`=4508;
UPDATE `quest_template` SET `StartScript`=1144 WHERE `entry`=1144;

-- He stays at the end of the way as a quest giver, the escort only starts at his spawn point
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(534, 54, 2194, 1792, 66, 20, 0);

-- The escort goes on without players and fails only with his death (spawn flag 1 = active object)
UPDATE `creature` SET `spawn_flags`=1 WHERE `guid`=87445;

-- Source of the map event is the player, target is Willix
INSERT INTO `quest_start_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(1144, 0, 0, 61, 1144, 3600, 0, 0, 0, 0, 0, 9, 0, 114401, 121, 114402, 0, 0, 0, 0, 534, 'Willix the Importer - Start Scripted Map Event'),
(1144, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(1144, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1482, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(1144, 0, 3, 22, 250, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Set Faction Escortee'),
(1144, 0, 4, 4, 147, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Remove Quest Giver Flag'),
(1144, 0, 5, 44, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Set Phase 1'),
(1144, 0, 6, 60, 2, 0, 4000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Start Waypoints');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(114401, 0, 0, 7, 1144, 100, 1, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Complete Quest'),
(114402, 0, 0, 70, 1144, 0, 0, 0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Fail Quest'),
(114402, 0, 1, 44, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Set Phase 0'),
(114402, 0, 2, 18, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1000, 'Willix the Importer - Despawn');

-- The end is a second point at the same place, a fight pauses the wait before it
DELETE FROM `script_waypoint` WHERE `entry`=4508;
INSERT INTO `creature_movement_template` (`entry`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(4508, 1, 2185, 1835, 59.9, 100, 3600, 0, 450801, 0),
(4508, 2, 2161.8, 1855.3, 56.9, 100, 0, 0, 0, 0),
(4508, 3, 2157.4, 1854.9, 55.6, 100, 0, 0, 0, 0),
(4508, 4, 2153.5, 1852.7, 53.4, 100, 0, 0, 0, 0),
(4508, 5, 2148.1, 1849.2, 50.6, 100, 0, 0, 0, 0),
(4508, 6, 2137.2, 1840.3, 47.9, 100, 0, 0, 0, 0),
(4508, 7, 2135.9, 1832.3, 46.6, 100, 0, 0, 0, 0),
(4508, 8, 2134.4, 1814.6, 46.8, 100, 0, 0, 0, 0),
(4508, 9, 2127.1, 1805, 46.8, 100, 0, 0, 0, 0),
(4508, 10, 2120.2, 1798.8, 47.3, 100, 0, 0, 0, 0),
(4508, 11, 2113.6, 1795.8, 47.8, 100, 0, 0, 450811, 0),
(4508, 12, 2089.8, 1786.4, 52.5, 100, 0, 0, 0, 0),
(4508, 13, 2077.8, 1783.4, 55.3, 100, 0, 0, 0, 0),
(4508, 14, 2066.2, 1772.9, 57.3, 100, 0, 0, 0, 0),
(4508, 15, 2052.2, 1770.2, 58.8, 100, 0, 0, 0, 0),
(4508, 16, 2042.8, 1766.3, 60, 100, 0, 0, 450816, 0),
(4508, 17, 2037, 1758.8, 60.5, 100, 0, 0, 0, 0),
(4508, 18, 2035.2, 1753.3, 60.5, 100, 0, 0, 0, 0),
(4508, 19, 2033.9, 1745.2, 60.5, 100, 0, 0, 0, 0),
(4508, 20, 2034.8, 1727, 60.6, 100, 0, 0, 0, 0),
(4508, 21, 2039.4, 1716.8, 60, 100, 0, 0, 0, 0),
(4508, 22, 2051.8, 1704.4, 59, 100, 0, 0, 0, 0),
(4508, 23, 2060.4, 1701.6, 58.5, 100, 0, 0, 0, 0),
(4508, 24, 2071.6, 1701.4, 57.2, 100, 0, 0, 0, 0),
(4508, 25, 2080.5, 1703.4, 56.7, 100, 0, 0, 0, 0),
(4508, 26, 2090, 1706.8, 56.5, 100, 0, 0, 0, 0),
(4508, 27, 2100.2, 1715.9, 54.6, 100, 0, 0, 450827, 0),
(4508, 28, 2105.4, 1723.1, 54.6, 100, 0, 0, 0, 0),
(4508, 29, 2121.4, 1732.7, 52.9, 100, 0, 0, 0, 0),
(4508, 30, 2130, 1734.7, 52.1, 100, 0, 0, 0, 0),
(4508, 31, 2137.7, 1734.5, 51.9, 100, 0, 0, 0, 0),
(4508, 32, 2147.2, 1730.3, 51.7, 100, 0, 0, 0, 0),
(4508, 33, 2156.2, 1723.3, 52.1, 100, 0, 0, 0, 0),
(4508, 34, 2161, 1715.6, 53.1, 100, 0, 0, 0, 0),
(4508, 35, 2163.3, 1706.9, 54.4, 100, 0, 0, 0, 0),
(4508, 36, 2163.7, 1696.6, 55.5, 100, 0, 0, 0, 0),
(4508, 37, 2160.5, 1691, 56.8, 100, 0, 0, 0, 0),
(4508, 38, 2149.8, 1680.1, 58.1, 100, 0, 0, 0, 0),
(4508, 39, 2135.9, 1673.4, 58.4, 100, 0, 0, 0, 0),
(4508, 40, 2112.2, 1670.4, 59.2, 100, 0, 0, 0, 0),
(4508, 41, 2088.3, 1673.1, 61.2, 100, 0, 0, 0, 0),
(4508, 42, 2074.7, 1665, 61.2, 100, 0, 0, 0, 0),
(4508, 43, 2068.1, 1658, 61.2, 100, 0, 0, 0, 0),
(4508, 44, 2063.3, 1642.9, 62.1, 100, 0, 0, 0, 0),
(4508, 45, 2064.3, 1631.4, 64.5, 100, 0, 0, 0, 0),
(4508, 46, 2066.1, 1626.5, 64.5, 100, 0, 0, 0, 0),
(4508, 47, 2064.2, 1609.5, 62.4, 100, 0, 0, 450847, 0),
(4508, 48, 2061.8, 1598.7, 62.5, 100, 0, 0, 0, 0),
(4508, 49, 2061.2, 1575.2, 65.1, 100, 0, 0, 0, 0),
(4508, 50, 2057.5, 1555.9, 69.8, 100, 0, 0, 0, 0),
(4508, 51, 2051, 1547, 74, 100, 0, 0, 0, 0),
(4508, 52, 2046.2, 1544.6, 75.9, 100, 0, 0, 0, 0),
(4508, 53, 2034.8, 1543.5, 79.5, 100, 0, 0, 0, 0),
(4508, 54, 2027.7, 1538.7, 80.9, 100, 0, 0, 450854, 0),
(4508, 55, 2023.8, 1533.2, 80.3, 100, 0, 0, 0, 0),
(4508, 56, 2016.1, 1548.3, 81, 100, 0, 0, 0, 0),
(4508, 57, 2006.2, 1559.5, 81.1, 100, 0, 0, 0, 0),
(4508, 58, 2002.9, 1577.6, 81.5, 100, 0, 0, 0, 0),
(4508, 59, 1999.6, 1588.7, 80.6, 100, 0, 0, 0, 0),
(4508, 60, 1993.3, 1598.8, 79.5, 100, 0, 0, 0, 0),
(4508, 61, 1988, 1600.7, 79.7, 100, 0, 0, 0, 0),
(4508, 62, 1978.9, 1600.8, 79.9, 100, 0, 0, 0, 0),
(4508, 63, 1958.8, 1598.1, 81.4, 100, 0, 0, 0, 0),
(4508, 64, 1955, 1594, 82.1, 100, 0, 0, 0, 0),
(4508, 65, 1950.7, 1578.7, 81, 100, 20700, 0, 450865, 0),
(4508, 66, 1950.7, 1578.7, 81, 100, 0, 0, 450866, 0);

INSERT INTO `creature_movement_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(450801, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1483, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450811, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450811, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1484, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450816, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450816, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1485, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450827, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450827, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1486, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450827, 0, 2, 10, 4514, 25000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 2145.797, 1726.59, 51.938, 0, 0, 'Willix the Importer - Summon Creature Raging Agam\'ar'),
(450827, 0, 3, 10, 4514, 25000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 2148.466, 1732.581, 51.897, 3.2289, 0, 'Willix the Importer - Summon Creature Raging Agam\'ar'),
(450847, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450847, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1487, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450854, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450854, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1488, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450865, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450865, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1490, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450865, 0, 2, 10, 4514, 25000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 1967.095, 1598.44, 81.056, 0, 0, 'Willix the Importer - Summon Creature Raging Agam\'ar'),
(450865, 0, 3, 10, 4514, 25000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 1969.724, 1601.239, 80.432, 3.2987, 0, 'Willix the Importer - Summon Creature Raging Agam\'ar'),
(450866, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Emote Talk'),
(450866, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1493, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Say Text'),
(450866, 0, 2, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Clear Faction'),
(450866, 0, 3, 4, 147, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Add Quest Giver Flag'),
(450866, 0, 4, 44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Set Phase 0'),
(450866, 0, 5, 62, 1144, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - End Scripted Map Event');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(450801, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1546, 1544, 1545, 1547, 0, 0, 0, 0, 0, 'Willix the Importer - Say Random Text'),
(450802, 0, 0, 72, 0, 0, 0, 0, 1144, 0, 22, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Assist Escorting Player'),
(450802, 0, 1, 72, 0, 0, 0, 0, 40, 0, 25, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Assist Nearest Player'),
(450804, 0, 0, 34, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Willix the Importer - Reset Home Position');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(450801, 4508, 0, 4, 0, 90, 0, 0, 0, 0, 0, 450801, 0, 0, 'Willix the Importer - Say on Aggro'),
(450802, 4508, 0, 1, 1, 100, 1, 1000, 1000, 1000, 1000, 450802, 0, 0, 'Willix the Importer - Assist Players out of Combat (Phase 1)'),
(450803, 4508, 0, 0, 1, 100, 1, 3000, 3000, 3000, 3000, 450802, 0, 0, 'Willix the Importer - Assist Players in Combat (Phase 1)'),
(450804, 4508, 0, 6, 0, 100, 0, 0, 0, 0, 0, 450804, 0, 0, 'Willix the Importer - Reset Home Position on Death');

-- --------------------------------------------------------------------------------------------------
-- Gameobject: Blueleaf Tuber (20920)
-- --------------------------------------------------------------------------------------------------

-- The spawns only mark the places where the Snufflenose Gopher digs, one row per place
DELETE FROM `gameobject` WHERE `guid` IN (10421, 10423, 10426, 10427, 55039, 55040, 55041, 55042, 55043, 55044, 55045, 55046, 55047, 55050, 55052, 55053, 55054, 55055, 55056, 55057, 55058, 55059, 55060, 55061, 55063, 55064, 55065, 55066, 55067, 55068, 55069, 55071, 55072);

-- --------------------------------------------------------------------------------------------------
-- Instance: Spawns
-- --------------------------------------------------------------------------------------------------

-- Points on the way of a patrol, nobody stands there
DELETE FROM `creature` WHERE `guid` IN (87317, 87335);

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`) VALUES
(86901, 4623, 0, 0, 47, 2142.8, 1626.55, 81.6695, 2.04204, 7200, 7200, 0, 100, 0, 2), -- patrol leader
(86902, 4623, 0, 0, 47, 2145.39, 1626.96, 81.6809, 1.88496, 7200, 7200, 0, 100, 0, 0), -- patrol member
(86903, 4541, 4514, 0, 47, 2164.32, 1691.3, 56.8416, 2.93215, 7200, 7200, 0, 100, 0, 2),
(86904, 4440, 4515, 4523, 47, 2191.84, 1498.61, 73.4284, 2.04204, 7200, 7200, 0, 100, 100, 0),
(86905, 4520, 4530, 0, 47, 2011.1, 1517.34, 79.67, 0.626741, 7200, 7200, 3, 100, 100, 1),
(86906, 4520, 4530, 0, 47, 2015.55, 1537.19, 80.89, 1.04361, 7200, 7200, 3, 100, 100, 1),
(86907, 4442, 0, 0, 47, 2080.12, 1568.31, 81.85, 0, 7200, 7200, 3, 100, 0, 1);

-- Moved spawns
UPDATE `creature` SET `position_x`=2030.6, `position_y`=1498.11, `position_z`=72.9933, `orientation`=2.33874 WHERE `guid`=87351;
UPDATE `creature` SET `position_x`=2194.38, `position_y`=1791.69, `position_z`=65.573, `orientation`=2.1118 WHERE `guid`=87445; -- Willix the Importer
UPDATE `creature` SET `position_x`=2152.54, `position_y`=1722.03, `position_z`=52.0952, `orientation`=4.2182, `wander_distance`=8 WHERE `guid`=87415;
UPDATE `creature` SET `position_x`=2105.48, `position_y`=1981.52, `position_z`=64.87, `orientation`=0, `wander_distance`=8 WHERE `guid`=87469;
UPDATE `creature` SET `position_x`=2156.5, `position_y`=1503.5, `position_z`=67.5, `wander_distance`=3, `movement_type`=1 WHERE `guid`=87363;
UPDATE `creature` SET `position_x`=2115.78, `position_y`=1438.41, `position_z`=63.89, `wander_distance`=3, `movement_type`=1 WHERE `guid`=87396;
UPDATE `creature` SET `position_x`=2034, `position_y`=1726, `position_z`=60.5, `wander_distance`=8, `movement_type`=1 WHERE `guid`=87429;
UPDATE `creature` SET `position_x`=2176, `position_y`=1846, `position_z`=58.3, `wander_distance`=7, `movement_type`=1 WHERE `guid`=87446;
UPDATE `creature` SET `wander_distance`=8, `movement_type`=1 WHERE `guid`=87435;
UPDATE `creature` SET `wander_distance`=2, `movement_type`=1 WHERE `guid`=87291;

-- Wander distance: boars and bats, priests and wardens of the spirit hall, casters
UPDATE `creature` SET `wander_distance`=8 WHERE `guid` IN (87304, 87314, 87320, 87413, 87423, 87425, 87441, 87444, 87459, 87460, 87462, 87463, 87464, 87467, 87470, 87471, 87472, 87474, 87475, 87476, 87477, 87483, 87484);
UPDATE `creature` SET `wander_distance`=6 WHERE `guid` IN (87449, 87450, 87451, 87457);
UPDATE `creature` SET `wander_distance`=3 WHERE `guid` IN (87325, 87333, 87336, 87342, 87347, 87378, 87381, 87389, 87466);
UPDATE `creature` SET `wander_distance`=3, `movement_type`=1 WHERE `guid` IN (87290, 87293, 87301, 87332, 87334, 87337, 87338, 87340, 87359, 87364, 87365, 87382, 87385, 87399, 87402, 87404, 87407, 87408);
UPDATE `creature` SET `wander_distance`=4, `movement_type`=1 WHERE `guid` IN (87353, 87384, 87403, 87458);

-- These stand still
UPDATE `creature` SET `wander_distance`=0, `movement_type`=0 WHERE `guid` IN (87306, 87310, 87313, 87318, 87323, 87324, 87326, 87390, 87391, 87417, 87420, 87422, 87427, 87428, 87438, 87439, 87440);

-- Faster respawn than the rest of the instance
UPDATE `creature` SET `spawntimesecsmin`=1800, `spawntimesecsmax`=1800 WHERE `guid` IN (87289, 87353, 87377);

-- --------------------------------------------------------------------------------------------------
-- Instance: Random entries per spawn
-- --------------------------------------------------------------------------------------------------

UPDATE `creature` SET `id`=4435, `id2`=0, `id3`=0, `id4`=0, `id5`=0 WHERE `guid`=87291;
UPDATE `creature` SET `id`=4435, `id2`=4436, `id3`=0, `id4`=0, `id5`=0 WHERE `guid`=87292;
UPDATE `creature` SET `id`=4435, `id2`=4436, `id3`=4520, `id4`=0, `id5`=0, `mana_percent`=100 WHERE `guid` IN (87288, 87302, 87305);
UPDATE `creature` SET `id`=4435, `id2`=4436, `id3`=4520, `id4`=4530, `id5`=0, `mana_percent`=100 WHERE `guid`=87306;
UPDATE `creature` SET `id`=4435, `id2`=4436, `id3`=4530, `id4`=0, `id5`=0 WHERE `guid`=87296;
UPDATE `creature` SET `id`=4436, `id2`=4442 WHERE `guid`=87334;
UPDATE `creature` SET `id`=4436, `id2`=4442, `id3`=4516, `mana_percent`=100 WHERE `guid`=87345;
UPDATE `creature` SET `id`=4436, `id2`=4442, `id3`=4516, `id4`=4519, `mana_percent`=100 WHERE `guid` IN (87316, 87323);
UPDATE `creature` SET `id`=4436, `id2`=4516, `id3`=4519, `mana_percent`=100 WHERE `guid`=87344;
UPDATE `creature` SET `id`=4437, `id2`=4517, `mana_percent`=100 WHERE `guid` IN (87446, 87448, 87449, 87450, 87451, 87456, 87457);
UPDATE `creature` SET `id`=4440, `id2`=4515, `id3`=4522, `id4`=4523, `mana_percent`=100 WHERE `guid` IN (87399, 87402, 87403);
UPDATE `creature` SET `id`=4440, `id2`=4515, `id3`=4523, `mana_percent`=100 WHERE `guid` IN (87352, 87353);
UPDATE `creature` SET `id`=4440, `id2`=4518, `id3`=4525, `mana_percent`=100 WHERE `guid` IN (87332, 87389, 87466);
UPDATE `creature` SET `id`=4440, `id2`=4518, `id3`=4525, `id4`=4531, `mana_percent`=100 WHERE `guid` IN (87330, 87331);
UPDATE `creature` SET `id`=4440, `id2`=4518, `id3`=4525, `id4`=4532, `mana_percent`=100 WHERE `guid` IN (87337, 87340, 87378, 87381, 87382, 87384, 87385);
UPDATE `creature` SET `id`=4440, `id2`=4518, `id3`=4532, `mana_percent`=100 WHERE `guid`=87338;
UPDATE `creature` SET `id`=4442, `id2`=4515, `id3`=4520, `id4`=4522, `id5`=4523, `mana_percent`=100 WHERE `guid`=87354;
UPDATE `creature` SET `id`=4442, `id2`=4515, `id3`=4520, `id4`=4523, `mana_percent`=100 WHERE `guid`=87355;
UPDATE `creature` SET `id`=4442, `id2`=4515, `id3`=4522, `id4`=4523, `mana_percent`=100 WHERE `guid`=87404;
UPDATE `creature` SET `id`=4442, `id2`=4515, `id3`=4523, `mana_percent`=100 WHERE `guid`=87380;
UPDATE `creature` SET `id`=4442, `id2`=4516, `id3`=4519, `mana_percent`=100 WHERE `guid`=87326;
UPDATE `creature` SET `id`=4442, `id2`=4516, `id3`=4523, `id4`=4532, `mana_percent`=100 WHERE `guid` IN (87359, 87363, 87365, 87370, 87372, 87375, 87395, 87396);
UPDATE `creature` SET `id`=4511, `id2`=4514 WHERE `guid` IN (87304, 87310, 87313, 87314, 87318, 87320, 87324, 87390, 87391, 87413, 87415, 87417, 87420, 87422, 87423, 87425, 87427, 87428, 87429, 87438, 87439, 87440, 87441, 87444);
UPDATE `creature` SET `id`=4511, `id2`=4514, `id3`=4541 WHERE `guid` IN (87315, 87319, 87322, 87424, 87426, 87432, 87437);
UPDATE `creature` SET `id`=4511, `id2`=4541 WHERE `guid`=87321;
UPDATE `creature` SET `id`=4512, `id2`=4514 WHERE `guid`=87392;
UPDATE `creature` SET `id`=4514, `id2`=4541 WHERE `guid`=87435;
UPDATE `creature` SET `id`=4515, `id2`=4520, `id3`=4522, `mana_percent`=100 WHERE `guid`=87379;
UPDATE `creature` SET `id`=4515, `id2`=4520, `id3`=4522, `id4`=4523, `id5`=4525, `mana_percent`=100 WHERE `guid` IN (87364, 87408);
UPDATE `creature` SET `id`=4515, `id2`=4520, `id3`=4522, `id4`=4523, `id5`=6035, `mana_percent`=100 WHERE `guid`=87407;
UPDATE `creature` SET `id`=4515, `id2`=4520, `id3`=4522, `id4`=6035, `mana_percent`=100 WHERE `guid`=87360;
UPDATE `creature` SET `id`=4516, `id2`=4519, `mana_percent`=100 WHERE `guid` IN (87325, 87333, 87336, 87342, 87343, 87347);
UPDATE `creature` SET `id`=4516, `id2`=4523, `id3`=4532, `mana_percent`=100 WHERE `guid`=87373;
UPDATE `creature` SET `id`=4518, `id2`=4525, `mana_percent`=100 WHERE `guid`=87458;
UPDATE `creature` SET `id`=4518, `id2`=4525, `id3`=4531, `mana_percent`=100 WHERE `guid`=87414;
UPDATE `creature` SET `id`=4518, `id2`=4525, `id3`=4531, `id4`=6035, `mana_percent`=100 WHERE `guid` IN (87328, 87329);
UPDATE `creature` SET `id`=4520, `id2`=4530, `mana_percent`=100 WHERE `guid` IN (87301, 87307);
UPDATE `creature` SET `id`=4525, `id2`=4531, `id3`=4623, `id4`=6035, `mana_percent`=100 WHERE `guid`=87465;
UPDATE `creature` SET `id`=4525, `id2`=4531, `id3`=6035, `mana_percent`=100 WHERE `guid`=87421;
UPDATE `creature` SET `id`=4531, `id2`=4623, `id3`=6035 WHERE `guid` IN (87488, 87489);
UPDATE `creature` SET `id`=4538, `id2`=4539 WHERE `guid` IN (87459, 87460, 87461, 87462, 87463, 87464, 87467, 87468, 87469, 87470, 87471, 87472, 87473, 87474, 87475, 87476, 87477, 87483, 87484);

-- --------------------------------------------------------------------------------------------------
-- Instance: Patrols and linked groups
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_movement` WHERE `id` IN (87289, 87291, 87292, 87315, 87321, 87354, 87363, 87377, 87396, 87429, 87435, 87446);

-- Two Razorfen Defenders walk side by side, 87289 leads
UPDATE `creature` SET `id`=4442, `position_x`=2166.52, `position_y`=1511.24, `position_z`=67.7088, `orientation`=3.71694, `mana_percent`=0, `movement_type`=2 WHERE `guid`=87289;
UPDATE `creature` SET `id`=4442, `position_x`=2168.16, `position_y`=1508.72, `position_z`=67.7088, `orientation`=3.71694, `movement_type`=0 WHERE `guid`=87377;

UPDATE `creature` SET `position_x`=2004.84, `position_y`=1525.42, `position_z`=80.5085, `orientation`=4.31675 WHERE `guid`=87292;
UPDATE `creature` SET `position_x`=2090.53, `position_y`=1707.35, `position_z`=56.4057, `orientation`=4.32145, `wander_distance`=0, `movement_type`=2 WHERE `guid`=87322;
UPDATE `creature` SET `position_x`=2096.03, `position_y`=1786.56, `position_z`=51.2781, `orientation`=3.84249, `wander_distance`=0, `movement_type`=2 WHERE `guid`=87424;
UPDATE `creature` SET `position_x`=2082.2, `position_y`=1910.9, `position_z`=69.7, `wander_distance`=0, `movement_type`=2 WHERE `guid`=87461;
UPDATE `creature` SET `wander_distance`=0, `movement_type`=2 WHERE `guid` IN (87344, 87355, 87473);

INSERT INTO `creature_groups` (`leader_guid`, `member_guid`, `dist`, `angle`, `flags`) VALUES
-- Patrols: formation, aggro together
(87289, 87289, 0, 0, 11),
(87289, 87377, 3, 1.571, 11), -- also respawn together
(86901, 86901, 0, 0, 3),
(86901, 86902, 3, 4.712, 3),
-- Too far apart for the assist call: aggro together
(87331, 87331, 0, 0, 2),
(87331, 87421, 0, 0, 2),
(87362, 87362, 0, 0, 2),
(87362, 87374, 0, 0, 2),
(87399, 87399, 0, 0, 2),
(87399, 87403, 0, 0, 2),
(87452, 87452, 0, 0, 2),
(87452, 87453, 0, 0, 2);

INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
-- Razorfen Defender patrol
(87289, 1, 2166.52, 1511.24, 67.7088, 100, 0, 0, 0, 0),
(87289, 2, 2160.33, 1507.23, 66.9995, 100, 0, 0, 0, 0),
(87289, 3, 2155.94, 1501.96, 67.4726, 100, 0, 0, 0, 0),
(87289, 4, 2154.81, 1492.64, 67.9119, 100, 0, 0, 0, 0),
(87289, 5, 2154.53, 1479.95, 67.0868, 100, 0, 0, 0, 0),
(87289, 6, 2151.63, 1474.45, 67.1777, 100, 0, 0, 0, 0),
(87289, 7, 2146.36, 1470.75, 67.2972, 100, 0, 0, 0, 0),
(87289, 8, 2134.56, 1465.57, 66.4809, 100, 0, 0, 0, 0),
(87289, 9, 2130.07, 1460.31, 66.2888, 100, 0, 0, 0, 0),
(87289, 10, 2125.15, 1451.69, 65.5877, 100, 0, 0, 0, 0),
(87289, 11, 2119.95, 1441.97, 64.5566, 100, 0, 0, 0, 0),
(87289, 12, 2111.36, 1435.49, 63.2332, 100, 0, 0, 0, 0),
(87289, 13, 2100.12, 1435.36, 63.5885, 100, 0, 0, 0, 0),
(87289, 14, 2081.87, 1437.25, 66.9046, 100, 0, 0, 0, 0),
(87289, 15, 2074.07, 1445.01, 66.9744, 100, 0, 0, 0, 0),
(87289, 16, 2066.74, 1453.59, 67.5133, 100, 0, 0, 0, 0),
(87289, 17, 2046.47, 1467.56, 67.375, 100, 0, 0, 0, 0),
(87289, 18, 2033.63, 1479.22, 68.079, 100, 0, 0, 0, 0),
(87289, 19, 2025.83, 1490.15, 71.2873, 100, 0, 0, 0, 0),
(87289, 20, 2033.63, 1479.22, 68.079, 100, 0, 0, 0, 0),
(87289, 21, 2046.47, 1467.56, 67.375, 100, 0, 0, 0, 0),
(87289, 22, 2066.74, 1453.59, 67.5133, 100, 0, 0, 0, 0),
(87289, 23, 2074.07, 1445.01, 66.9744, 100, 0, 0, 0, 0),
(87289, 24, 2081.87, 1437.25, 66.9046, 100, 0, 0, 0, 0),
(87289, 25, 2100.12, 1435.36, 63.5885, 100, 0, 0, 0, 0),
(87289, 26, 2111.36, 1435.49, 63.2332, 100, 0, 0, 0, 0),
(87289, 27, 2119.95, 1441.97, 64.5566, 100, 0, 0, 0, 0),
(87289, 28, 2125.15, 1451.69, 65.5877, 100, 0, 0, 0, 0),
(87289, 29, 2130.07, 1460.31, 66.2888, 100, 0, 0, 0, 0),
(87289, 30, 2134.56, 1465.57, 66.4809, 100, 0, 0, 0, 0),
(87289, 31, 2146.36, 1470.75, 67.2972, 100, 0, 0, 0, 0),
(87289, 32, 2151.63, 1474.45, 67.1777, 100, 0, 0, 0, 0),
(87289, 33, 2154.53, 1479.95, 67.0868, 100, 0, 0, 0, 0),
(87289, 34, 2154.81, 1492.64, 67.9119, 100, 0, 0, 0, 0),
(87289, 35, 2155.94, 1501.96, 67.4726, 100, 0, 0, 0, 0),
(87289, 36, 2160.33, 1507.23, 66.9995, 100, 0, 0, 0, 0),
-- Quilguard Champion patrol
(86901, 1, 2143.31, 1628.37, 81.6046, 100, 0, 0, 0, 0),
(86901, 2, 2140.3, 1634.16, 81.8841, 100, 0, 0, 0, 0),
(86901, 3, 2134.96, 1642.65, 82.2487, 100, 0, 0, 0, 0),
(86901, 4, 2132.03, 1646.7, 82.2399, 100, 0, 0, 0, 0),
(86901, 5, 2130.66, 1651.31, 82.1077, 100, 0, 0, 0, 0),
(86901, 6, 2129.97, 1657.91, 82.042, 100, 0, 0, 0, 0),
(86901, 7, 2129.47, 1664.57, 82.6607, 100, 0, 0, 0, 0),
(86901, 8, 2128.15, 1671.86, 82.1605, 100, 0, 0, 0, 0),
(86901, 9, 2127.14, 1678.34, 82.5769, 100, 0, 0, 0, 0),
(86901, 10, 2125.83, 1687.06, 81.5164, 100, 0, 0, 0, 0),
(86901, 11, 2123.74, 1693.42, 80.3972, 100, 0, 0, 0, 0),
(86901, 12, 2120.17, 1700.86, 79.9104, 100, 0, 0, 0, 0),
(86901, 13, 2117.05, 1706.28, 80.6526, 100, 0, 0, 0, 0),
(86901, 14, 2120.17, 1700.86, 79.9104, 100, 0, 0, 0, 0),
(86901, 15, 2123.74, 1693.42, 80.3972, 100, 0, 0, 0, 0),
(86901, 16, 2125.83, 1687.06, 81.5164, 100, 0, 0, 0, 0),
(86901, 17, 2127.14, 1678.34, 82.5769, 100, 0, 0, 0, 0),
(86901, 18, 2128.15, 1671.86, 82.1605, 100, 0, 0, 0, 0),
(86901, 19, 2129.47, 1664.57, 82.6607, 100, 0, 0, 0, 0),
(86901, 20, 2129.97, 1657.91, 82.042, 100, 0, 0, 0, 0),
(86901, 21, 2130.66, 1651.31, 82.1077, 100, 0, 0, 0, 0),
(86901, 22, 2132.03, 1646.7, 82.2399, 100, 0, 0, 0, 0),
(86901, 23, 2134.96, 1642.65, 82.2487, 100, 0, 0, 0, 0),
(86901, 24, 2140.23, 1634.29, 81.9032, 100, 0, 0, 0, 0),
-- Single patrols, closed loops
(86903, 1, 2157.07, 1685.37, 57.9391, 100, 0, 0, 0, 0),
(86903, 2, 2154.69, 1677.31, 58.8758, 100, 0, 0, 0, 0),
(86903, 3, 2147.9, 1672.95, 59.1782, 100, 0, 0, 0, 0),
(86903, 4, 2140.7, 1675.78, 58.0706, 100, 0, 0, 0, 0),
(86903, 5, 2142.28, 1679.98, 58.2228, 100, 0, 0, 0, 0),
(86903, 6, 2144.17, 1684.41, 58.1804, 100, 0, 0, 0, 0),
(86903, 7, 2148.83, 1690.95, 57.9937, 100, 0, 0, 0, 0),
(86903, 8, 2154.6, 1696.04, 56.1163, 100, 0, 0, 0, 0),
(86903, 9, 2158.22, 1705.28, 54.6547, 100, 0, 0, 0, 0),
(86903, 10, 2160.25, 1714.09, 53.1757, 100, 0, 0, 0, 0),
(86903, 11, 2162.73, 1719.54, 52.758, 100, 0, 0, 0, 0),
(86903, 12, 2168.9, 1717.58, 53.7705, 100, 0, 0, 0, 0),
(86903, 13, 2172.59, 1711.47, 54.8476, 100, 0, 0, 0, 0),
(86903, 14, 2173.19, 1704.45, 55.482, 100, 0, 0, 0, 0),
(86903, 15, 2171.55, 1696.72, 56.4589, 100, 0, 0, 0, 0),
(86903, 16, 2164.32, 1691.3, 56.8416, 100, 0, 0, 0, 0),
(87292, 1, 2005.7, 1530, 80.8783, 100, 0, 0, 0, 0),
(87292, 2, 2007.37, 1538.39, 79.6594, 100, 0, 0, 0, 0),
(87292, 3, 2008.36, 1546.18, 78.6638, 100, 0, 0, 0, 0),
(87292, 4, 2007.06, 1551.88, 79.5741, 100, 0, 0, 0, 0),
(87292, 5, 2002.43, 1561.57, 81.5, 100, 0, 0, 0, 0),
(87292, 6, 2001.19, 1566.65, 82.2993, 100, 0, 0, 0, 0),
(87292, 7, 1998.85, 1575.45, 82.1721, 100, 0, 0, 0, 0),
(87292, 8, 1995.95, 1589.26, 80.1028, 100, 0, 0, 0, 0),
(87292, 9, 2001.68, 1587.13, 80.8711, 100, 0, 0, 0, 0),
(87292, 10, 1999.65, 1571.91, 82.2473, 100, 0, 0, 0, 0),
(87292, 11, 2001.58, 1567.51, 82.2695, 100, 0, 0, 0, 0),
(87292, 12, 2002.45, 1560.95, 81.4366, 100, 0, 0, 0, 0),
(87292, 13, 2004.99, 1553.85, 80.1568, 100, 0, 0, 0, 0),
(87292, 14, 2011.12, 1548.02, 79.3245, 100, 0, 0, 0, 0),
(87292, 15, 2017.96, 1542.42, 80.9518, 100, 0, 0, 0, 0),
(87292, 16, 2025.82, 1535.57, 80.5139, 100, 0, 0, 0, 0),
(87292, 17, 2029.19, 1532.68, 80.4359, 100, 0, 0, 0, 0),
(87292, 18, 2026.73, 1526.94, 80.0046, 100, 0, 0, 0, 0),
(87292, 19, 2024.97, 1520.72, 79.293, 100, 0, 0, 0, 0),
(87292, 20, 2019.76, 1516.57, 79.1564, 100, 0, 0, 0, 0),
(87292, 21, 2007.74, 1514.95, 79.5407, 100, 0, 0, 0, 0),
(87292, 22, 2005.34, 1521.37, 80.2472, 100, 0, 0, 0, 0),
(87292, 23, 2004.84, 1525.42, 80.5085, 100, 0, 0, 0, 0),
(87315, 1, 2066.6, 1614.5, 63.2, 100, 0, 0, 0, 0),
(87315, 2, 2066.8, 1624.4, 64.4, 100, 0, 0, 0, 0),
(87315, 3, 2064.4, 1630.7, 64.5, 100, 0, 0, 0, 0),
(87315, 4, 2064.2, 1641.8, 62.4, 100, 0, 0, 0, 0),
(87315, 5, 2066.2, 1652, 61.2, 100, 0, 0, 0, 0),
(87315, 6, 2070.5, 1659.5, 61.2, 100, 0, 0, 0, 0),
(87315, 7, 2079.6, 1665, 61.3, 100, 0, 0, 0, 0),
(87315, 8, 2080.5, 1671.1, 61.2, 100, 0, 0, 0, 0),
(87315, 9, 2071.9, 1666.7, 61, 100, 0, 0, 0, 0),
(87315, 10, 2064.9, 1659.6, 61.2, 100, 0, 0, 0, 0),
(87315, 11, 2061.8, 1651.7, 61.2, 100, 0, 0, 0, 0),
(87315, 12, 2061.1, 1642, 62.4, 100, 0, 0, 0, 0),
(87315, 13, 2063.1, 1633.1, 64.4, 100, 0, 0, 0, 0),
(87315, 14, 2065.7, 1626.1, 64.5, 100, 0, 0, 0, 0),
(87315, 15, 2062.6, 1608.3, 62.4, 100, 0, 0, 0, 0),
(87315, 16, 2058, 1600.8, 62.4, 100, 0, 0, 0, 0),
(87315, 17, 2057.5, 1593, 63, 100, 0, 0, 0, 0),
(87315, 18, 2057.7, 1583.7, 64, 100, 0, 0, 0, 0),
(87315, 19, 2046.5, 1576.1, 64.5, 100, 0, 0, 0, 0),
(87315, 20, 2044.1, 1567.5, 64.4, 100, 0, 0, 0, 0),
(87315, 21, 2050.9, 1564.1, 64.7, 100, 0, 0, 0, 0),
(87315, 22, 2052.1, 1572.7, 64.3, 100, 0, 0, 0, 0),
(87315, 23, 2057.9, 1578.5, 64.1, 100, 0, 0, 0, 0),
(87315, 24, 2058.9, 1590.1, 63.2, 100, 0, 0, 0, 0),
(87315, 25, 2061, 1599.2, 62.4, 100, 0, 0, 0, 0),
(87315, 26, 2066.1, 1608, 62.5, 100, 0, 0, 0, 0),
(87321, 1, 2066.2, 1657.1, 61.2, 100, 0, 0, 0, 0),
(87321, 2, 2070, 1661.3, 61.2, 100, 0, 0, 0, 0),
(87321, 3, 2075.9, 1666.2, 61.2, 100, 0, 0, 0, 0),
(87321, 4, 2083.1, 1670.9, 61.2, 100, 0, 0, 0, 0),
(87321, 5, 2090.2, 1672.8, 61.3, 100, 0, 0, 0, 0),
(87321, 6, 2111.1, 1671.2, 59.1, 100, 20000, 0, 0, 0),
(87321, 7, 2094.5, 1673.5, 60.7, 100, 0, 0, 0, 0),
(87321, 8, 2085.4, 1671.4, 61.2, 100, 0, 0, 0, 0),
(87321, 9, 2078.5, 1667.5, 61.2, 100, 0, 0, 0, 0),
(87321, 10, 2076.2, 1666.1, 61.2, 100, 0, 0, 0, 0),
(87321, 11, 2072, 1663.7, 61.2, 100, 0, 0, 0, 0),
(87321, 12, 2069, 1659.6, 61.2, 100, 0, 0, 0, 0),
(87321, 13, 2064.3, 1651.2, 61.2, 100, 25000, 0, 0, 0),
(87322, 1, 2098.02, 1714.23, 54.9254, 100, 0, 0, 0, 0),
(87322, 2, 2103.39, 1720.32, 54.515, 100, 0, 0, 0, 0),
(87322, 3, 2108.92, 1725.17, 54.0475, 100, 0, 0, 0, 0),
(87322, 4, 2118.58, 1730.14, 52.9061, 100, 0, 0, 0, 0),
(87322, 5, 2132.44, 1734.55, 51.8057, 100, 25000, 0, 0, 0),
(87322, 6, 2123.64, 1732.56, 52.3822, 100, 0, 0, 0, 0),
(87322, 7, 2117.9, 1729.93, 52.9194, 100, 0, 0, 0, 0),
(87322, 8, 2104.57, 1720.45, 54.4661, 100, 0, 0, 0, 0),
(87322, 9, 2094.94, 1711.39, 55.5493, 100, 0, 0, 0, 0),
(87322, 10, 2086.2, 1706.16, 56.2602, 100, 0, 0, 0, 0),
(87322, 11, 2079.8, 1703.92, 56.6985, 100, 0, 0, 0, 0),
(87322, 12, 2070.83, 1700.53, 57.3966, 100, 0, 0, 0, 0),
(87322, 13, 2061.66, 1701.94, 58.3197, 100, 0, 0, 0, 0),
(87322, 14, 2058.08, 1702.92, 58.6917, 100, 25000, 0, 0, 0),
(87322, 15, 2063.64, 1701.55, 58.1394, 100, 0, 0, 0, 0),
(87322, 16, 2070.14, 1701.08, 57.3001, 100, 0, 0, 0, 0),
(87322, 17, 2079.07, 1703.7, 56.8251, 100, 0, 0, 0, 0),
(87322, 18, 2090.53, 1707.35, 56.4057, 100, 0, 0, 0, 0),
(87344, 1, 2114, 1560.2, 81, 100, 0, 0, 0, 0),
(87344, 2, 2110.8, 1555.7, 81.3, 100, 0, 0, 0, 0),
(87344, 3, 2104.3, 1551.2, 81.6, 100, 0, 0, 0, 0),
(87344, 4, 2102.4, 1547.2, 81.4, 100, 0, 0, 0, 0),
(87344, 5, 2107.8, 1547.7, 81.6, 100, 0, 0, 0, 0),
(87344, 6, 2111.9, 1550.2, 81.6, 100, 0, 0, 0, 0),
(87344, 7, 2118.6, 1553.7, 81.2, 100, 0, 0, 0, 0),
(87344, 8, 2121.2, 1556.7, 80.7, 100, 0, 0, 0, 0),
(87344, 9, 2119.2, 1562.2, 80.2, 100, 0, 0, 0, 0),
(87344, 10, 2125.6, 1568.7, 80.4, 100, 0, 0, 0, 0),
(87344, 11, 2130, 1572.4, 81.5, 100, 0, 0, 0, 0),
(87344, 12, 2133.3, 1575.5, 81.5, 100, 0, 0, 0, 0),
(87344, 13, 2133.3, 1580.2, 81.8, 100, 0, 0, 0, 0),
(87344, 14, 2129.7, 1583.2, 81.6, 100, 0, 0, 0, 0),
(87344, 15, 2126.3, 1583.3, 81.7, 100, 0, 0, 0, 0),
(87344, 16, 2119.9, 1583.6, 81.9, 100, 0, 0, 0, 0),
(87344, 17, 2113.9, 1583.9, 81.6, 100, 0, 0, 0, 0),
(87344, 18, 2112.3, 1579.4, 81.2, 100, 0, 0, 0, 0),
(87344, 19, 2115.2, 1573.4, 80.9, 100, 0, 0, 0, 0),
(87344, 20, 2116.1, 1565.8, 80.7, 100, 0, 0, 0, 0),
(87354, 1, 2138.5, 1509.5, 72.6, 100, 0, 0, 0, 0),
(87354, 2, 2141.9, 1514.1, 72.5, 100, 0, 0, 0, 0),
(87354, 3, 2148.4, 1522.7, 72.6, 100, 0, 0, 0, 0),
(87354, 4, 2154.2, 1527.9, 72.9, 100, 0, 0, 0, 0),
(87354, 5, 2161, 1532.5, 72.2, 100, 0, 0, 0, 0),
(87354, 6, 2154.6, 1527.5, 72.9, 100, 0, 0, 0, 0),
(87354, 7, 2149.6, 1522.4, 72.6, 100, 0, 0, 0, 0),
(87354, 8, 2144.5, 1517.3, 72.5, 100, 0, 0, 0, 0),
(87354, 9, 2139, 1510.5, 72.5, 100, 0, 0, 0, 0),
(87354, 10, 2136.5, 1502.8, 72.9, 100, 0, 0, 0, 0),
(87354, 11, 2135.2, 1492.3, 73.1, 100, 0, 0, 0, 0),
(87354, 12, 2130.6, 1488.9, 73, 100, 0, 0, 0, 0),
(87354, 13, 2122, 1478.5, 73.1, 100, 0, 0, 0, 0),
(87354, 14, 2117.4, 1472.4, 73.1, 100, 0, 0, 0, 0),
(87354, 15, 2114.7, 1467.1, 73.2, 100, 0, 0, 0, 0),
(87354, 16, 2111.3, 1463.4, 73.2, 100, 0, 0, 0, 0),
(87354, 17, 2108.7, 1464, 73.2, 100, 0, 0, 0, 0),
(87354, 18, 2109.7, 1468.5, 73.2, 100, 0, 0, 0, 0),
(87354, 19, 2111.1, 1472.6, 73.3, 100, 0, 0, 0, 0),
(87354, 20, 2113.5, 1479.1, 72.9, 100, 0, 0, 0, 0),
(87354, 21, 2116.7, 1485, 72.9, 100, 0, 0, 0, 0),
(87354, 22, 2123, 1486.5, 73.1, 100, 0, 0, 0, 0),
(87354, 23, 2129.6, 1487.9, 73, 100, 0, 0, 0, 0),
(87354, 24, 2135.6, 1491, 73.1, 100, 0, 0, 0, 0),
(87354, 25, 2139.6, 1496.3, 73, 100, 0, 0, 0, 0),
(87354, 26, 2139.7, 1501.4, 72.8, 100, 0, 0, 0, 0),
(87355, 1, 2152.1, 1525.3, 72.9, 100, 0, 0, 0, 0),
(87355, 2, 2148.4, 1519.7, 72.6, 100, 0, 0, 0, 0),
(87355, 3, 2143.1, 1514.5, 72.5, 100, 0, 0, 0, 0),
(87355, 4, 2140.7, 1512.5, 72.5, 100, 0, 0, 0, 0),
(87355, 5, 2138.4, 1507.5, 72.6, 100, 0, 0, 0, 0),
(87355, 6, 2138.5, 1501.3, 72.9, 100, 0, 0, 0, 0),
(87355, 7, 2138.3, 1494.5, 73, 100, 0, 0, 0, 0),
(87355, 8, 2137.1, 1490.9, 73.1, 100, 0, 0, 0, 0),
(87355, 9, 2134.8, 1488.5, 72.9, 100, 0, 0, 0, 0),
(87355, 10, 2130, 1488.2, 73, 100, 0, 0, 0, 0),
(87355, 11, 2127.7, 1489.6, 73, 100, 0, 0, 0, 0),
(87355, 12, 2126.5, 1493.6, 73, 100, 0, 0, 0, 0),
(87355, 13, 2129.4, 1497.2, 73, 100, 0, 0, 0, 0),
(87355, 14, 2131.7, 1501.2, 73, 100, 0, 0, 0, 0),
(87355, 15, 2134.2, 1504.9, 72.9, 100, 0, 0, 0, 0),
(87355, 16, 2139.8, 1509.9, 72.5, 100, 0, 0, 0, 0),
(87355, 17, 2143.7, 1514.5, 72.5, 100, 0, 0, 0, 0),
(87355, 18, 2147.3, 1516.1, 72.6, 100, 0, 0, 0, 0),
(87355, 19, 2153.4, 1519.1, 72.8, 100, 0, 0, 0, 0),
(87355, 20, 2155.9, 1523, 72.8, 100, 0, 0, 0, 0),
(87355, 21, 2158.8, 1526.6, 72.4, 100, 0, 0, 0, 0),
(87355, 22, 2159.3, 1530.9, 72.3, 100, 0, 0, 0, 0),
(87355, 23, 2156.5, 1533, 72.8, 100, 0, 0, 0, 0),
(87424, 1, 2085.91, 1785.01, 53.3689, 100, 0, 0, 0, 0),
(87424, 2, 2079.12, 1781.52, 54.9678, 100, 0, 0, 0, 0),
(87424, 3, 2077.21, 1778.93, 55.2049, 100, 0, 0, 0, 0),
(87424, 4, 2081.74, 1784.08, 54.4181, 100, 0, 0, 0, 0),
(87424, 5, 2088.71, 1787.01, 52.7095, 100, 0, 0, 0, 0),
(87424, 6, 2099.21, 1787.75, 50.5005, 100, 0, 0, 0, 0),
(87424, 7, 2100.05, 1790.7, 50.1837, 100, 0, 0, 0, 0),
(87424, 8, 2097.27, 1793.82, 50.6878, 100, 0, 0, 0, 0),
(87424, 9, 2085.13, 1788.34, 53.7485, 100, 0, 0, 0, 0),
(87424, 10, 2080.08, 1784.59, 54.7744, 100, 0, 0, 0, 0),
(87424, 11, 2075.33, 1780.22, 55.5807, 100, 0, 0, 0, 0),
(87424, 12, 2080.79, 1785.14, 54.6242, 100, 0, 0, 0, 0),
(87424, 13, 2087.91, 1788.1, 52.9577, 100, 0, 0, 0, 0),
(87424, 14, 2095.27, 1790.43, 51.26, 100, 0, 0, 0, 0),
(87424, 15, 2086.22, 1786.11, 53.3272, 100, 0, 0, 0, 0),
(87424, 16, 2073.82, 1781.41, 55.8538, 100, 0, 0, 0, 0),
(87424, 17, 2081.04, 1787.84, 54.9016, 100, 0, 0, 0, 0),
(87424, 18, 2093.32, 1795.97, 51.7866, 100, 0, 0, 0, 0),
(87424, 19, 2099.93, 1798.82, 49.7535, 100, 0, 0, 0, 0),
(87424, 20, 2103.05, 1792.13, 49.4443, 100, 0, 0, 0, 0),
(87424, 21, 2104.79, 1787.91, 49.1726, 100, 0, 0, 0, 0),
(87424, 22, 2096.03, 1786.56, 51.2781, 100, 0, 0, 0, 0),
-- Kraul Bats on a flight path
(87461, 1, 2082.2, 1910.9, 69.7, 100, 0, 0, 0, 0),
(87461, 2, 2086.3, 1908.5, 70.3, 100, 0, 0, 0, 0),
(87461, 3, 2090.7, 1906.8, 71.2, 100, 0, 0, 0, 0),
(87461, 4, 2093.9, 1909.6, 70.1, 100, 0, 0, 0, 0),
(87461, 5, 2091.6, 1912.8, 67.8, 100, 0, 0, 0, 0),
(87461, 6, 2087, 1917, 65.7, 100, 0, 0, 0, 0),
(87461, 7, 2084.4, 1929.8, 65.7, 100, 0, 0, 0, 0),
(87461, 8, 2087.6, 1936.9, 65.3, 100, 0, 0, 0, 0),
(87461, 9, 2086.7, 1945.8, 64.1, 100, 0, 0, 0, 0),
(87461, 10, 2085, 1952, 63.8, 100, 0, 0, 0, 0),
(87461, 11, 2079.8, 1963.2, 63.7, 100, 0, 0, 0, 0),
(87461, 12, 2072.5, 1969.3, 63, 100, 0, 0, 0, 0),
(87461, 13, 2071.9, 1980.4, 63.1, 100, 0, 0, 0, 0),
(87461, 14, 2074.7, 1986.6, 62.9, 100, 0, 0, 0, 0),
(87461, 15, 2082.6, 1991, 63.7, 100, 0, 0, 0, 0),
(87461, 16, 2087.2, 1979.9, 64.6, 100, 0, 0, 0, 0),
(87461, 17, 2086.8, 1966.8, 65.3, 100, 0, 0, 0, 0),
(87461, 18, 2085.1, 1958, 64.7, 100, 0, 0, 0, 0),
(87461, 19, 2082.8, 1951.3, 63.4, 100, 0, 0, 0, 0),
(87461, 20, 2081.9, 1939.5, 65.8, 100, 0, 0, 0, 0),
(87461, 21, 2078.6, 1935.4, 66.2, 100, 0, 0, 0, 0),
(87461, 22, 2076.3, 1926.7, 66.3, 100, 0, 0, 0, 0),
(87461, 23, 2082.7, 1921.1, 65.5, 100, 0, 0, 0, 0),
(87461, 24, 2090.9, 1916, 66.9, 100, 0, 0, 0, 0),
(87473, 1, 2162.8, 1968.8, 59.9, 100, 0, 0, 0, 0),
(87473, 2, 2162.9, 1963.2, 58.7, 100, 0, 0, 0, 0),
(87473, 3, 2162, 1959, 58.5, 100, 0, 0, 0, 0),
(87473, 4, 2164.1, 1956.4, 58.2, 100, 0, 0, 0, 0),
(87473, 5, 2169.1, 1962.4, 57.5, 100, 0, 0, 0, 0),
(87473, 6, 2171.2, 1968.5, 56.4, 100, 0, 0, 0, 0),
(87473, 7, 2178, 1973.3, 56.5, 100, 0, 0, 0, 0),
(87473, 8, 2165.1, 1954.4, 58.1, 100, 0, 0, 0, 0),
(87473, 9, 2168.3, 1951.3, 58.9, 100, 0, 0, 0, 0),
(87473, 10, 2174.1, 1950.4, 60.1, 100, 0, 0, 0, 0),
(87473, 11, 2173.7, 1940.5, 60.8, 100, 0, 0, 0, 0),
(87473, 12, 2170.4, 1936.2, 63.1, 100, 0, 0, 0, 0),
(87473, 13, 2163.4, 1931.1, 65.4, 100, 0, 0, 0, 0),
(87473, 14, 2160.3, 1936.4, 64.8, 100, 0, 0, 0, 0),
(87473, 15, 2162.2, 1940.6, 63.1, 100, 0, 0, 0, 0),
(87473, 16, 2165.8, 1940.2, 62.2, 100, 0, 0, 0, 0),
(87473, 17, 2171.3, 1939.2, 61.4, 100, 0, 0, 0, 0),
(87473, 18, 2174.5, 1942, 60.5, 100, 0, 0, 0, 0),
(87473, 19, 2175.9, 1949.5, 60.4, 100, 0, 0, 0, 0),
(87473, 20, 2165.7, 1951.5, 58.5, 100, 0, 0, 0, 0),
(87473, 21, 2162.9, 1957.3, 58.3, 100, 0, 0, 0, 0),
(87473, 22, 2160.2, 1963.1, 58.9, 100, 0, 0, 0, 0),
(87473, 23, 2161.3, 1967.7, 59.7, 100, 0, 0, 0, 0),
(87473, 24, 2162.5, 1970.7, 60.4, 100, 0, 0, 0, 0),
(87473, 25, 2162.7, 1977.4, 61, 100, 0, 0, 0, 0),
(87473, 26, 2160.1, 1980.5, 61.1, 100, 0, 0, 0, 0),
(87473, 27, 2155.7, 1979.3, 61.3, 100, 0, 0, 0, 0),
(87473, 28, 2155.1, 1970.2, 62.7, 100, 0, 0, 0, 0),
(87473, 29, 2151, 1970.9, 62.6, 100, 0, 0, 0, 0),
(87473, 30, 2138.1, 1973.2, 61.2, 100, 0, 0, 0, 0),
(87473, 31, 2131.2, 1979.6, 60.7, 100, 0, 0, 0, 0),
(87473, 32, 2131.9, 1984.4, 60.6, 100, 0, 0, 0, 0),
(87473, 33, 2138.9, 1986, 59.4, 100, 0, 0, 0, 0),
(87473, 34, 2142.6, 1993.7, 58.3, 100, 0, 0, 0, 0),
(87473, 35, 2148.8, 1999.5, 58.3, 100, 0, 0, 0, 0),
(87473, 36, 2157.2, 1988, 61.4, 100, 0, 0, 0, 0),
(87473, 37, 2161.8, 1982.1, 61.2, 100, 0, 0, 0, 0),
(87473, 38, 2164.2, 1974.3, 61.2, 100, 0, 0, 0, 0);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
