DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261127164610');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261127164610');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Targorr the Dread
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=16960;
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(16960, 'Stormwind Stockade - Targorr the Dread',
    3391, 100, 0, 0, 0, 0, 8, 12, 13, 20, 0);   -- Thrash

-- Enrage emote is a text emote
DELETE FROM `creature_ai_events` WHERE `creature_id`=1696;
DELETE FROM `creature_ai_scripts` WHERE `id` IN (169602, 169603);
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(169602, 0, 0, 15, 674, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Targorr the Dread - Cast Spell Dual Wield'),
(169603, 0, 0, 15, 8599, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Targorr the Dread - Cast Spell Enrage'),
(169603, 0, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 2384, 0, 0, 0, 0, 0, 0, 0, 0, 'Targorr the Dread - Emote Enrage');
INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(169602, 1696, 0, 4, 0, 100, 0, 0, 0, 0, 0, 169602, 0, 0, 'Targorr the Dread - Cast Dual Wield on Aggro'),
(169603, 1696, 0, 2, 0, 100, 4, 30, 0, 0, 0, 169603, 0, 0, 'Targorr the Dread - Cast Enrage at 30% HP');

-- One of four cells (pool)
INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2641, 1696, 0, 0, 0, 0, 34, 104.329, 30.2956, -26.4396, 5.79617, 36000, 36000, 5, 100, 100, 1, 0, 0, 0, 10),
(2642, 1696, 0, 0, 0, 0, 34, 81.52817535400390625, -28.9002456665039062, -26.4395656585693359, 2.81226658821105957, 36000, 36000, 5, 100, 100, 1, 0, 0, 0, 10);
UPDATE `creature` SET `wander_distance`=5, `movement_type`=1 WHERE `guid`=84027;

INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(407, 1, 'The Stockade - Targorr the Dread', 0, 0, 0, 10);
INSERT INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`, `flags`, `patch_min`, `patch_max`) VALUES
(84027, 407, 0, 'The Stockade - Targorr the Dread', 0, 0, 10),
(2641, 407, 0, 'The Stockade - Targorr the Dread', 0, 0, 10),
(2642, 407, 0, 'The Stockade - Targorr the Dread', 0, 0, 10);

-- --------------------------------------------------------------------------------------------------
-- Kam Deepfury
-- --------------------------------------------------------------------------------------------------

-- Shield Slam on a timer instead of at once when in melee range
DELETE FROM `creature_ai_events` WHERE `creature_id`=1666;
DELETE FROM `creature_ai_scripts` WHERE `id` IN (166601, 166602, 166604);
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(166601, 0, 0, 15, 7164, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Kam Deepfury - Cast Spell Defensive Stance'),
(166602, 0, 0, 15, 8242, 0, 0, 0, 0, 0, 1, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Kam Deepfury - Cast Spell Shield Slam'),
(166604, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Kam Deepfury - Flee');
INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(166601, 1666, 0, 0, 0, 100, 0, 1200, 5900, 0, 0, 166601, 0, 0, 'Kam Deepfury - Cast Defensive Stance on Aggro'),
(166602, 1666, 0, 0, 0, 100, 13, 0, 10000, 9300, 24600, 166602, 0, 0, 'Kam Deepfury - Cast Shield Slam'),
(166604, 1666, 0, 2, 0, 100, 4, 15, 0, 0, 0, 166604, 0, 0, 'Kam Deepfury - Flee at 15% HP');

-- Wanders around the middle of his cell
UPDATE `creature` SET `position_x`=143.8, `position_y`=-68.93, `position_z`=-34.8562, `wander_distance`=5, `movement_type`=1 WHERE `guid`=79088;

-- --------------------------------------------------------------------------------------------------
-- Bazil Thredd
-- --------------------------------------------------------------------------------------------------

UPDATE `creature` SET `position_x`=92.0066375732421875, `position_y`=-134.439407348632812, `position_z`=-33.9395637512207031, `orientation`=1.362791180610656738, `wander_distance`=7, `movement_type`=1 WHERE `guid`=79124;

-- --------------------------------------------------------------------------------------------------
-- Dextren Ward
-- --------------------------------------------------------------------------------------------------

-- One of three cells (pool). His group stood at one fixed cell.
DELETE FROM `creature_groups` WHERE `leader_guid`=79116;

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2659, 1663, 0, 0, 0, 0, 34, 179.045928955078125, 95.35980224609375, -33.9395637512207031, 3.225477933883666992, 43200, 43200, 5, 100, 100, 1, 0, 0, 0, 10),
(2660, 1663, 0, 0, 0, 0, 34, 115.4121780395507812, 123.8267364501953125, -33.856231689453125, 2.104324579238891601, 43200, 43200, 5, 100, 100, 1, 0, 0, 0, 10);
UPDATE `creature` SET `wander_distance`=5, `movement_type`=1 WHERE `guid`=79116;

INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(1066, 1, 'The Stockade - Dextren Ward', 0, 0, 0, 10);
INSERT INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`, `flags`, `patch_min`, `patch_max`) VALUES
(79116, 1066, 0, 'The Stockade - Dextren Ward', 0, 0, 10),
(2659, 1066, 0, 'The Stockade - Dextren Ward', 0, 0, 10),
(2660, 1066, 0, 'The Stockade - Dextren Ward', 0, 0, 10);

-- --------------------------------------------------------------------------------------------------
-- Bruegal Ironknuckle
-- --------------------------------------------------------------------------------------------------

-- 20%: Bruegal on one of four points, otherwise a Defias Insurgent on one of them.
-- 79091 is a normal spawn point (Trash spawns).
DELETE FROM `pool_creature` WHERE `guid`=79091;
UPDATE `pool_creature` SET `chance`=0, `description`='The Stockade - Bruegal Ironknuckle' WHERE `guid`=79090;
UPDATE `pool_template` SET `description`='The Stockade - Bruegal Ironknuckle' WHERE `entry`=10001;

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2661, 1720, 0, 0, 0, 0, 34, 116.8799896240234375, 67.06186676025390625, -34.7728996276855468, 0.383972436189651489, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2662, 1720, 0, 0, 0, 0, 34, 98.86191558837890625, -43.2932014465332031, -34.7729034423828125, 0.191986218094825744, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2663, 1720, 0, 0, 0, 0, 34, 157.30560302734375, -42.5938682556152343, -34.7728996276855468, 3.50811171531677246, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2664, 1715, 0, 0, 0, 0, 34, 160.050689697265625, 45.70901870727539062, -34.7729034423828125, 3.368485450744628906, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2665, 1715, 0, 0, 0, 0, 34, 116.8799896240234375, 67.06186676025390625, -34.7728996276855468, 0.383972436189651489, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2666, 1715, 0, 0, 0, 0, 34, 98.86191558837890625, -43.2932014465332031, -34.7729034423828125, 0.191986218094825744, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10),
(2667, 1715, 0, 0, 0, 0, 34, 157.30560302734375, -42.5938682556152343, -34.7728996276855468, 3.50811171531677246, 43200, 43200, 0, 100, 100, 0, 0, 0, 0, 10);
INSERT INTO `pool_creature` (`guid`, `pool_entry`, `chance`, `description`, `flags`, `patch_min`, `patch_max`) VALUES
(2661, 10001, 0, 'The Stockade - Bruegal Ironknuckle', 0, 0, 10),
(2662, 10001, 0, 'The Stockade - Bruegal Ironknuckle', 0, 0, 10),
(2663, 10001, 0, 'The Stockade - Bruegal Ironknuckle', 0, 0, 10),
(2664, 10001, 20, 'The Stockade - Bruegal Ironknuckle (Defias Insurgent)', 0, 0, 10),
(2665, 10001, 20, 'The Stockade - Bruegal Ironknuckle (Defias Insurgent)', 0, 0, 10),
(2666, 10001, 20, 'The Stockade - Bruegal Ironknuckle (Defias Insurgent)', 0, 0, 10),
(2667, 10001, 20, 'The Stockade - Bruegal Ironknuckle (Defias Insurgent)', 0, 0, 10);

-- --------------------------------------------------------------------------------------------------
-- Trash: Defias Prisoner (1706), Defias Captive (1707), Defias Inmate (1708),
-- Defias Convict (1711), Defias Insurgent (1715)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (17060, 17070, 17080, 17110, 17150);
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(17060, 'Stormwind Stockade - Defias Prisoner',
    1766, 100, 1, 0, 0, 0, 1, 14, 11, 20, 0,     -- Kick
    6713, 100, 1, 0, 0, 1, 1, 25, 8, 33, 0),     -- Disarm
(17070, 'Stormwind Stockade - Defias Captive',
    7159, 100, 1, 0, 0, 0, 2, 4, 2, 7, 0,        -- Backstab
    3427, 100, 1, 0, 0, 32, 8, 13, 1, 9, 0),     -- Infected Wound
(17080, 'Stormwind Stockade - Defias Inmate',
    6547, 100, 1, 0, 0, 0, 1, 16, 14, 36, 0,     -- Rend
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(17110, 'Stormwind Stockade - Defias Convict',
    6253, 100, 1, 0, 0, 0, 2, 9, 11, 23, 0,      -- Backhand
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
(17150, 'Stormwind Stockade - Defias Insurgent',
    9128, 100, 0, 0, 0, 0, 7, 23, 17, 33, 0,     -- Battle Shout
    13730, 100, 0, 0, 0, 0, 6, 30, 17, 35, 0);   -- Demoralizing Shout

-- --------------------------------------------------------------------------------------------------
-- Trash spawns
-- --------------------------------------------------------------------------------------------------

-- Random entry per spawn point
UPDATE `creature` SET `id`=1706, `id2`=1707, `id3`=0 WHERE `guid` IN (79035, 79036, 79042, 79043, 79044, 79045, 79046,
    79048, 79050, 79052, 79055, 79056, 79057, 79059, 79062, 79064, 79065, 79068, 79081, 79086);
UPDATE `creature` SET `id`=1706, `id2`=1707, `id3`=1708 WHERE `guid` IN (79051, 79058, 79060, 79061, 79066, 79067, 79073,
    79079, 79082, 79083, 79087, 79091, 79092, 79093, 79094, 79095, 79096, 79102, 79103, 79104, 79106, 79107, 79108,
    79109, 79111, 79112, 79113, 79114, 79115, 79117, 79118, 79119);
UPDATE `creature` SET `id`=1706, `id2`=1708, `id3`=0 WHERE `guid` IN (79080, 79105, 79110);
UPDATE `creature` SET `id`=1708, `id2`=1711, `id3`=0 WHERE `guid` IN (79053, 79054, 79072, 79078, 79123, 79126);
UPDATE `creature` SET `id`=1708, `id2`=1711, `id3`=1715 WHERE `guid` IN (79039, 79041, 79047, 79063, 79069, 79070, 79071,
    79074, 79075, 79076, 79084, 79089, 79097, 79100, 79120, 79122);

-- Inmates cast Battle Stance themselves, the point can be another entry
DELETE FROM `creature_addon` WHERE `guid` IN (79082, 79095, 79097, 79103, 79106);

-- Every non-patrolling spawn wanders, except the two guards of Hamhock (79099, 79101)
UPDATE `creature` SET `wander_distance`=3, `movement_type`=1 WHERE `guid` IN (79035, 79036, 79042, 79043, 79044, 79045,
    79046, 79048, 79050, 79052, 79055, 79056, 79057, 79059, 79062, 79064, 79065, 79068, 79081, 79086,
    79051, 79058, 79060, 79061, 79066, 79067, 79073, 79079, 79082, 79083, 79087, 79091, 79092, 79093, 79094, 79095,
    79096, 79102, 79103, 79104, 79106, 79107, 79108, 79109, 79111, 79112, 79113, 79114, 79115, 79117, 79118, 79119,
    79080, 79105, 79110,
    79072, 79078, 79123, 79126,
    79039, 79041, 79047, 79063, 79069, 79070, 79071, 79074, 79075, 79076, 79084, 79089, 79097, 79100, 79120, 79122,
    79037, 79040, 79049, 79077, 79085, 79121, 79125);

-- Patrols: entrance corridor, west corridor and east corridor (back and forth)
UPDATE `creature` SET `position_x`=75.49965, `position_y`=0.029221, `position_z`=-25.606234, `wander_distance`=0, `movement_type`=2 WHERE `guid`=79054;
UPDATE `creature` SET `position_x`=129.19832, `position_y`=25.995808, `position_z`=-30.882986, `wander_distance`=0, `movement_type`=2 WHERE `guid`=79053;
UPDATE `creature` SET `position_x`=128.39493, `position_y`=-36.251293, `position_z`=-33.939564, `wander_distance`=0, `movement_type`=2 WHERE `guid`=79038;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(79054, 1, 75.49965, 0.029221, -25.606234, 100, 0, 0, 0),
(79054, 2, 89.60431, -0.262842, -25.606234, 100, 0, 0, 0),
(79054, 3, 102.68959, 0.410306, -25.606234, 100, 0, 0, 0),
(79054, 4, 115.99935, -0.355093, -25.606234, 100, 0, 0, 0),
(79054, 5, 127.31364, 0.261203, -25.606234, 100, 0, 0, 0),
(79054, 6, 150.46062, 0.392215, -25.606236, 100, 0, 0, 0),
(79054, 7, 127.31364, 0.261203, -25.606234, 100, 0, 0, 0),
(79054, 8, 115.99935, -0.355093, -25.606234, 100, 0, 0, 0),
(79054, 9, 102.68959, 0.410306, -25.606234, 100, 0, 0, 0),
(79054, 10, 89.60431, -0.262842, -25.606234, 100, 0, 0, 0),
(79053, 1, 129.19832, 25.995808, -30.882986, 100, 0, 0, 0),
(79053, 2, 129.2315, 34.076656, -33.939564, 100, 0, 0, 0),
(79053, 3, 129.74263, 44.341465, -33.939568, 100, 0, 0, 0),
(79053, 4, 132.81062, 57.19225, -33.939564, 100, 0, 0, 0),
(79053, 5, 135.80817, 69.7172, -33.939564, 100, 0, 0, 0),
(79053, 6, 140.10005, 83.22038, -33.939564, 100, 0, 0, 0),
(79053, 7, 136.06558, 69.47129, -33.939564, 100, 0, 0, 0),
(79053, 8, 133.04048, 56.991955, -33.939564, 100, 0, 0, 0),
(79053, 9, 129.9259, 45.16928, -33.939568, 100, 0, 0, 0),
(79053, 10, 129.13123, 34.17052, -33.939564, 100, 0, 0, 0),
(79053, 11, 129.19832, 25.995808, -30.882986, 100, 0, 0, 0),
(79053, 12, 129.4986, 14.451448, -26.574574, 100, 0, 0, 0),
(79053, 13, 129.14038, 1.833775, -25.606234, 100, 0, 0, 0),
(79053, 14, 129.30154, -13.469554, -26.76472, 100, 0, 0, 0),
(79053, 15, 128.90823, -24.004969, -30.696592, 100, 0, 0, 0),
(79053, 16, 129.30154, -13.469554, -26.76472, 100, 0, 0, 0),
(79053, 17, 129.14038, 1.833775, -25.606234, 100, 0, 0, 0),
(79053, 18, 129.4986, 14.451448, -26.574574, 100, 0, 0, 0),
(79038, 1, 128.39493, -36.251293, -33.939564, 100, 0, 0, 0),
(79038, 2, 127.20896, -47.669483, -33.939564, 100, 0, 0, 0),
(79038, 3, 124.21308, -63.74593, -33.939564, 100, 0, 0, 0),
(79038, 4, 119.2851, -77.55158, -33.939564, 100, 0, 0, 0),
(79038, 5, 113.77787, -89.621765, -33.939564, 100, 0, 0, 0),
(79038, 6, 119.2851, -77.55158, -33.939564, 100, 0, 0, 0),
(79038, 7, 124.21308, -63.74593, -33.939564, 100, 0, 0, 0),
(79038, 8, 127.20896, -47.669483, -33.939564, 100, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Gameobjects: Large Iron Bound Chest (75295) / Large Solid Chest (75298)
-- --------------------------------------------------------------------------------------------------

-- One chest per wing: 21509 keeps the west wing points, 1070 takes the east wing points
UPDATE `pool_template` SET `max_limit`=1, `description`='Stockades - Large Iron Bound Chest / Large Solid Chest (West Wing Master Pool)' WHERE `entry`=21509;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(1070, 1, 'Stockades - Large Iron Bound Chest / Large Solid Chest (East Wing Master Pool)', 0, 0, 0, 10);
UPDATE `pool_pool` SET `mother_pool`=1070 WHERE `pool_id` IN (21503, 21504, 21505, 21506);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
