DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261204135142');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261204135142');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Gnomeregan Texts
-- --------------------------------------------------------------------------------------------------

-- Blastmaster Emi Shortfuse: The charges are set. Get back before they blow! (OneShotExclamation)
UPDATE `broadcast_text` SET `emote_id1`=5 WHERE `entry`=4134;
-- Blastmaster Emi Shortfuse: Well done! Without your help I would have never been able to thwart that wave of troggs. (OneShotApplaud)
UPDATE `broadcast_text` SET `emote_id1`=21 WHERE `entry`=4206;
-- Emote for FIRE IN THE HOLE! played with delay in one case, so trigger it from script action.
UPDATE `broadcast_text` SET `emote_id1`=0 WHERE `entry`=4137;

-- --------------------------------------------------------------------------------------------------
-- Blastmaster Emi Shortfuse
-- --------------------------------------------------------------------------------------------------

-- The escort runs as map event 7998. Delayed script rows only run while the event is active, so nothing
-- is said or summoned after a failed escort. It fails when Emi dies or no living player is within 100 yd:
-- the fail script resets the cave-ins, the charges and Emi, and every summon despawns as an extra event target.
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(360, 34, 0, 3, 0, 0, 1), -- TYPE_GRUBBIS is not DONE
(369, 36, 7998, 0, 0, 0, 0), -- Map event 7998 (Emi escort) is active
(370, 32, 10, 0, 0, 0, 0), -- Last reached waypoint is WP11
(371, 32, 12, 0, 0, 0, 0), -- Last reached waypoint is WP13
(383, 32, 15, 0, 0, 0, 0), -- Last reached waypoint is WP16
(384, 32, 16, 0, 0, 0, 0), -- Last reached waypoint is WP17
(385, -2, 370, 371, 383, 384, 0), -- Last reached waypoint is a charge stop
(386, -2, 121, 239, 0, 0, 0); -- Target is dead or no living player within 100 yd

UPDATE `creature_template` SET `gossip_menu_id`=1080, `ai_name`='EventAI', `script_name`='' WHERE `entry`=7998;
DELETE FROM `npc_gossip` WHERE `npc_guid`=30136;
INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`) VALUES
(1080, 1693, 0, 0);
INSERT INTO `gossip_menu_option` (`menu_id`, `id`, `option_icon`, `option_text`, `option_broadcast_text`, `option_id`, `npc_option_npcflag`, `action_menu_id`, `action_poi_id`, `action_script_id`, `box_coded`, `box_money`, `box_text`, `box_broadcast_text`, `condition_id`) VALUES
(1080, 0, 0, 'I am ready to begin.', 4084, 1, 1, -1, 0, 799801, 0, 0, NULL, 0, 360);

-- Start of the escort.
INSERT INTO `gossip_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(799801,  0, 0, 37,    0,    1, 0, 0, 0, 0, 0, 0,    0,      0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Set Instance Data TYPE_GRUBBIS IN_PROGRESS'),
(799801,  0, 1, 61, 7998, 3600, 0, 0, 0, 0, 0, 4,    0,      0, 386, 799805, 0, 0, 0, 0, 0, 'Blastmaster Emi Shortfuse - Start Map Event Escort'),
(799801,  1, 0,  0,    0,    0, 0, 0, 0, 0, 0, 0, 4050,      0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Say Text'),
(799801,  1, 1, 22,  113,    1, 0, 0, 0, 0, 0, 0,    0,      0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Set Faction Escort until Respawn'),
(799801,  1, 2,  4,  147,    1, 2, 0, 0, 0, 0, 0,    0,      0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Remove Npc Flag Gossip'),
(799801,  6, 0,  0,    0,    0, 0, 0, 0, 0, 0, 0, 4051,      0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Say Text'),
(799801, 12, 0, 60,    3,    0, 0, 0, 0, 0, 0, 0,    0, 799801, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Start Waypoints');

DELETE FROM `script_waypoint` WHERE `entry`=7998;
INSERT INTO `creature_movement_special` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`, `path_id`) VALUES
(799801,  1, -510.13,  -132.69,   -152.5,   100,        0, 0,      0, 0),
(799801,  2, -511.099, -129.74,   -153.845, 100,        0, 0,      0, 0),
(799801,  3, -511.79,  -127.476,  -155.551, 100,        0, 0,      0, 0),
(799801,  4, -512.969, -124.926,  -156.115, 100,     5000, 0, 799802, 0),
(799801,  5, -513.972, -120.236,  -156.116, 100,        0, 0,      0, 0),
(799801,  6, -514.388, -115.19,   -156.117, 100,        0, 0,      0, 0),
(799801,  7, -514.304, -111.478,  -155.52,  100,        0, 0,      0, 0),
(799801,  8, -514.84,  -107.663,  -154.893, 100,        0, 0,      0, 0),
(799801,  9, -518.994, -101.416,  -154.648, 100,    27000, 0, 799803, 0),
(799801, 10, -526.998, -98.1488,  -155.625, 100,        0, 0,      0, 0),
(799801, 11, -534.569, -105.41,   -155.989, 100,    20000, 0, 799804, 0),
(799801, 12, -535.534, -104.695,  -155.971, 100,        0, 0, 799805, 0),
(799801, 13, -541.63,  -98.6583,  -155.858, 100,    25000, 0, 799806, 0),
(799801, 14, -535.092, -99.9175,  -155.974, 100,        0, 0,      0, 0),
(799801, 15, -519.01,  -101.51,   -154.677, 100,    43000, 0, 799807, 0),
(799801, 16, -504.466, -97.848,   -150.955, 100,    30000, 0, 799808, 0),
(799801, 17, -506.907, -89.1474,  -151.083, 100,    23000, 0, 799809, 0),
(799801, 18, -512.758, -101.902,  -153.198, 100,        0, 0,      0, 0),
(799801, 19, -519.988, -124.848,  -156.128, 100, 86400000, 0, 799810, 0);

-- Pack 1: the units appear one by one at their spawn point, wait a moment and run to the south cave-in.
INSERT INTO `creature_movement_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(799802,  1, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4052,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799803,  2, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4129,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799803,  8, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4130,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799803, 16, 0, 35,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         3.14159,    369, 'Blastmaster Emi Shortfuse - Face the South Cave-In'),
(799803, 19, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4131,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799803, 24, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4132,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799803, 24, 1, 11, 17633, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Open South Cave-In'),
(799803, 24, 2, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -566.8114, -111.7036, -151.1891, 5.986479,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 24, 3, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -568.5875, -113.7559, -151.1869, 0.06981317, 369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 24, 4, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -570.2333, -116.8126, -151.2272, 0.296706,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 30, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -549.1248, -112.1469, -153.7987, 0.7504916,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 35, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -552.6419, -113.4385, -153.0727, 0.8028514,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 35, 1, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -546.7435, -112.3051, -154.2225, 0.9250245,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 40, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -550.6331, -108.7592, -153.965,  0.8901179,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 45, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -556.6719, -112.0526, -152.8255, 0.4886922,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799803, 50, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -558.9717, -115.0669, -151.8799, 0.5235988,  369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 1)'),
(799804,  0, 0,  1,    69, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Emote State Use Standing'),
(799804, 10, 0,  9, 3997159, 3600, 0, 0, 0, 0, 0, 0, 0,    0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Respawn Explosive Charge 1'),
(799804, 10, 1, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -576.697,  -111.7413, -150.6484, 5.759586,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 2)'),
(799804, 10, 2, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -571.4071, -108.7721, -150.6547, 5.480334,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 2)'),
(799804, 21, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -576.3784, -108.0483, -150.4227, 5.585053,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 2)'),
(799804, 26, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -573.797,  -106.5265, -150.4106, 5.550147,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 2)'),
(799805,  0, 0,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799805,  0, 1,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4133,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Say Text'),
(799806,  0, 0,  1,    69, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Emote State Use Standing'),
(799806, 10, 0,  9, 3997160, 3600, 0, 0, 0, 0, 0, 0, 0,    0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Respawn Explosive Charge 2'),
(799806, 10, 1, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -571.3161, -114.4412, -151.0931, 6.021386,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 3)'),
(799806, 10, 2, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799801, -1, 7, -570.3127, -111.7964, -151.04,   2.042035,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 3)'),
(799806, 21, 0,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799806, 21, 1, 35,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0.4014257,  369, 'Blastmaster Emi Shortfuse - Set Orientation'),
(799806, 21, 2,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4134,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799806, 21, 3, 25,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Set Run'),
-- First blast: Explosion with the yell, then the charges go off and the south cave-in closes.
(799807,  0, 0, 25,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Walk'),
(799807,  0, 1, 35,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         3.14159,      0, 'Blastmaster Emi Shortfuse - Face the South Cave-In'),
(799807,  0, 2,  0,     1, 0, 0, 0, 0, 0, 0, 0, 4135,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Yell Text'),
(799807,  0, 3,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799807,  5, 0,  0,     1, 0, 0, 0, 0, 0, 0, 0, 4136,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Yell Text'),
(799807, 10, 0,  0,     1, 0, 0, 0, 0, 0, 0, 0, 4137,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Yell Text'),
(799807, 10, 0,  1,     25, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Emote Point'),
(799807, 10, 1, 15, 12159, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Cast Explosion'),
(799807, 11, 0, 13,     0, 0, 0, 0, 3997159, 0, 14, 0, 0,  0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Use Explosive Charge 1'),
(799807, 11, 1, 13,     0, 0, 0, 0, 3997160, 0, 14, 0, 0,  0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Use Explosive Charge 2'),
(799807, 11, 2, 87,     0, 0, 0, 0, 17633, 0, 14, 0, 0,    0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Close South Cave-In'),
(799807, 12, 0, 81, 3997159, 0, 0, 0, 0, 0, 0, 0, 0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 1'),
(799807, 12, 1, 81, 3997160, 0, 0, 0, 0, 0, 0, 0, 0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 2'),
(799807, 16, 0,  1,     4, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Emote Cheer'),
-- Second wave: the north cave-in opens with pack 4, Emi walks on to the north charges.
(799807, 22, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4206,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 28, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4207,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 31, 0, 35,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0.9773844,  369, 'Blastmaster Emi Shortfuse - Face the North Cave-In'),
(799807, 34, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4208,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 40, 0, 11,  6447, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Open North Cave-In'),
(799807, 43, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4209,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 46, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -477.9396, -108.6563, -145.7394, 1.553343,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 4)'),
(799807, 51, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -480.5233, -88.40702, -146.3772, 3.001966,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 4)'),
(799807, 56, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -475.6625, -97.12168, -146.5959, 1.291544,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 4)'),
(799807, 61, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -474.5954, -104.074,  -146.0483, 2.338741,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 4)'),
(799808,  0, 0,  1,    69, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Emote State Use Standing'),
(799808, 10, 0,  9, 3997157, 3600, 0, 0, 0, 0, 0, 0, 0,    0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Respawn Explosive Charge 3'),
(799808, 10, 1, 10,  6206, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -475.0871, -100.016,  -146.4382, 2.303835,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Burrower (Pack 5)'),
(799808, 10, 2, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -481.1831, -101.4225, -146.377,  2.146755,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 5)'),
(799808, 10, 3, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -474.2943, -105.2212, -145.9747, 2.251475,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 5)'),
(799808, 21, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -478.8562, -106.9321, -145.8533, 1.658063,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 5)'),
(799808, 30, 0,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799809,  0, 0,  1,    69, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Emote State Use Standing'),
(799809, 10, 0,  9, 3997158, 3600, 0, 0, 0, 0, 0, 0, 0,    0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Respawn Explosive Charge 4'),
(799809, 10, 1, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -485.1559, -89.57419, -146.9299, 3.071779,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 10, 2, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -477.9874, -92.82047, -146.6944, 3.124139,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 10, 3, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -491.401,  -88.25341, -148.0358, 3.560472,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 10, 4, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -490.5134, -92.72843, -148.0954, 3.054326,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 16, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -482.2516, -96.80614, -146.6596, 2.303835,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 20, 0,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799809, 20, 1,  0,     0, 0, 0, 0, 0, 0, 0, 0, 4325,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Say Text'),
(799809, 20, 2, 25,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Set Run'),
(799809, 21, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -475.3185, -101.4804, -146.2717, 2.234021,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 26, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -479.1431, -106.227,  -145.9097, 1.727876,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
(799809, 31, 0, 10,  6207, 0, 0, 0, 0, 0, 0, 0,    0, 799802, -1, 7, -473.8762, -107.4022, -145.838,  2.024582,   369, 'Blastmaster Emi Shortfuse - Summon Caverndeep Ambusher (Pack 6)'),
-- Last stop: Grubbis and Chomper come with the 5 second warning.
(799810,  0, 0, 25,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Set Walk'),
(799810,  0, 1,  1,     0, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         0,            0, 'Blastmaster Emi Shortfuse - Reset Emote State'),
(799810,  2, 0, 35,     1, 0, 0, 0, 0, 0, 0, 0,    0,      0,  0, 0,  0,         0,         0,         1.239184,   369, 'Blastmaster Emi Shortfuse - Face the North Cave-In'),
(799810,  2, 1,  0,     1, 0, 0, 0, 0, 0, 0, 0, 4326,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Yell Text'),
(799810,  7, 0,  0,     1, 0, 0, 0, 0, 0, 0, 0, 4327,      0,  0, 0,  0,         0,         0,         0,          369, 'Blastmaster Emi Shortfuse - Yell Text'),
(799810,  7, 1, 10,  7361, 0, 0, 0, 0, 0, 0, 0,    0, 799803, -1, 7, -476.3761, -108.1901, -145.7763, 1.919862,   369, 'Blastmaster Emi Shortfuse - Summon Grubbis'),
(799810,  7, 2, 10,  6215, 0, 0, 0, 0, 0, 0, 0,    0, 799804, -1, 7, -473.1326, -103.0901, -146.1155, 2.042035,   369, 'Blastmaster Emi Shortfuse - Summon Chomper');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(799801, 0, 0, 63, 7998, 0, 0, 0, 0,  0,  0, 0, 0, 0, 0, 799806, 0, 0,      0,      0,    0, 'Caverndeep Trogg - Add Map Event Target Emi Escort'),
(799801, 1, 0,  3, 3, 0, 5, 2,    0,  0,  0, 0, 0, 0, 0, 0, -541.6, -105.4, -155.5, 4,    0, 'Caverndeep Trogg - Run to a Random Point at the South Cave-In'),
(799802, 0, 0, 63, 7998, 0, 0, 0, 0,  0,  0, 0, 0, 0, 0, 799806, 0, 0,      0,      0,    0, 'Caverndeep Trogg - Add Map Event Target Emi Escort'),
(799802, 1, 0,  3, 3, 0, 5, 2,    0,  0,  0, 0, 0, 0, 0, 0, -505.1, -93.0,  -150.7, 4,    0, 'Caverndeep Trogg - Run to a Random Point at the North Cave-In'),
(799803, 0, 0, 63, 7998, 0, 0, 0, 0,  0,  0, 0, 0, 0, 0, 799806, 0, 0,      0,      0,    0, 'Grubbis - Add Map Event Target Emi Escort'),
(799803, 1, 0, 60, 2, 0, 0, 0,    0,  0,  0, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Grubbis - Start Waypoints'),
(799803, 1, 1, 25, 1, 0, 0, 0,    0,  0,  0, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Grubbis - Set Run'),
(799803, 2, 0,  0, 1, 0, 0, 0,    0,  0,  0, 0, 4328, 0, 0, 0, 0,   0,      0,      0,    0, 'Grubbis - Yell Text'),
(799804, 0, 0, 78, 3, 0, 0, 0, 7361, 10, 10, 0, 0, 0, 0, 0, 4.5,    0,      0,      2.45, 0, 'Chomper - Join the Group of Grubbis'),
(799804, 0, 1, 63, 7998, 0, 0, 0, 0,  0,  0, 0, 0, 0, 0, 799806, 0, 0,      0,      0,    0, 'Chomper - Add Map Event Target Emi Escort'),
-- Failed escort. If Emi is still alive (the group left her), she despawns until her respawn time.
(799805, 0, 0, 37, 0, 2, 0, 0,    0,  0,  0, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Set Instance Data TYPE_GRUBBIS FAIL'),
(799805, 0, 1, 87, 0, 0, 0, 0, 17633, 0, 14, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Close South Cave-In'),
(799805, 0, 2, 87, 0, 0, 0, 0,  6447, 0, 14, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Close North Cave-In'),
(799805, 0, 3, 81, 3997159, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 1'),
(799805, 0, 4, 81, 3997160, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 2'),
(799805, 0, 5, 81, 3997157, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 3'),
(799805, 0, 6, 81, 3997158, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,     0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 4'),
(799805, 0, 7, 18, 0, 0, 0, 0,    0,  0,  0, 0, 0, 0, 0, 0, 0,      0,      0,      0,  116, 'Blastmaster Emi Shortfuse - Despawn'),
(799806, 0, 0, 18, 0, 0, 0, 0,    0,  0,  0, 0, 0, 0, 0, 0, 0,      0,      0,      0,    0, 'Blastmaster Emi Shortfuse - Despawn Summon on Failed Escort'),
-- Second blast, started by Emi's EventAI on Grubbis' death: the charges go off, the north cave-in closes and the
-- escort ends with success.
(799807,  2, 0,  1,       4, 0, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Emote Cheer'),
(799807,  7, 0,  0,       0, 0, 0, 0,       0, 0,  0, 0,  4329, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 12, 0,  0,       1, 0, 0, 0,       0, 0,  0, 0,  4137, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Yell Text'),
(799807, 15, 0,  1,      25, 0, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Emote Point'),
(799807, 15, 1, 15,   12158, 0, 0, 0,       0, 0,  0, 4,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Cast Explosion'),
(799807, 16, 0, 13,       0, 0, 0, 0, 3997157, 0, 14, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Use Explosive Charge 3'),
(799807, 16, 1, 13,       0, 0, 0, 0, 3997158, 0, 14, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Use Explosive Charge 4'),
(799807, 16, 2, 87,       0, 0, 0, 0,    6447, 0, 14, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Close North Cave-In'),
(799807, 17, 0, 81, 3997157, 0, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 3'),
(799807, 17, 1, 81, 3997158, 0, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Despawn Explosive Charge 4'),
(799807, 19, 0,  1,      21, 0, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Emote Applaud'),
(799807, 25, 0, 15,   11542, 0, 0, 0,       0, 0,  0, 4,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Cast Fireworks'),
(799807, 25, 1,  0,       0, 0, 0, 0,       0, 0,  0, 0,  4446, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - Say Text'),
(799807, 25, 2, 62,    7998, 1, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 369, 'Blastmaster Emi Shortfuse - End Map Event Escort with Success');

-- The rockets appear when Grubbis dies.
UPDATE `gameobject` SET `spawntimesecsmin`=-604800, `spawntimesecsmax`=-604800 WHERE `guid` IN (283, 284, 285);

-- Grubbis only exists as Emi's summon: his path is started by his summon script and does not repeat.
UPDATE `creature_template` SET `movement_type`=0 WHERE `entry`=7361;

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(799801, 7998,   0, 4, 0, 15, 0, 0, 0, 0, 0, 799801, 0, 0, 'Blastmaster Emi Shortfuse - Say on Aggro'),
(799802, 7998, 385, 21, 0, 100, 0, 0, 0, 0, 0, 799802, 0, 0, 'Blastmaster Emi Shortfuse - Resume Work on Reaching Home at a Charge Stop'),
(799803, 7998, 369, 25, 0, 100, 0, 7361, 0, 0, 0, 799803, 0, 0, 'Blastmaster Emi Shortfuse - Second Blast on Grubbis Death');
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(799801, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 5161, 5164, 0, 0, 0, 0, 0, 0, 0, 'Blastmaster Emi Shortfuse - Say Random Text'),
-- 799802 runs on reaching home, not on evade: reaching home reloads the creature addon, which resets the emote state.
(799802, 0, 0, 1, 69, 0, 0, 0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 0,         0,   'Blastmaster Emi Shortfuse - Set Emote State Use Standing'),
(799802, 0, 1, 35, 1, 0, 0, 0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 3.906158,  370, 'Blastmaster Emi Shortfuse - Face Explosive Charge 1'),
(799802, 0, 2, 35, 1, 0, 0, 0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 2.39213,   371, 'Blastmaster Emi Shortfuse - Face Explosive Charge 2'),
(799802, 0, 3, 35, 1, 0, 0, 0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 0.9365057, 383, 'Blastmaster Emi Shortfuse - Face Explosive Charge 3'),
(799802, 0, 4, 35, 1, 0, 0, 0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 1.84432,   384, 'Blastmaster Emi Shortfuse - Face Explosive Charge 4'),
-- EventAI scripts run without delay: the timed second blast is generic script 799807.
(799803,  0, 0, 37,       0,    3, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Set Instance Data TYPE_GRUBBIS DONE'),
(799803,  0, 1,  9,     283, 3600, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Respawn Red Rocket'),
(799803,  0, 2,  9,     284, 3600, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Respawn Red Rocket'),
(799803,  0, 3,  9,     285, 3600, 0, 0,       0, 0,  0, 0,     0, 0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Respawn Red Rocket'),
(799803,  0, 4, 39,  799807,    0, 0, 0,       0, 0,  0, 0,   100, 0, 0, 0, 0, 0, 0, 0,   0, 'Blastmaster Emi Shortfuse - Start Script Second Blast');

-- --------------------------------------------------------------------------------------------------
-- Viscous Fallout
-- --------------------------------------------------------------------------------------------------

-- Walks back and forth between the west end and the east end of the cave, with one detour at the east end.
UPDATE `creature` SET `position_x`=-471.277, `position_y`=47.9361, `position_z`=-208.061, `orientation`=6.03304 WHERE `guid`=30137;
DELETE FROM `creature_movement` WHERE `id`=30137;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30137,  1, -440.007,  40.4573, -208.528, 100, 0, 0, 0),
(30137,  2, -403.428,  48.1517, -208.92,  100, 0, 0, 0),
(30137,  3, -393.459,  63.5904, -209.678, 100, 0, 0, 0),
(30137,  4, -406.709,  75.8918, -210.99,  100, 0, 0, 0),
(30137,  5, -421.506,  82.5705, -210.045, 100, 0, 0, 0),
(30137,  6, -428.759, 100.234,  -209.626, 100, 0, 0, 0),
(30137,  7, -409.098, 109.523,  -210.525, 100, 0, 0, 0),
(30137,  8, -393.271, 112.121,  -209.804, 100, 0, 0, 0),
(30137,  9, -380.83,   95.3402, -210.582, 100, 0, 0, 0),
(30137, 10, -372.115, 112.371,  -209.234, 100, 0, 0, 0),
(30137, 11, -372.697, 137.794,  -208.769, 100, 0, 0, 0),
(30137, 12, -396.703, 139.501,  -210.381, 100, 0, 0, 0),
(30137, 13, -372.697, 137.794,  -208.769, 100, 0, 0, 0),
(30137, 14, -372.115, 112.371,  -209.234, 100, 0, 0, 0),
(30137, 15, -380.83,   95.3402, -210.582, 100, 0, 0, 0),
(30137, 16, -393.271, 112.121,  -209.804, 100, 0, 0, 0),
(30137, 17, -409.098, 109.523,  -210.525, 100, 0, 0, 0),
(30137, 18, -428.759, 100.234,  -209.626, 100, 0, 0, 0),
(30137, 19, -421.506,  82.5705, -210.045, 100, 0, 0, 0),
(30137, 20, -406.709,  75.8918, -210.99,  100, 0, 0, 0),
(30137, 21, -393.459,  63.5904, -209.678, 100, 0, 0, 0),
(30137, 22, -403.428,  48.1517, -208.92,  100, 0, 0, 0),
(30137, 23, -440.007,  40.4573, -208.528, 100, 0, 0, 0),
(30137, 24, -471.277,  47.9361, -208.061, 100, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Electrocutioner 6000
-- --------------------------------------------------------------------------------------------------

-- Shock and Chain Bolt hit the current target, Megavolt is a cone in front of him.
DELETE FROM `creature_spells` WHERE `entry`=62350;
DELETE FROM `creature_ai_events` WHERE `creature_id`=6235;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 623501 AND 623599;

UPDATE `creature` SET `movement_type`=1, `wander_distance`=15 WHERE `guid`=30133;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(62350, 'Gnomeregan - Electrocutioner 6000',
    11084, 100, 1, 0, 0, 0, 15, 26, 10, 27, 0,  -- Shock
    11085, 100, 1, 0, 0, 0, 17, 33, 17, 38, 0,  -- Chain Bolt
    11082, 100, 1, 0, 0, 0,  5, 20, 14, 28, 0); -- Megavolt

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(623501, 6235, 0, 4, 0, 100, 0, 0, 0, 0, 0, 623501, 0, 0, 'Electrocutioner 6000 - Yell on Aggro');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(623501, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6177, 0, 0, 0, 0, 0, 0, 0, 0, 'Electrocutioner 6000 - Say Text');

-- --------------------------------------------------------------------------------------------------
-- Crowd Pummeler 9-60
-- --------------------------------------------------------------------------------------------------

-- Trample and Crowd Pummel wait for an enemy within their radius.
DELETE FROM `creature_spells` WHERE `entry`=62290;
DELETE FROM `creature_ai_events` WHERE `creature_id`=6229;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 622901 AND 622999;

UPDATE `creature_template` SET `ai_name`='' WHERE `entry`=6229;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(62290, 'Gnomeregan - Crowd Pummeler 9-60',
     5568, 100, 4, 0, 0, 0,  9, 22, 16, 33, 0,  -- Trample
     8374, 100, 1, 0, 0, 0, 11, 13,  8, 18, 0,  -- Arcing Smash
    10887, 100, 4, 0, 0, 0,  9, 17, 17, 34, 0); -- Crowd Pummel

-- --------------------------------------------------------------------------------------------------
-- Dark Iron Ambassador, Burning Servant, Ember
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry` IN (62280, 77380);
DELETE FROM `creature_ai_events` WHERE `creature_id`=6228;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 622801 AND 622899;

-- The ambassador and the Dark Iron Agent of the same pool walk the same path back and forth.
UPDATE `creature` SET `position_x`=-670.911, `position_y`=686.071, `position_z`=-326.812, `orientation`=2.99763 WHERE `guid` IN (300376, 30132);
DELETE FROM `creature_movement` WHERE `id` IN (300376, 30132);
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(300376,  1, -690.742, 691.155, -318.06,  100, 0, 0, 0),
(300376,  2, -705.044, 694.504, -318.06,  100, 0, 0, 0),
(300376,  3, -716.368, 687.813, -318.06,  100, 0, 0, 0),
(300376,  4, -720.547, 673.148, -318.06,  100, 0, 0, 0),
(300376,  5, -726.027, 652.772, -309.067, 100, 0, 0, 0),
(300376,  6, -733.01,  624.574, -300.06,  100, 0, 0, 0),
(300376,  7, -740.017, 596.719, -291.195, 100, 0, 0, 0),
(300376,  8, -743.506, 581.688, -291.06,  100, 0, 0, 0),
(300376,  9, -736.813, 570.41,  -291.06,  100, 0, 0, 0),
(300376, 10, -722.587, 566.386, -291.06,  100, 0, 0, 0),
(300376, 11, -701.512, 561.003, -282.06,  100, 0, 0, 0),
(300376, 12, -694.008, 559.451, -282.06,  100, 0, 0, 0),
(300376, 13, -701.512, 561.003, -282.06,  100, 0, 0, 0),
(300376, 14, -722.587, 566.386, -291.06,  100, 0, 0, 0),
(300376, 15, -736.813, 570.41,  -291.06,  100, 0, 0, 0),
(300376, 16, -743.506, 581.688, -291.06,  100, 0, 0, 0),
(300376, 17, -740.017, 596.719, -291.195, 100, 0, 0, 0),
(300376, 18, -733.052, 624.405, -300.06,  100, 0, 0, 0),
(300376, 19, -726.031, 652.755, -309.06,  100, 0, 0, 0),
(300376, 20, -720.547, 673.148, -318.06,  100, 0, 0, 0),
(300376, 21, -716.368, 687.813, -318.06,  100, 0, 0, 0),
(300376, 22, -705.044, 694.504, -318.06,  100, 0, 0, 0),
(300376, 23, -690.742, 691.155, -318.06,  100, 0, 0, 0),
(300376, 24, -669.55,  685.436, -327.06,  100, 0, 0, 0),
(30132,  1, -690.742, 691.155, -318.06,  100, 0, 0, 0),
(30132,  2, -705.044, 694.504, -318.06,  100, 0, 0, 0),
(30132,  3, -716.368, 687.813, -318.06,  100, 0, 0, 0),
(30132,  4, -720.547, 673.148, -318.06,  100, 0, 0, 0),
(30132,  5, -726.027, 652.772, -309.067, 100, 0, 0, 0),
(30132,  6, -733.01,  624.574, -300.06,  100, 0, 0, 0),
(30132,  7, -740.017, 596.719, -291.195, 100, 0, 0, 0),
(30132,  8, -743.506, 581.688, -291.06,  100, 0, 0, 0),
(30132,  9, -736.813, 570.41,  -291.06,  100, 0, 0, 0),
(30132, 10, -722.587, 566.386, -291.06,  100, 0, 0, 0),
(30132, 11, -701.512, 561.003, -282.06,  100, 0, 0, 0),
(30132, 12, -694.008, 559.451, -282.06,  100, 0, 0, 0),
(30132, 13, -701.512, 561.003, -282.06,  100, 0, 0, 0),
(30132, 14, -722.587, 566.386, -291.06,  100, 0, 0, 0),
(30132, 15, -736.813, 570.41,  -291.06,  100, 0, 0, 0),
(30132, 16, -743.506, 581.688, -291.06,  100, 0, 0, 0),
(30132, 17, -740.017, 596.719, -291.195, 100, 0, 0, 0),
(30132, 18, -733.052, 624.405, -300.06,  100, 0, 0, 0),
(30132, 19, -726.031, 652.755, -309.06,  100, 0, 0, 0),
(30132, 20, -720.547, 673.148, -318.06,  100, 0, 0, 0),
(30132, 21, -716.368, 687.813, -318.06,  100, 0, 0, 0),
(30132, 22, -705.044, 694.504, -318.06,  100, 0, 0, 0),
(30132, 23, -690.742, 691.155, -318.06,  100, 0, 0, 0),
(30132, 24, -669.55,  685.436, -327.06,  100, 0, 0, 0);

-- Fire Shield II goes on himself and on nearby allies whenever one of them lacks it.
INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(62280, 'Gnomeregan - Dark Iron Ambassador',
     184, 100, 19, 0, 184, 0, 1, 1, 16, 26, 0,  -- Fire Shield II
    9053, 100,  1, 0,   0, 8, 1, 2,  2,  2, 0); -- Fireball

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(622801, 6228, 0, 4, 0, 100, 0,    0,  0, 0, 0, 622801, 0, 0, 'Dark Iron Ambassador - Cast Summon Burning Servant on Aggro'),
(622802, 6228, 0, 8, 0, 100, 0, 9798, -1, 0, 0, 622802, 0, 0, 'Dark Iron Ambassador - Emote on Radiation Spellhit');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(622801, 0, 0, 15, 10870, 2, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Ambassador - Cast Spell Summon Burning Servant'),
(622802, 0, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Ambassador - Say Text');

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(77380, 'Gnomeregan - Burning Servant',
    10869, 100, 0, 0, 0, 0, 4, 7, 20, 30, 0); -- Summon Embers

UPDATE `creature_template` SET `auras`='10868' WHERE `entry`=7266;

-- --------------------------------------------------------------------------------------------------
-- Mekgineer Thermaplugg, Walking Bomb
-- --------------------------------------------------------------------------------------------------

-- Below 50 % health the second spell list replaces the first one. Activate Bomb A / B switch on a random gnome face
-- by their dummy effect (C++ `boss_thermaplugg`), the instance summons the bombs of the faces that are on.
DELETE FROM `creature_ai_events` WHERE `creature_id`=7800;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 780001 AND 780099;

UPDATE `creature_template` SET `ai_name`='EventAI', `spell_list_id`=78000 WHERE `entry`=7800;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(78000, 'Gnomeregan - Mekgineer Thermaplugg (Phase 1)',
    10101, 100, 1, 0, 0, 0, 12, 20, 17, 20, 0,      -- Knock Away
    11511, 100, 0, 0, 0, 0, 10, 15, 12, 17, 11511), -- Activate Bomb A
(78001, 'Gnomeregan - Mekgineer Thermaplugg (Phase 2)',
    11130, 100, 0, 0, 0, 0, 12, 12, 12, 12, 0,      -- Knock Away AoE
    11795, 100, 0, 0, 0, 0,  6, 12,  6, 12, 11511); -- Activate Bomb B

INSERT INTO `creature_spells_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(11511, 0, 0, 39, 780001, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Activate Bomb A / B - Start Script Yell Bomb (17 %)');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(780001, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6176, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Yell Bomb');

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(780001, 7800, 0,  4, 0, 100, 0,  0, 0, 0, 0, 780001, 0, 0, 'Mekgineer Thermaplugg - Yell and Set Instance Data on Aggro'),
(780002, 7800, 0,  2, 0, 100, 0, 50, 0, 0, 0, 780002, 0, 0, 'Mekgineer Thermaplugg - Yell and Set Phase 2 Spell List at 50% HP'),
(780003, 7800, 0,  5, 0, 100, 1,  0, 0, 0, 0, 780003, 0, 0, 'Mekgineer Thermaplugg - Yell on Kill'),
(780004, 7800, 0, 21, 0, 100, 0,  0, 0, 0, 0, 780004, 0, 0, 'Mekgineer Thermaplugg - Set Instance Data on Reaching Home');

-- Instance data 1 is TYPE_THERMAPLUGG (instance_gnomeregan.cpp): IN_PROGRESS locks the door and switches on face 03,
-- FAIL switches off the faces, opens the door and despawns the bombs. The instance sets DONE on his death.
INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(780001, 0, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 6173, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Yell Aggro'),
(780001, 0, 1, 37,     1, 1, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Set Instance Data TYPE_THERMAPLUGG IN_PROGRESS'),
(780002, 0, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 6174, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Yell Phase 2'),
(780002, 0, 1, 55, 78001, 0, 0, 0, 0, 0, 0, 0,  100, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Set Spell List Phase 2'),
(780003, 0, 0,  0,     0, 0, 0, 0, 0, 0, 0, 0, 6175, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Yell Kill'),
(780004, 0, 0, 37,     1, 2, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mekgineer Thermaplugg - Set Instance Data TYPE_THERMAPLUGG FAIL');

-- The bomb explodes by the proc of its passive aura on its first melee hit. It waits a moment after its
-- summon and walks down to the boss, then attacks the players there.
DELETE FROM `creature_ai_events` WHERE `creature_id`=7915;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 791501 AND 791599;

UPDATE `creature_template` SET `auras`='11830' WHERE `entry`=7915;

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(791501, 7915, 0, 11, 0, 100, 0, 0, 0, 0, 0, 791501, 0, 0, 'Walking Bomb - Walk to Mekgineer Thermaplugg on Spawn');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(791501, 0, 0, 39, 791501, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 'Walking Bomb - Start Script Walk to Mekgineer Thermaplugg');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(791501, 1, 0, 3, 1, 0, 3, 0, 7800, 100, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Walking Bomb - Move to Mekgineer Thermaplugg');

-- --------------------------------------------------------------------------------------------------
-- Trash: Mechano-Flamewalker (6226), Mechano-Frostwalker (6227)
-- --------------------------------------------------------------------------------------------------

-- Fire Nova, Ice Blast and Hail Storm wait for an enemy within their radius, Flame Spray for one in melee range.
DELETE FROM `creature_spells` WHERE `entry` IN (62260, 62270);
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (6226, 6227);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 622601 AND 622799;

UPDATE `creature_template` SET `ai_name`='' WHERE `entry` IN (6226, 6227);

-- Tune Up is the short buff of the Leprous Machinesmith, not a permanent aura.
UPDATE `creature_addon` SET `auras`=NULL WHERE `guid` IN (30207, 30388);

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(62260, 'Gnomeregan - Mechano-Flamewalker',
    11970, 100, 4, 0, 0, 0,  6, 20, 14, 25, 0,  -- Fire Nova
    10733, 100, 1, 0, 0, 0,  6, 20, 11, 20, 0), -- Flame Spray
(62270, 'Gnomeregan - Mechano-Frostwalker',
    11264, 100, 4, 0, 0, 0, 17, 17, 21, 34, 0,  -- Ice Blast
    10737, 100, 4, 0, 0, 0, 16, 25, 27, 31, 0); -- Hail Storm

-- --------------------------------------------------------------------------------------------------
-- Trash: Leprous Machinesmith (6224), Leprous Technician (6222), Leprous Assistant (7603), Leprous Defender (6223)
-- --------------------------------------------------------------------------------------------------

INSERT INTO `spell_script_target` (`entry`, `type`, `targetEntry`, `conditionId`, `inverseEffectMask`, `build_min`, `build_max`) VALUES
(10732, 1, 6230, 0, 0, 0, 5875), -- Supercharge: Peacekeeper Security Suit
(10732, 1, 6232, 0, 0, 0, 5875); -- Supercharge: Arcane Nullifier X-21

DELETE FROM `creature_ai_events` WHERE `creature_id`=7603;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 760301 AND 760399;

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(760301, 7603, 0, 4, 0, 100, 0,    0,  0, 0, 0, 760301, 0, 0, 'Leprous Assistant - Call for Help on Aggro'),
(760302, 7603, 0, 4, 0,  20, 0,    0,  0, 0, 0, 760302, 0, 0, 'Leprous Assistant - Random Say on Aggro'),
(760303, 7603, 0, 8, 0, 100, 0, 9798, -1, 0, 0, 760303, 0, 0, 'Leprous Assistant - Emote on Radiation Spellhit');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(760301, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 10, 0, 0, 0, 0, 'Leprous Assistant - Call for Help'),
(760302, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 2425, 2422, 2423, 2424,  0, 0, 0, 0, 0, 'Leprous Assistant - Say Text'),
(760303, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 3367,    0,    0,    0,  0, 0, 0, 0, 0, 'Leprous Assistant - Say Text');

-- The defender shoots at range and fights in melee below 5 yards. Multi-Shot comes from the spells list on its own timer.
DELETE FROM `creature_spells` WHERE `entry`=62230;
DELETE FROM `creature_ai_events` WHERE `creature_id`=6223;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 622301 AND 622399;

UPDATE `creature_template` SET `spell_list_id`=62230 WHERE `entry`=6223;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62230, 'Gnomeregan - Leprous Defender',
    14443, 100, 1, 0, 0, 0, 11, 33, 15, 45, 0); -- Multi-Shot

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(622301, 6223, 0, 9, 0, 100, 1,    5, 30, 2000, 2700, 622301, 0, 0, 'Leprous Defender - Cast Shoot and Set Ranged Weapon Model'),
(622302, 6223, 0, 9, 0, 100, 1,    0,  5,    0,    0, 622302, 0, 0, 'Leprous Defender - Set Melee Weapon Model and Start Melee Below 5 Yards'),
(622303, 6223, 0, 8, 0, 100, 0, 9798, -1,    0,    0, 622303, 0, 0, 'Leprous Defender - Emote on Radiation Spellhit'),
(622304, 6223, 0, 7, 0, 100, 0,    0,  0,    0,    0, 622304, 0, 0, 'Leprous Defender - Set Phase 0 and Set Melee Weapon Model on Evade'),
(622305, 6223, 0, 4, 0,  10, 0,    0,  0,    0,    0, 622305, 0, 0, 'Leprous Defender - Random Say on Aggro');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(622301, 0, 0, 15, 6660, 0, 0, 0, 0, 0, 1, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Cast Spell Shoot'),
(622301, 0, 1, 51,    2, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Set Sheath State'),
(622302, 0, 0, 51,    1, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Set Sheath State'),
(622302, 0, 1, 42,    1, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Enable Melee Attack'),
(622303, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 3367,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Say Text'),
(622304, 0, 0, 44,    0, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Set Phase to 0'),
(622304, 0, 1, 51,    1, 0, 0, 0, 0, 0, 0, 0,    0,    0,    0,    0, 0, 0, 0, 0, 0, 'Leprous Defender - Set Sheath State'),
(622305, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 2425, 2424, 2423, 2422, 0, 0, 0, 0, 0, 'Leprous Defender - Say Text');

-- --------------------------------------------------------------------------------------------------
-- Trash: Peacekeeper Security Suit (6230), Arcane Nullifier X-21 (6232)
-- --------------------------------------------------------------------------------------------------

-- Mass Nullify fails without a dispellable debuff on the nullifier itself (SPELL_FAILED_NOTHING_TO_DISPEL),
-- so it only comes while the nullifier is debuffed.
DELETE FROM `creature_spells` WHERE `entry` IN (62300, 62320);
DELETE FROM `creature_ai_events` WHERE `creature_id`=6230;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 623001 AND 623099;

UPDATE `creature_template` SET `ai_name`='' WHERE `entry`=6230;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(62300, 'Gnomeregan - Peacekeeper Security Suit',
    10730, 100, 4, 0, 0, 0,  8, 24, 18, 32, 0,  -- Pacify
     6533, 100, 1, 0, 0, 0, 11, 25, 20, 25, 0), -- Net
(62320, 'Gnomeregan - Arcane Nullifier X-21',
    10831, 100, 0, 0, 0, 0, 10, 30, 20, 43, 0,  -- Reflection Field
    10832, 100, 0, 0, 0, 0, 17, 32, 24, 32, 0); -- Mass Nullify

-- --------------------------------------------------------------------------------------------------
-- Trash: Dark Iron Agent (6212), Dark Iron Land Mine (8035)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=62120;
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (6212, 8035);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 621201 AND 621299;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 803501 AND 803599;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62120, 'Gnomeregan - Dark Iron Agent',
    11802, 100, 0, 0, 0, 0, 15, 30, 21, 34, 0); -- Dark Iron Land Mine

-- The agents standing together in pairs and groups talk to each other, the patrolling and wandering ones do not.
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(425, 52, 30124, 30127, 30129, 30131, 0), -- Dark Iron Agent spawns that talk
(439, 52, 30334, 30336, 30339, 31981, 0), -- Dark Iron Agent spawns that talk
(462, 52, 31983, 31989, 31990, 33471, 0), -- Dark Iron Agent spawns that talk
(503, 52, 33490, 33499, 33500, 0, 0), -- Dark Iron Agent spawns that talk
(504, -2, 425, 439, 462, 503, 0); -- Dark Iron Agent spawns that talk

UPDATE `creature` SET `movement_type`=0, `wander_distance`=0 WHERE `guid` IN (30131, 30336, 30339, 31981);

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(621201, 6212,   0, 8, 0, 100, 0, 9798,    -1,     0,     0, 621201,      0, 0, 'Dark Iron Agent - Emote on Radiation Spellhit'),
(621202, 6212, 504, 1, 0, 100, 3, 1000, 28000, 12000, 28000, 621202, 621203, 0, 'Dark Iron Agent - Random Talk Emote OOC');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(621201, 0, 0,  0,      0, 0, 0, 0, 0, 0, 0, 0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Agent - Say Text'),
(621202, 0, 0,  1,      1, 0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Agent - Emote OneShotTalk'),
(621203, 0, 0, 39, 621201, 0, 0, 0, 0, 0, 0, 0,  100, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Agent - Start Script Exclamation and Talk');

INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(621201, 0, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Agent - Emote OneShotExclamation'),
(621201, 2, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Agent - Emote OneShotTalk');

-- The mine is a guardian of its agent: the passive root keeps it from following the agent, the stun flag from
-- turning to its victim. It counts down for 15 seconds and then explodes as soon as any hostile player is within
-- the radius of Detonation, not only its victim.
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(533, 56, 1, 10, 0, 0, 2); -- Hostile player within 10 yd of the source

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(803501, 8035, 0, 11, 0, 100, 0,     0,     0, 0, 0, 803501, 0, 0, 'Dark Iron Land Mine - Prevent Melee, Movement and Rotation and Cast Land Mine Arming on Spawn'),
(803502, 8035, 0,  0, 0, 100, 0,  2000,  2000, 0, 0, 803502, 0, 0, 'Dark Iron Land Mine - Text Emote Countdown 10 Seconds'),
(803503, 8035, 0,  0, 0, 100, 0,  8700,  8700, 0, 0, 803503, 0, 0, 'Dark Iron Land Mine - Text Emote Countdown 5 Seconds'),
(803504, 8035, 0,  0, 0, 100, 0, 15000, 15000, 0, 0, 803504, 0, 0, 'Dark Iron Land Mine - Arm Mine'),
(803505, 8035, 533, 0, 1, 100, 0,     0,     0, 0, 0, 803505, 0, 0, 'Dark Iron Land Mine - Cast Detonation and Despawn with a Hostile Player within 10 Yards (Phase 1)'),
(803506, 8035, 0,  6, 0, 100, 0,     0,     0, 0, 0, 803506, 0, 0, 'Dark Iron Land Mine - Despawn on Death'),
(803507, 8035, 0,  7, 0, 100, 0,     0,     0, 0, 0, 803507, 0, 0, 'Dark Iron Land Mine - Despawn on Evade'),
(803508, 8035, 0,  1, 0, 100, 0,  1000,  1000, 0, 0, 803507, 0, 0, 'Dark Iron Land Mine - Despawn when Out of Combat');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(803501, 0, 0, 42,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Disable Melee Attack'),
(803501, 0, 1, 43,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Disable Combat Movement'),
(803501, 0, 2,  4,    46, 262144, 1, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Add Flag 262144'),
(803501, 0, 3, 15, 11816,      2, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Cast Spell Land Mine Arming'),
(803502, 0, 0,  0,     0,      0, 0, 0, 0, 0, 0, 0, 3541, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Say Text'),
(803503, 0, 0,  0,     0,      0, 0, 0, 0, 0, 0, 0, 3542, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Say Text'),
(803504, 0, 0, 14, 11816,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Remove Aura Land Mine Arming'),
(803504, 0, 1, 44,     1,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Set Phase to 1'),
(803504, 0, 2,  0,     0,      0, 0, 0, 0, 0, 0, 0, 3543, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Say Text'),
(803505, 0, 0, 15,  4043,      3, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Cast Spell Detonation'),
(803505, 0, 1, 18,  2000,      0, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Despawn'),
(803506, 0, 0, 18,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Despawn'),
(803507, 0, 0, 18,     0,      0, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Iron Land Mine - Despawn');

-- --------------------------------------------------------------------------------------------------
-- Trash: Mechanized Guardian (6234)
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_ai_events` WHERE `creature_id`=6234;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 623401 AND 623499;

UPDATE `creature_template` SET `ai_name`='', `spell_list_id`=62340 WHERE `entry`=6234;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62340, 'Gnomeregan - Mechanized Guardian',
    11820, 100, 1, 0, 0, 0, 0, 15, 14, 23, 0); -- Electrified Net

-- --------------------------------------------------------------------------------------------------
-- Trash: Caverndeep Burrower (6206), Caverndeep Ambusher (6207), Irradiated Pillager (6329), Caverndeep Reaver (6211)
-- --------------------------------------------------------------------------------------------------

-- The burrower stops Sunder Armor while its victim has 5 stacks and resumes when they run out.
DELETE FROM `creature_ai_events` WHERE `creature_id`=6206;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 620601 AND 620699;

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(620601, 6206, 0,  4, 0, 100,  0,    0,     0,      0,      0, 620601, 0, 0, 'Caverndeep Burrower - Set Phase 1 on Aggro'),
(620602, 6206, 0,  0, 0, 100, 13,    0, 13000, 182900, 184500, 620602, 0, 0, 'Caverndeep Burrower - Cast Defensive Stance'),
(620603, 6206, 0,  0, 5, 100, 13, 3000, 20000,   6000,  14000, 620603, 0, 0, 'Caverndeep Burrower - Cast Sunder Armor (Phase 1)'),
(620604, 6206, 0, 24, 5, 100,  1, 7405,     5,   5000,   5000, 620604, 0, 0, 'Caverndeep Burrower - Set Phase 2 on Target Max Sunder Armor Aura Stack (Phase 1)'),
(620605, 6206, 0, 28, 3, 100,  1, 7405,     1,   5000,   5000, 620605, 0, 0, 'Caverndeep Burrower - Set Phase 1 on Target Missing Sunder Armor Aura Stack (Phase 2)'),
(620606, 6206, 0,  8, 0, 100,  0, 9798,    -1,      0,      0, 620606, 0, 0, 'Caverndeep Burrower - Emote on Radiation Spellhit'),
(620607, 6206, 0,  2, 0, 100,  4,   15,     0,      0,      0, 620607, 0, 0, 'Caverndeep Burrower - Flee at 15% HP'),
(620608, 6206, 0,  7, 0, 100,  0,    0,     0,      0,      0, 620608, 0, 0, 'Caverndeep Burrower - Set Phase to 0 on Evade');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(620601, 0, 0, 44,    1, 1, 0, 0, 0, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Increment Phase'),
(620602, 0, 0, 15, 7164, 1, 0, 0, 0, 0, 0, 12,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Cast Spell Defensive Stance'),
(620603, 0, 0, 15, 7405, 0, 0, 0, 0, 0, 1,  8,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Cast Spell Sunder Armor'),
(620604, 0, 0, 44,    1, 1, 0, 0, 0, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Increment Phase'),
(620605, 0, 0, 44,    1, 2, 0, 0, 0, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Decrement Phase'),
(620606, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0,  0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Say Text'),
(620607, 0, 0, 47,    0, 0, 0, 0, 0, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Flee'),
(620608, 0, 0, 44,    0, 0, 0, 0, 0, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Burrower - Set Phase to 0');

-- Backstab waits until the ambusher stands behind its victim.
DELETE FROM `creature_ai_events` WHERE `creature_id`=6207;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 620701 AND 620799;

UPDATE `creature_template` SET `spell_list_id`=62070 WHERE `entry`=6207;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62070, 'Gnomeregan - Caverndeep Ambusher',
    2590, 100, 1, 0, 0, 0, 0, 10, 3, 13, 0); -- Backstab

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(620701, 6207, 0, 8, 0, 100, 0, 9798, -1, 0, 0, 620701, 0, 0, 'Caverndeep Ambusher - Emote on Radiation Spellhit'),
(620702, 6207, 0, 2, 0, 100, 4,   15,  0, 0, 0, 620702, 0, 0, 'Caverndeep Ambusher - Flee at 15% HP');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(620701, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Ambusher - Say Text'),
(620702, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Ambusher - Flee');

DELETE FROM `creature_ai_events` WHERE `creature_id`=6329;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 632901 AND 632999;

UPDATE `creature_template` SET `auras`='9769', `spell_list_id`=63290 WHERE `entry`=6329;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(63290, 'Gnomeregan - Irradiated Pillager',
    9771, 100, 1, 0, 0, 0, 0, 2, 3, 7, 0); -- Radiation Bolt

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(632901, 6329, 0, 6, 0, 100, 0,  0, 0, 0, 0, 632901, 0, 0, 'Irradiated Pillager - Emote and Cast Radiation on Death'),
(632902, 6329, 0, 2, 0, 100, 4, 50, 0, 0, 0, 632902, 0, 0, 'Irradiated Pillager - Cast Enrage at 50% HP');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(632901, 0, 0,  0,    0, 0, 0, 0, 0, 0, 0, 0, 3131, 0, 0, 0, 0, 0, 0, 0, 0, 'Irradiated Pillager - Say Text'),
(632901, 0, 1, 15, 9798, 7, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Irradiated Pillager - Cast Spell Radiation'),
(632902, 0, 0, 15, 8269, 1, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Irradiated Pillager - Cast Spell Enrage'),
(632902, 0, 1,  0,    0, 0, 0, 0, 0, 0, 0, 0, 2384, 0, 0, 0, 0, 0, 0, 0, 0, 'Irradiated Pillager - Say Text');

DELETE FROM `creature_spells` WHERE `entry`=62110;
DELETE FROM `creature_ai_events` WHERE `creature_id`=6211;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 621101 AND 621199;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`,
    `spellId_3`, `probability_3`, `castTarget_3`, `targetParam1_3`, `targetParam2_3`, `castFlags_3`, `delayInitialMin_3`, `delayInitialMax_3`, `delayRepeatMin_3`, `delayRepeatMax_3`, `scriptId_3`) VALUES
(62110, 'Gnomeregan - Caverndeep Reaver',
    7366, 100, 0, 0, 0, 0, 1,  3, 240, 241, 0,  -- Berserker Stance
    8374, 100, 1, 0, 0, 0, 0,  7,   2,  12, 0,  -- Arcing Smash
     845, 100, 1, 0, 0, 0, 6, 28,  11,  17, 0); -- Cleave

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(621101, 6211, 0, 8, 0, 100, 0, 9798, -1, 0, 0, 621101, 0, 0, 'Caverndeep Reaver - Emote on Radiation Spellhit'),
(621102, 6211, 0, 2, 0, 100, 4,   15,  0, 0, 0, 621102, 0, 0, 'Caverndeep Reaver - Flee at 15% HP');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(621101, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Reaver - Say Text'),
(621102, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Caverndeep Reaver - Flee');

-- --------------------------------------------------------------------------------------------------
-- Trash: Irradiated Slime (6218), Corrosive Lurker (6219), Irradiated Horror (6220)
-- --------------------------------------------------------------------------------------------------

-- Corrosive Ooze and Hate to Zero proc from passive auras.
DELETE FROM `creature_spells` WHERE `entry`=62200;
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (6218, 6219, 6220);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 621801 AND 622099;

UPDATE `creature_template` SET `ai_name`='', `auras`='9460' WHERE `entry`=6219;
UPDATE `creature_template` SET `ai_name`='', `auras`='9205' WHERE `entry`=6220;

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`) VALUES
(62200, 'Gnomeregan - Irradiated Horror',
    8211, 100, 1, 0, 0, 0, 8, 19, 9, 21, 0); -- Chain Burn

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(621801, 6218, 0, 6, 0, 100, 0, 0, 0, 0, 0, 621801, 0, 0, 'Irradiated Slime - Cast Radiation Cloud on Death');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(621801, 0, 0, 15, 10341, 7, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Irradiated Slime - Cast Spell Radiation Cloud');

-- --------------------------------------------------------------------------------------------------
-- Trash: Mobile Alert System (7849)
-- --------------------------------------------------------------------------------------------------

-- The alert stops, yells three times and calls two Mechanized Sentries, then flees.
DELETE FROM `creature_ai_events` WHERE `creature_id`=7849;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 784901 AND 784999;

UPDATE `creature_template` SET `auras`='8278 8279' WHERE `entry`=7849;

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(784901, 7849, 0, 11, 0, 100, 0,    0,    0, 0, 0, 784901, 0, 0, 'Mobile Alert System - Prevent Melee and Combat Movement on Spawn'),
(784902, 7849, 0,  0, 0, 100, 0,    0,    0, 0, 0, 784902, 0, 0, 'Mobile Alert System - Yell Alert, Sound and Cast Land Mine Arming'),
(784903, 7849, 0,  0, 0, 100, 0, 3200, 3200, 0, 0, 784903, 0, 0, 'Mobile Alert System - Yell Alert'),
(784904, 7849, 0,  0, 0, 100, 0, 6500, 6500, 0, 0, 784903, 0, 0, 'Mobile Alert System - Yell Alert'),
(784905, 7849, 0,  0, 0, 100, 0, 7000, 8000, 0, 0, 784905, 0, 0, 'Mobile Alert System - Summon 2 Mechanized Sentry and Flee');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(784901, 0, 0, 42,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Disable Melee Attack'),
(784901, 0, 1, 43,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Disable Combat Movement'),
(784902, 0, 0,  0,     0,      0, 0, 0, 0, 0, 0, 0, 4142, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Say Text'),
(784902, 0, 1, 16,  5805,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Play Sound 5805'),
(784902, 0, 2, 15, 11816,      2, 0, 0, 0, 0, 0, 4,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Cast Spell Land Mine Arming'),
(784903, 0, 0,  0,     0,      0, 0, 0, 0, 0, 0, 0, 4142, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Say Text'),
(784905, 0, 0, 16,  5806,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Play Sound 5806'),
(784905, 0, 1, 10,  6233, 600000, 0, 0, 0, 0, 0, 0,    0, 0, 1, 1, 0, 0, 0, 0, 0, 'Mobile Alert System - Summon Creature Mechanized Sentry'),
(784905, 0, 2, 10,  6233, 600000, 0, 0, 0, 0, 0, 0,    0, 0, 1, 1, 0, 0, 0, 0, 0, 'Mobile Alert System - Summon Creature Mechanized Sentry'),
(784905, 0, 3, 14, 11816,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Remove Aura Land Mine Arming'),
(784905, 0, 4, 42,     1,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Enable Melee Attack'),
(784905, 0, 5, 43,     1,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Enable Combat Movement'),
(784905, 0, 6, 47,     0,      0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Mobile Alert System - Flee');

-- Six alerts patrol the halls back and forth, one per route between the levels.
-- Lower halls: out to the south end and back along the south wall.
DELETE FROM `creature_movement` WHERE `id`=30143;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30143,  1, -754.181, 572.554, -303.783, 100, 0, 0, 0),
(30143,  2, -739.957, 557.628, -303.783, 100, 0, 0, 0),
(30143,  3, -717.644, 552.36, -300.474, 100, 0, 0, 0),
(30143,  4, -694.687, 547.437, -293.879, 100, 0, 0, 0),
(30143,  5, -670.469, 540.196, -285.783, 100, 0, 0, 0),
(30143,  6, -640.771, 529.846, -273.061, 100, 0, 0, 0),
(30143,  7, -643.777, 511.738, -273.062, 100, 0, 0, 0),
(30143,  8, -640.771, 529.846, -273.061, 100, 0, 0, 0),
(30143,  9, -670.469, 540.196, -285.783, 100, 0, 0, 0),
(30143, 10, -694.687, 547.437, -293.879, 100, 0, 0, 0),
(30143, 11, -717.644, 552.36, -300.474, 100, 0, 0, 0),
(30143, 12, -739.957, 557.628, -303.783, 100, 0, 0, 0),
(30143, 13, -754.181, 572.554, -303.783, 100, 0, 0, 0),
(30143, 14, -754.067, 592.24, -303.783, 100, 0, 0, 0),
(30143, 15, -748.994, 614.791, -310.535, 100, 0, 0, 0),
(30143, 16, -741.027, 641.893, -319.187, 100, 0, 0, 0),
(30143, 17, -735.82, 670.718, -328.27, 100, 0, 0, 0),
(30143, 18, -727.032, 694.194, -330.783, 100, 0, 0, 0),
(30143, 19, -707.421, 706.391, -330.783, 100, 0, 0, 0),
(30143, 20, -684.131, 701.498, -330.962, 100, 0, 0, 0),
(30143, 21, -666.277, 697.114, -331.799, 100, 0, 0, 0),
(30143, 22, -651.783, 694.365, -328.874, 100, 0, 0, 0),
(30143, 23, -632.855, 692.141, -327.059, 100, 0, 0, 0),
(30143, 24, -637.027, 706.925, -327.056, 100, 0, 0, 0),
(30143, 25, -667.857, 715.439, -324.987, 100, 0, 0, 0),
(30143, 26, -695.022, 722.327, -318.06, 100, 0, 0, 0),
(30143, 27, -721.29, 719.67, -318.06, 100, 0, 0, 0),
(30143, 28, -739.127, 702.301, -318.06, 100, 0, 0, 0),
(30143, 29, -746.609, 687.276, -318.06, 100, 0, 0, 0),
(30143, 30, -752.096, 660.962, -309.737, 100, 0, 0, 0),
(30143, 31, -758.149, 636.062, -302.208, 100, 0, 0, 0),
(30143, 32, -766.533, 606.338, -292.413, 100, 0, 0, 0),
(30143, 33, -758.149, 636.062, -302.208, 100, 0, 0, 0),
(30143, 34, -752.096, 660.962, -309.737, 100, 0, 0, 0),
(30143, 35, -746.609, 687.276, -318.06, 100, 0, 0, 0),
(30143, 36, -739.127, 702.301, -318.06, 100, 0, 0, 0),
(30143, 37, -721.29, 719.67, -318.06, 100, 0, 0, 0),
(30143, 38, -695.022, 722.327, -318.06, 100, 0, 0, 0),
(30143, 39, -667.857, 715.439, -324.987, 100, 0, 0, 0),
(30143, 40, -637.027, 706.925, -327.056, 100, 0, 0, 0),
(30143, 41, -632.855, 692.141, -327.059, 100, 0, 0, 0),
(30143, 42, -651.783, 694.365, -328.874, 100, 0, 0, 0),
(30143, 43, -666.277, 697.114, -331.799, 100, 0, 0, 0),
(30143, 44, -684.131, 701.498, -330.962, 100, 0, 0, 0),
(30143, 45, -707.421, 706.391, -330.783, 100, 0, 0, 0),
(30143, 46, -727.032, 694.194, -330.783, 100, 0, 0, 0),
(30143, 47, -735.82, 670.718, -328.27, 100, 0, 0, 0),
(30143, 48, -741.027, 641.893, -319.187, 100, 0, 0, 0),
(30143, 49, -748.994, 614.791, -310.535, 100, 0, 0, 0),
(30143, 50, -754.067, 592.24, -303.783, 100, 0, 0, 0);

-- West side: from the -273 hall down to the -316 level and its southern end.
DELETE FROM `creature_movement` WHERE `id`=30144;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30144,  1, -769.6, 557.37, -290.46, 100, 0, 0, 0),
(30144,  2, -783.7, 546.49, -291.14, 100, 0, 0, 0),
(30144,  3, -805.69, 530.48, -297.92, 100, 0, 0, 0),
(30144,  4, -826.71, 514.31, -303.94, 100, 0, 0, 0),
(30144,  5, -831.21, 498.04, -303.94, 100, 0, 0, 0),
(30144,  6, -823.45, 481.05, -306.34, 100, 0, 0, 0),
(30144,  7, -814.45, 461.17, -308.1, 100, 0, 0, 0),
(30144,  8, -825.27, 445.55, -308.87, 100, 0, 0, 0),
(30144,  9, -849.99, 426.15, -313.39, 100, 0, 0, 0),
(30144, 10, -870.18, 411.11, -316.44, 100, 0, 0, 0),
(30144, 11, -857.43, 394.82, -316.44, 100, 0, 0, 0),
(30144, 12, -864.48, 368.4, -316.87, 100, 0, 0, 0),
(30144, 13, -858.35, 333.18, -316.43, 100, 0, 0, 0),
(30144, 14, -827.66, 323.4, -316.86, 100, 0, 0, 0),
(30144, 15, -809.36, 337.25, -316.86, 100, 0, 0, 0),
(30144, 16, -793.37, 335.17, -316.42, 100, 0, 0, 0),
(30144, 17, -809.36, 337.25, -316.86, 100, 0, 0, 0),
(30144, 18, -827.66, 323.4, -316.86, 100, 0, 0, 0),
(30144, 19, -858.35, 333.18, -316.43, 100, 0, 0, 0),
(30144, 20, -864.48, 368.4, -316.87, 100, 0, 0, 0),
(30144, 21, -857.43, 394.82, -316.44, 100, 0, 0, 0),
(30144, 22, -870.18, 411.11, -316.44, 100, 0, 0, 0),
(30144, 23, -849.99, 426.15, -313.39, 100, 0, 0, 0),
(30144, 24, -825.27, 445.55, -308.87, 100, 0, 0, 0),
(30144, 25, -814.45, 461.17, -308.1, 100, 0, 0, 0),
(30144, 26, -823.45, 481.05, -306.34, 100, 0, 0, 0),
(30144, 27, -831.21, 498.04, -303.94, 100, 0, 0, 0),
(30144, 28, -826.71, 514.31, -303.94, 100, 0, 0, 0),
(30144, 29, -805.69, 530.48, -297.92, 100, 0, 0, 0),
(30144, 30, -783.7, 546.49, -291.14, 100, 0, 0, 0),
(30144, 31, -769.6, 557.37, -290.46, 100, 0, 0, 0),
(30144, 32, -751.1, 546.15, -291.06, 100, 0, 0, 0),
(30144, 33, -721.44, 535.22, -287.53, 100, 0, 0, 0),
(30144, 34, -694.2, 531.08, -279.22, 100, 0, 0, 0),
(30144, 35, -661.89, 522.19, -273.06, 100, 0, 0, 0),
(30144, 36, -694.2, 531.08, -279.22, 100, 0, 0, 0),
(30144, 37, -721.44, 535.22, -287.53, 100, 0, 0, 0),
(30144, 38, -751.1, 546.15, -291.06, 100, 0, 0, 0);

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2727, 7849, 0, 0, 0, 0, 90, -445.317, 207.375, -207.823, 1.58319, 7200, 7200, 0, 100, 0, 2, 0, 0, 0, 10),
(2728, 7849, 0, 0, 0, 0, 90, -428.07, 223.9, -211.54, 1.70511, 7200, 7200, 0, 100, 0, 2, 0, 0, 0, 10),
(2729, 7849, 0, 0, 0, 0, 90, -655.13, 427.08, -273.06, 0.57646, 7200, 7200, 0, 100, 0, 2, 0, 0, 0, 10);

-- -207 corridor and the east side of the -230 ring.
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2727,  1, -445.727, 240.449, -207.96, 100, 0, 0, 0),
(2727,  2, -452.575, 254.154, -207.934, 100, 0, 0, 0),
(2727,  3, -470.16, 262.695, -207.917, 100, 0, 0, 0),
(2727,  4, -513.443, 262.288, -207.904, 100, 0, 0, 0),
(2727,  5, -546.6, 275.132, -207.88, 100, 0, 0, 0),
(2727,  6, -561.003, 309.061, -213.367, 100, 0, 0, 0),
(2727,  7, -559.208, 348.035, -226.04, 100, 0, 0, 0),
(2727,  8, -552.732, 385.997, -231.667, 100, 0, 0, 0),
(2727,  9, -546.476, 411.262, -230.601, 100, 0, 0, 0),
(2727, 10, -517.223, 411.91, -230.601, 100, 0, 0, 0),
(2727, 11, -489.928, 432.148, -230.601, 100, 0, 0, 0),
(2727, 12, -466.543, 462.255, -230.601, 100, 0, 0, 0),
(2727, 13, -455.236, 500.509, -230.601, 100, 0, 0, 0),
(2727, 14, -462.632, 545.029, -230.601, 100, 0, 0, 0),
(2727, 15, -485.715, 575.266, -230.601, 100, 0, 0, 0),
(2727, 16, -527.179, 599.641, -230.601, 100, 0, 0, 0),
(2727, 17, -544.401, 593.652, -230.601, 100, 0, 0, 0),
(2727, 18, -569.65, 599.277, -230.601, 100, 0, 0, 0),
(2727, 19, -607.075, 581.481, -230.601, 100, 0, 0, 0),
(2727, 20, -632.904, 554.956, -230.601, 100, 0, 0, 0),
(2727, 21, -645.848, 527.711, -230.601, 100, 0, 0, 0),
(2727, 22, -650.649, 489.373, -230.601, 100, 0, 0, 0),
(2727, 23, -645.848, 527.711, -230.601, 100, 0, 0, 0),
(2727, 24, -632.904, 554.956, -230.601, 100, 0, 0, 0),
(2727, 25, -607.075, 581.481, -230.601, 100, 0, 0, 0),
(2727, 26, -569.65, 599.277, -230.601, 100, 0, 0, 0),
(2727, 27, -544.401, 593.652, -230.601, 100, 0, 0, 0),
(2727, 28, -527.179, 599.641, -230.601, 100, 0, 0, 0),
(2727, 29, -485.715, 575.266, -230.601, 100, 0, 0, 0),
(2727, 30, -462.632, 545.029, -230.601, 100, 0, 0, 0),
(2727, 31, -455.176, 500.711, -230.601, 100, 0, 0, 0),
(2727, 32, -466.543, 462.255, -230.601, 100, 0, 0, 0),
(2727, 33, -489.928, 432.148, -230.601, 100, 0, 0, 0),
(2727, 34, -517.223, 411.91, -230.601, 100, 0, 0, 0),
(2727, 35, -546.476, 411.262, -230.601, 100, 0, 0, 0),
(2727, 36, -552.732, 385.997, -231.667, 100, 0, 0, 0),
(2727, 37, -559.208, 348.035, -226.04, 100, 0, 0, 0),
(2727, 38, -561.003, 309.061, -213.367, 100, 0, 0, 0),
(2727, 39, -547.065, 275.352, -207.906, 100, 0, 0, 0),
(2727, 40, -513.443, 262.288, -207.904, 100, 0, 0, 0),
(2727, 41, -470.218, 262.723, -207.937, 100, 0, 0, 0),
(2727, 42, -452.575, 254.154, -207.934, 100, 0, 0, 0),
(2727, 43, -445.727, 240.449, -207.96, 100, 0, 0, 0),
(2727, 44, -446.388, 214.34, -207.907, 100, 0, 0, 0);

-- -211 corridor, the west side of the -230 ring and the ramp down to -255.
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2728,  1, -428.07, 223.9, -211.54, 100, 0, 0, 0),
(2728,  2, -431.19, 246.99, -211.54, 100, 0, 0, 0),
(2728,  3, -440.88, 269.02, -211.55, 100, 0, 0, 0),
(2728,  4, -475.95, 280.36, -211.54, 100, 0, 0, 0),
(2728,  5, -512.94, 280.81, -211.55, 100, 0, 0, 0),
(2728,  6, -536.89, 291.76, -211.84, 100, 0, 0, 0),
(2728,  7, -542.71, 326.15, -222.06, 100, 0, 0, 0),
(2728,  8, -539.8, 373.24, -231.5, 100, 0, 0, 0),
(2728,  9, -560.42, 409.97, -230.6, 100, 0, 0, 0),
(2728, 10, -597.5, 426.28, -230.6, 100, 0, 0, 0),
(2728, 11, -626.97, 444.7, -230.6, 100, 0, 0, 0),
(2728, 12, -654.4, 418.57, -230.64, 100, 0, 0, 0),
(2728, 13, -634.35, 394.74, -238.96, 100, 0, 0, 0),
(2728, 14, -617.44, 370.37, -247.27, 100, 0, 0, 0),
(2728, 15, -640.04, 352.38, -255.58, 100, 0, 0, 0),
(2728, 16, -617.44, 370.37, -247.27, 100, 0, 0, 0),
(2728, 17, -634.35, 394.74, -238.96, 100, 0, 0, 0),
(2728, 18, -654.4, 418.57, -230.64, 100, 0, 0, 0),
(2728, 19, -626.97, 444.7, -230.6, 100, 0, 0, 0),
(2728, 20, -597.5, 426.28, -230.6, 100, 0, 0, 0),
(2728, 21, -560.42, 409.97, -230.6, 100, 0, 0, 0),
(2728, 22, -539.8, 373.24, -231.5, 100, 0, 0, 0),
(2728, 23, -542.71, 326.15, -222.06, 100, 0, 0, 0),
(2728, 24, -536.89, 291.76, -211.84, 100, 0, 0, 0),
(2728, 25, -512.94, 280.81, -211.55, 100, 0, 0, 0),
(2728, 26, -475.95, 280.36, -211.54, 100, 0, 0, 0),
(2728, 27, -440.88, 269.02, -211.55, 100, 0, 0, 0),
(2728, 28, -431.19, 246.99, -211.54, 100, 0, 0, 0);

-- East hall on the -273 level.
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2729,  1, -655.13, 427.08, -273.06, 100, 0, 0, 0),
(2729,  2, -624.92, 446.72, -273.06, 100, 0, 0, 0),
(2729,  3, -593.79, 469.56, -273.08, 100, 0, 0, 0),
(2729,  4, -560.35, 471.89, -273.07, 100, 0, 0, 0),
(2729,  5, -527.51, 471.69, -273.07, 100, 0, 0, 0),
(2729,  6, -517.94, 510.32, -273.07, 100, 0, 0, 0),
(2729,  7, -539.32, 539.59, -273.08, 100, 0, 0, 0),
(2729,  8, -577.4, 524.33, -273.07, 100, 0, 0, 0),
(2729,  9, -539.32, 539.59, -273.08, 100, 0, 0, 0),
(2729, 10, -517.94, 510.32, -273.07, 100, 0, 0, 0),
(2729, 11, -527.51, 471.69, -273.07, 100, 0, 0, 0),
(2729, 12, -560.35, 471.89, -273.07, 100, 0, 0, 0),
(2729, 13, -593.79, 469.56, -273.08, 100, 0, 0, 0),
(2729, 14, -624.92, 446.72, -273.06, 100, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Gameobjects
-- --------------------------------------------------------------------------------------------------

-- Artificial Extrapolator: 70 of the 92 spots are filled.
UPDATE `pool_template` SET `max_limit`=70 WHERE `entry`=251;

-- Large Iron Bound Chest / Large Solid Chest: one chest per area.
-- The Hall of Gears chest always spawns, the Dormitory and the Engineering Labs each get one of their spots.
DELETE FROM `pool_pool` WHERE `pool_id` IN (2767, 2769, 2770) AND `mother_pool`=2773;
UPDATE `pool_template` SET `max_limit`=1, `description`='Gnomeregan (The Dormitory) - Iron Bound Chest / Large Solid Chest (Master Pool)' WHERE `entry`=2773;
INSERT INTO `pool_template` (`entry`, `max_limit`, `description`, `flags`, `instance`, `patch_min`, `patch_max`) VALUES
(1112, 1, 'Gnomeregan (Engineering Labs) - Iron Bound Chest / Large Solid Chest (Master Pool)', 0, 0, 0, 10);
INSERT INTO `pool_pool` (`pool_id`, `mother_pool`, `chance`, `description`, `flags`) VALUES
(2767, 1112, 0, 'Large Iron Bound Chest / Large Solid Chest - Gnomeregan', 0),
(2770, 1112, 0, 'Large Iron Bound Chest / Large Solid Chest - Gnomeregan', 0);

-- The Sparklematic 5200 works on use: it plays its animation and cannot be used for 10 seconds.
INSERT INTO `gameobject_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(32384,  0, 0, 89, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Play Custom Anim 0'),
(32384,  0, 1,  4, 9, 16, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Not Interactable'),
(32384, 10, 0,  4, 9, 16, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Interactable'),
(32385,  0, 0, 89, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Play Custom Anim 0'),
(32385,  0, 1,  4, 9, 16, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Not Interactable'),
(32385, 10, 0,  4, 9, 16, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Interactable'),
(32386,  0, 0, 89, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Play Custom Anim 0'),
(32386,  0, 1,  4, 9, 16, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Not Interactable'),
(32386, 10, 0,  4, 9, 16, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'The Sparklematic 5200 - Make Interactable');

-- Matrix Punchograph 3005-D
UPDATE `gossip_menu_option` SET `option_text`='Acquire high level data card.', `option_broadcast_text`=4003 WHERE `menu_id`=1050 AND `id`=1;

-- --------------------------------------------------------------------------------------------------
-- Quest: A Fine Mess (2904) - Kernobee (7850), Alarm-a-bomb 2600 (7897)
-- --------------------------------------------------------------------------------------------------

-- Kernobee lies on every spot of his pool.
INSERT INTO `creature_addon` (`guid`, `patch`, `display_id`, `mount_display_id`, `equipment_id`, `stand_state`, `sheath_state`, `emote_state`, `auras`) VALUES
(301711, 0, 0, -1, -1, 7, 1, 0, NULL),
(301712, 0, 0, -1, -1, 7, 1, 0, NULL),
(301713, 0, 0, -1, -1, 7, 1, 0, NULL),
(301714, 0, 0, -1, -1, 7, 1, 0, NULL),
(301715, 0, 0, -1, -1, 7, 1, 0, NULL),
(301716, 0, 0, -1, -1, 7, 1, 0, NULL),
(301717, 0, 0, -1, -1, 7, 1, 0, NULL);

-- The escort runs as map event 7850 until Kernobee sees the exit. Then the bomb starts its self-destruct
-- countdown, map event 7897 with a time limit of 20 seconds, which ends at the exit. Both fail when Kernobee or
-- the player dies or the player is more than 80 yd away (condition 6303).
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(399, 54, -391, 42, -155, 10, 2), -- Source is within 10 yd of the point where Kernobee sees the exit
(401, 54, -331, -3, -153, 5, 2), -- Source is within 5 yd of the Clockwerk Run exit
(413, 36, 7850, 0, 0, 0, 0); -- Map event 7850 (Kernobee escort) is active

UPDATE `creature_template` SET `script_name`='' WHERE `entry`=7850;
UPDATE `quest_template` SET `StartScript`=2904 WHERE `entry`=2904;

INSERT INTO `quest_start_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(2904,  0, 0, 61, 7850, 3600, 0, 0,    0,   0,  0, 0,  399, 785001, 6303, 785004, 0, 0, 0, 0,        0, 'A Fine Mess: Kernobee - Start Map Event Escort'),
(2904,  0, 1, 28,    0,    0, 0, 0,    0,   0,  0, 0,    0,      0,    0,      0, 0, 0, 0, 0,        0, 'A Fine Mess: Kernobee - Set Stand State to UNIT_STAND_STATE_STAND'),
(2904,  2, 0, 22,  290,    1, 0, 0,    0,   0,  0, 0,    0,      0,    0,      0, 0, 0, 0, 0,      413, 'A Fine Mess: Kernobee - Set Faction Escortee until Respawn'),
(2904,  2, 1,  4,  147,    2, 2, 0,    0,   0,  0, 0,    0,      0,    0,      0, 0, 0, 0, 0,      413, 'A Fine Mess: Kernobee - Remove Npc Flag Questgiver'),
(2904,  3, 0,  0,    0,    0, 0, 0,    0,   0,  0, 0, 3881,      0,    0,      0, 0, 0, 0, 0,      413, 'A Fine Mess: Kernobee - Say Text'),
(2904,  5, 0, 93,    1,    0, 0, 0,    0,   0,  0, 0,    0,      0,    0,      0, 0, 0, 0, 0,      413, 'A Fine Mess: Kernobee - Follow Player'),
(2904, 10, 0,  0,    1,    0, 0, 0, 7897, 200, 10, 2, 3927,      0,    0,      0, 0, 0, 0, 0,      413, 'A Fine Mess: Alarm-a-bomb 2600 - Yell Text'),
(2904, 10, 1, 20,   15,    0, 0, 1, 7897, 200, 10, 2,    0,      0,    0,      0, 1, 0, 0, 1.5708, 413, 'A Fine Mess: Alarm-a-bomb 2600 - Follow Kernobee');

-- Kernobee sees the exit.
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(785001, 0, 0, 61, 7897,   20, 0, 0,    0,   0,  0,  0,   401, 785002, 6303, 785003, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Start Map Event Self-Destruct Countdown'),
(785001, 0, 1,  4,   46,  512, 2, 0,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Remove Immune to NPC Flag'),
(785001, 0, 2,  0,    0,    0, 0, 0,    0,   0,  0,  0,  3948,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Say Text'),
(785001, 1, 0,  0,    0,    0, 0, 0, 7897,  50, 10, 18,  3949,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Say Text');

-- Kernobee reaches the exit.
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(785002, 0, 0, 15, 11481,   0, 0, 0, 7897,  50, 10, 22,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Cast TWEEP'),
(785002, 0, 1, 18,  200,    0, 0, 0, 7897,  50, 10, 18,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Despawn'),
(785002, 0, 2,  0,    2,    0, 0, 0,    0,   0,  0,  0,   577,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Text Emote'),
(785002, 0, 3,  0,    0,    0, 0, 0,    0,   0,  0,  0,  3929,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Say Text'),
(785002, 0, 4,  7, 2904,   80, 1, 0,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Player - Complete Quest A Fine Mess for the Group'),
(785002, 0, 5, 93,    0,    0, 0, 0,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Stop Following'),
(785002, 0, 6, 20,    0,    0, 0, 1,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Move Idle'),
(785002, 2, 0,  0,    2,    0, 0, 0,    0,   0,  0,  0,  3930,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Text Emote'),
(785002, 3, 0, 18,    0,    0, 0, 0,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Despawn');

-- The countdown ran out or the escort failed after Kernobee saw the exit: the bomb explodes and kills him.
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(785003, 0, 0, 15, 27745,   2, 0, 0, 7897,  50, 10, 18,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Cast Explosion'),
(785003, 0, 1, 48,  100,    1, 0, 0, 7897,  50, 10, 18,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Kill Kernobee'),
(785003, 0, 2, 70, 2904,    0, 0, 0,    0,   0,  0, 16,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Player - Fail Quest A Fine Mess'),
(785003, 0, 3, 18,  200,    0, 0, 0, 7897,  50, 10, 18,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Despawn');

-- The escort failed before Kernobee saw the exit: both go back to their spawn.
INSERT INTO `generic_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(785004, 0, 0, 70, 2904,    0, 0, 0,    0,   0,  0, 16,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Player - Fail Quest A Fine Mess'),
(785004, 0, 1, 71,    1,    0, 0, 0, 7897, 200, 10, 18,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Alarm-a-bomb 2600 - Respawn'),
(785004, 0, 2, 71,    1,    0, 0, 0,    0,   0,  0,  0,     0,      0,    0,      0, 0, 0, 0, 0, 0, 'A Fine Mess: Kernobee - Respawn');

-- The bomb walks its loop and waits a moment at both ends until Kernobee calls it.
DELETE FROM `creature_movement` WHERE `id`=30134;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30134,  1, -570.78, 128.66, -202.14, 100, 1000, 0, 0),
(30134,  2, -574.92, 96.98, -201.56, 100, 0, 0, 0),
(30134,  3, -563.1, 77.2, -203.55, 100, 0, 0, 0),
(30134,  4, -554.81, 75.15, -201.73, 100, 1000, 0, 0),
(30134,  5, -574.92, 96.98, -201.56, 100, 0, 0, 0),
(30134,  6, -574.49, 113.33, -201.83, 100, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Instance-wide: spawns
-- --------------------------------------------------------------------------------------------------

-- Troggs, slimes, nullifiers / guardians, walkers and holdouts spawn as a random member of their family.
-- Slime and holdout spots stored with mana 0 get 100, their families include mana users.
UPDATE `creature` SET `id`=6206, `id2`=6211, `id3`=6329 WHERE `guid` IN (30155, 30159, 30161, 30162, 30163, 30164, 30268, 30270, 30271, 30272, 30273, 30274, 30276, 30342, 30344, 30345, 30348, 30349, 30351, 30352, 31992, 31996, 31998, 31999, 33475, 33476, 33477, 33478, 33480);
UPDATE `creature` SET `id`=6206, `id2`=6329, `id3`=0 WHERE `guid` IN (30219, 30220, 30221, 30222, 30223, 30224, 30225, 30226, 30227, 30228, 30269, 30277, 30311, 30312, 30313, 30314, 30315, 30316, 30317, 30318, 30319, 30346, 30394, 30395, 30396, 30397, 30398, 30399, 30400, 31796, 31797, 31944, 31995, 33447, 33448, 33449, 33450, 33451, 33452, 33453);
UPDATE `creature` SET `id`=6206, `id2`=6211, `id3`=0 WHERE `guid` IN (30156, 30158, 30343, 31993, 31997, 32000, 33474, 33479);
UPDATE `creature` SET `id`=6211, `id2`=6329, `id3`=0 WHERE `guid` IN (30157, 30160, 30275, 30350, 31991, 31994);
UPDATE `creature` SET `id`=6218, `id2`=6219, `id3`=6220, `mana_percent`=100 WHERE `guid` IN (30145, 30146, 30147, 30148, 30149, 30150, 30151, 30152, 30153, 30154, 30259, 30260, 30261, 30262, 30263, 30264, 30265, 30267);
UPDATE `creature` SET `id`=6232, `id2`=6234, `id3`=0 WHERE `guid` IN (30123, 30126, 30128, 30130, 30253, 30254, 30255, 30256, 30258, 30332, 30335, 30337, 30338, 30340, 31984, 31986, 31987, 31988, 33456, 33460, 33472, 33489, 33492, 33496);
UPDATE `creature` SET `id`=6226, `id2`=6227, `id3`=0 WHERE `guid` IN (30193, 30207, 30302, 30304, 30305, 30307, 30309, 30384, 30385, 30386, 30388, 30390, 30391, 30392, 33445, 33487);
UPDATE `creature` SET `id`=6391, `id2`=6392, `id3`=6407, `mana_percent`=100 WHERE `guid` IN (30231, 30232, 30236, 30238, 30324);
UPDATE `creature` SET `id`=6391, `id2`=6407, `id3`=0 WHERE `guid` IN (30230);
UPDATE `creature` SET `id`=6392, `id2`=6407, `id3`=0 WHERE `guid` IN (30234);

-- Power Word: Fortitude belongs to the medic, not to the spots a medic can spawn on.
UPDATE `creature_template` SET `auras`='13864' WHERE `entry`=6392;
UPDATE `creature_addon` SET `auras`=NULL WHERE `guid` IN (30232, 30234, 30236, 30323);

-- A standing Arcane Nullifier X-21 / Mechanized Guardian missing in the base.
INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2726, 6232, 6234, 0, 0, 0, 90, -674.76, 554.05, -273.43, 2.88, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10);

-- --------------------------------------------------------------------------------------------------
-- Instance-wide: packs
-- --------------------------------------------------------------------------------------------------

-- Pack members aggro together, neighbours outside the pack stay out of the fight.
INSERT INTO `creature_groups` (`leader_guid`, `member_guid`, `dist`, `angle`, `flags`) VALUES
(17971, 30326, 0, 0, 2),
(30114, 30248, 0, 0, 2),
(30115, 30118, 0, 0, 2),
(30119, 30243, 0, 0, 2),
(30122, 30130, 0, 0, 2),
(30122, 30251, 0, 0, 2),
(30122, 30257, 0, 0, 2),
(30122, 30332, 0, 0, 2),
(30122, 31982, 0, 0, 2),
(30122, 33495, 0, 0, 2),
(30124, 33471, 0, 0, 2),
(30125, 30253, 0, 0, 2),
(30125, 30256, 0, 0, 2),
(30127, 30129, 0, 0, 2),
(30128, 33497, 0, 0, 2),
(30155, 30164, 0, 0, 2),
(30158, 30268, 0, 0, 2),
(30158, 31999, 0, 0, 2),
(30160, 33480, 0, 0, 2),
(30162, 31998, 0, 0, 2),
(30166, 30167, 0, 0, 2),
(30166, 30168, 0, 0, 2),
(30166, 30169, 0, 0, 2),
(30166, 30170, 0, 0, 2),
(30174, 30185, 0, 0, 2),
(30175, 30176, 0, 0, 2),
(30175, 30177, 0, 0, 2),
(30175, 30178, 0, 0, 2),
(30179, 30294, 0, 0, 2),
(30180, 30181, 0, 0, 2),
(30180, 30182, 0, 0, 2),
(30180, 30183, 0, 0, 2),
(30180, 30184, 0, 0, 2),
(30187, 30188, 0, 0, 2),
(30187, 30189, 0, 0, 2),
(30187, 30190, 0, 0, 2),
(30187, 30191, 0, 0, 2),
(30192, 30204, 0, 0, 2),
(30192, 30307, 0, 0, 2),
(30194, 30195, 0, 0, 2),
(30194, 30196, 0, 0, 2),
(30194, 30197, 0, 0, 2),
(30194, 30198, 0, 0, 2),
(30199, 30200, 0, 0, 2),
(30199, 30201, 0, 0, 2),
(30199, 30202, 0, 0, 2),
(30199, 30203, 0, 0, 2),
(30206, 30303, 0, 0, 2),
(30206, 30309, 0, 0, 2),
(30206, 33432, 0, 0, 2),
(30208, 30209, 0, 0, 2),
(30208, 30210, 0, 0, 2),
(30208, 30211, 0, 0, 2),
(30208, 30212, 0, 0, 2),
(30220, 30224, 0, 0, 2),
(30220, 30311, 0, 0, 2),
(30249, 31990, 0, 0, 2),
(30249, 33500, 0, 0, 2),
(30252, 33456, 0, 0, 2),
(30254, 33473, 0, 0, 2),
(30258, 30333, 0, 0, 2),
(30270, 30274, 0, 0, 2),
(30273, 30275, 0, 0, 2),
(30276, 31993, 0, 0, 2),
(30280, 30281, 0, 0, 2),
(30280, 30282, 0, 0, 2),
(30280, 30283, 0, 0, 2),
(30280, 30284, 0, 0, 2),
(30288, 30289, 0, 0, 2),
(30288, 30290, 0, 0, 2),
(30288, 30291, 0, 0, 2),
(30288, 30292, 0, 0, 2),
(30297, 30298, 0, 0, 2),
(30297, 30299, 0, 0, 2),
(30297, 30300, 0, 0, 2),
(30297, 30301, 0, 0, 2),
(30304, 33488, 0, 0, 2),
(30312, 30399, 0, 0, 2),
(30334, 31983, 0, 0, 2),
(30334, 33490, 0, 0, 2),
(30339, 31981, 0, 0, 2),
(30339, 31987, 0, 0, 2),
(30340, 33494, 0, 0, 2),
(30342, 31992, 0, 0, 2),
(30342, 32000, 0, 0, 2),
(30342, 33478, 0, 0, 2),
(30343, 30349, 0, 0, 2),
(30343, 31991, 0, 0, 2),
(30345, 30348, 0, 0, 2),
(30346, 33474, 0, 0, 2),
(30351, 31996, 0, 0, 2),
(30352, 31995, 0, 0, 2),
(30353, 30354, 0, 0, 2),
(30353, 30355, 0, 0, 2),
(30353, 30356, 0, 0, 2),
(30353, 30357, 0, 0, 2),
(30360, 30361, 0, 0, 2),
(30360, 30362, 0, 0, 2),
(30360, 30363, 0, 0, 2),
(30360, 30364, 0, 0, 2),
(30373, 30374, 0, 0, 2),
(30373, 30375, 0, 0, 2),
(30373, 30376, 0, 0, 2),
(30373, 30377, 0, 0, 2),
(30378, 30379, 0, 0, 2),
(30378, 30380, 0, 0, 2),
(30378, 30381, 0, 0, 2),
(30378, 30382, 0, 0, 2),
(30388, 30393, 0, 0, 2),
(31988, 33454, 0, 0, 2),
(31988, 33472, 0, 0, 2),
(32014, 32103, 0, 0, 2),
(32014, 32104, 0, 0, 2),
(32014, 33390, 0, 0, 2),
(32014, 33395, 0, 0, 2),
(33396, 33397, 0, 0, 2),
(33396, 33398, 0, 0, 2),
(33396, 33399, 0, 0, 2),
(33396, 33400, 0, 0, 2),
(33403, 33404, 0, 0, 2),
(33403, 33405, 0, 0, 2),
(33421, 33422, 0, 0, 2),
(33423, 33426, 0, 0, 2),
(33423, 33427, 0, 0, 2),
(33423, 33428, 0, 0, 2),
(33423, 33429, 0, 0, 2),
(33433, 33434, 0, 0, 2),
(33433, 33435, 0, 0, 2),
(33433, 33436, 0, 0, 2),
(33433, 33437, 0, 0, 2),
(33438, 33439, 0, 0, 2),
(33438, 33440, 0, 0, 2),
(33438, 33441, 0, 0, 2),
(33438, 33442, 0, 0, 2),
(33481, 33482, 0, 0, 2),
(33481, 33483, 0, 0, 2),
(33481, 33484, 0, 0, 2),
(33481, 33485, 0, 0, 2);

-- --------------------------------------------------------------------------------------------------
-- Instance-wide: patrols
-- --------------------------------------------------------------------------------------------------

-- The two walkers of the -272 ring patrol one half of it each.
UPDATE `creature` SET `position_x`=-894.059, `position_y`=405.467, `position_z`=-272.559, `orientation`=1.41748 WHERE `guid`=30391;
DELETE FROM `creature_movement` WHERE `id`=30391;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30391, 1, -892.144, 417.863, -272.596, 100, 0, 0, 0),
(30391, 2, -887.644, 428.286, -272.596, 100, 0, 0, 0),
(30391, 3, -877.645, 432.046, -272.596, 100, 0, 0, 0),
(30391, 4, -849.31, 428.242, -272.596, 100, 0, 0, 0),
(30391, 5, -821.944, 424.947, -272.6, 100, 0, 0, 0),
(30391, 6, -800.988, 421.857, -272.578, 100, 0, 0, 0),
(30391, 7, -787.423, 420.047, -272.578, 100, 0, 0, 0),
(30391, 8, -773.025, 418.074, -272.578, 100, 0, 0, 0),
(30391, 9, -787.423, 420.047, -272.578, 100, 0, 0, 0),
(30391, 10, -800.988, 421.857, -272.578, 100, 0, 0, 0),
(30391, 11, -821.944, 424.947, -272.6, 100, 0, 0, 0),
(30391, 12, -849.31, 428.242, -272.596, 100, 0, 0, 0),
(30391, 13, -877.379, 432.146, -272.596, 100, 0, 0, 0),
(30391, 14, -887.644, 428.286, -272.596, 100, 0, 0, 0),
(30391, 15, -892.144, 417.863, -272.596, 100, 0, 0, 0),
(30391, 16, -895.899, 393.509, -272.596, 100, 0, 0, 0);

UPDATE `creature` SET `position_x`=-904.221, `position_y`=336.922, `position_z`=-272.596, `orientation`=4.5847 WHERE `guid`=30305;
DELETE FROM `creature_movement` WHERE `id`=30305;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30305, 1, -907.352, 312.535, -272.596, 100, 0, 0, 0),
(30305, 2, -899.083, 298.981, -272.596, 100, 0, 0, 0),
(30305, 3, -864.204, 293.002, -272.596, 100, 0, 0, 0),
(30305, 4, -840.268, 288.796, -272.606, 100, 0, 0, 0),
(30305, 5, -819.072, 286.823, -272.596, 100, 0, 0, 0),
(30305, 6, -790.825, 282.736, -272.596, 100, 0, 0, 0),
(30305, 7, -819.072, 286.823, -272.596, 100, 0, 0, 0),
(30305, 8, -840.268, 288.796, -272.606, 100, 0, 0, 0),
(30305, 9, -864.204, 293.002, -272.596, 100, 0, 0, 0),
(30305, 10, -899.083, 298.981, -272.596, 100, 0, 0, 0),
(30305, 11, -907.352, 312.535, -272.596, 100, 0, 0, 0),
(30305, 12, -902.419, 343.376, -272.596, 100, 0, 0, 0);

-- Two Leprous Assistant packs missing in the base patrol the east hall and the -316 level in formation.
INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2730, 7603, 0, 0, 0, 0, 90, -579.37, 468.14, -273.08, 0.55, 7200, 7200, 0, 100, 100, 2, 1, 0, 0, 10),
(2731, 7603, 0, 0, 0, 0, 90, -580.984, 467.103, -273.08, 0.55, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2732, 7603, 0, 0, 0, 0, 90, -582.066, 468.868, -273.08, 0.55, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2733, 7603, 0, 0, 0, 0, 90, -582.646, 466.084, -273.08, 0.55, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2734, 6222, 6233, 0, 0, 0, 90, -579.921, 465.371, -273.08, 0.55, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2735, 7603, 0, 0, 0, 0, 90, -804.24, 371.6, -316.87, 2.654, 7200, 7200, 0, 100, 100, 2, 1, 0, 0, 10),
(2747, 7603, 0, 0, 0, 0, 90, -802.527, 370.738, -316.87, 2.654, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2748, 7603, 0, 0, 0, 0, 90, -803.496, 368.908, -316.87, 2.654, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2749, 7603, 0, 0, 0, 0, 90, -800.804, 369.825, -316.87, 2.654, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10),
(2750, 6233, 0, 0, 0, 0, 90, -801.575, 372.534, -316.87, 2.654, 7200, 7200, 0, 100, 100, 0, 0, 0, 0, 10);

INSERT INTO `creature_groups` (`leader_guid`, `member_guid`, `dist`, `angle`, `flags`) VALUES
(2730, 2731, 1.91798, 3.16248, 15),
(2730, 2732, 2.79247, 2.32772, 15),
(2730, 2733, 3.86772, 3.15194, 15),
(2730, 2734, 2.82354, 3.96581, 15),
(2735, 2747, 1.91798, 3.16248, 15),
(2735, 2748, 2.79247, 2.32772, 15),
(2735, 2749, 3.86772, 3.15194, 15),
(2735, 2750, 2.82354, 3.96581, 15);

INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2730, 1, -579.37, 468.14, -273.08, 100, 0, 0, 0),
(2730, 2, -565.51, 476.64, -273.07, 100, 0, 0, 0),
(2730, 3, -544.14, 453.17, -273.08, 100, 0, 0, 0),
(2730, 4, -538.81, 447, -273.09, 100, 0, 0, 0),
(2730, 5, -534.92, 473.9, -273.07, 100, 0, 0, 0),
(2730, 6, -502.71, 474.83, -273.08, 100, 0, 0, 0),
(2730, 7, -499.7, 474.91, -273.08, 100, 0, 0, 0),
(2730, 8, -514.17, 500.54, -273.07, 100, 0, 0, 0),
(2730, 9, -513.92, 503.88, -273.07, 100, 0, 0, 0),
(2730, 10, -495.79, 530.73, -273.08, 100, 0, 0, 0),
(2730, 11, -523.58, 527.18, -273.07, 100, 0, 0, 0),
(2730, 12, -525.63, 529.27, -273.07, 100, 0, 0, 0),
(2730, 13, -535.81, 560.42, -273.08, 100, 0, 0, 0),
(2730, 14, -553.09, 541.98, -273.08, 100, 0, 0, 0),
(2730, 15, -556.48, 541.17, -273.07, 100, 0, 0, 0),
(2730, 16, -588.4, 549.97, -273.08, 100, 0, 0, 0),
(2730, 17, -574.66, 525.01, -273.07, 100, 0, 0, 0),
(2730, 18, -600.38, 509.13, -273.06, 100, 0, 0, 0),
(2730, 19, -609.39, 502.91, -273.06, 100, 0, 0, 0),
(2730, 20, -582.51, 499.77, -273.06, 100, 0, 0, 0),
(2730, 21, -587.52, 469.3, -273.08, 100, 0, 0, 0),
(2730, 22, -588.91, 462.19, -273.08, 100, 0, 0, 0);

INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2735, 1, -804.24, 371.6, -316.87, 100, 0, 0, 0),
(2735, 2, -808.77, 374, -316.87, 100, 0, 0, 0),
(2735, 3, -814.24, 372.37, -316.87, 100, 0, 0, 0),
(2735, 4, -838.97, 384.43, -316.87, 100, 0, 0, 0),
(2735, 5, -851.07, 385.86, -316.87, 100, 0, 0, 0),
(2735, 6, -855.77, 388.4, -316.43, 100, 0, 0, 0),
(2735, 7, -871.41, 408.01, -316.44, 100, 0, 0, 0),
(2735, 8, -866.38, 407.95, -316.44, 100, 0, 0, 0),
(2735, 9, -854.1, 389.18, -316.43, 100, 0, 0, 0),
(2735, 10, -855.11, 385.2, -316.43, 100, 0, 0, 0),
(2735, 11, -862.67, 358.33, -316.87, 100, 0, 0, 0),
(2735, 12, -865.02, 351.44, -316.87, 100, 0, 0, 0),
(2735, 13, -860.38, 336.26, -316.43, 100, 0, 0, 0),
(2735, 14, -858.34, 315.88, -316.41, 100, 0, 0, 0),
(2735, 15, -865.86, 329.2, -316.43, 100, 0, 0, 0),
(2735, 16, -877.93, 350.94, -316.43, 100, 0, 0, 0),
(2735, 17, -876.48, 356.72, -316.43, 100, 0, 0, 0),
(2735, 18, -867.55, 379.7, -316.43, 100, 0, 0, 0),
(2735, 19, -862.8, 383.12, -316.43, 100, 0, 0, 0),
(2735, 20, -843.72, 394.97, -316.43, 100, 0, 0, 0),
(2735, 21, -838.31, 398.33, -316.43, 100, 0, 0, 0),
(2735, 22, -830, 399.26, -316.43, 100, 0, 0, 0),
(2735, 23, -817.5, 398.1, -316.43, 100, 0, 0, 0);

-- Caverndeep Ambushers patrol the trogg caves, two of them one after the other on the long route of the upper level.
DELETE FROM `creature_movement` WHERE `id`=30214;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30214, 1, -566.934, 234.459, -159.428, 100, 0, 0, 0),
(30214, 2, -592.232, 208.268, -167.276, 100, 0, 0, 0),
(30214, 3, -612.701, 189.15, -174.724, 100, 0, 0, 0),
(30214, 4, -634.201, 167.707, -182.916, 100, 0, 0, 0),
(30214, 5, -637.146, 153.498, -183.91, 100, 0, 0, 0),
(30214, 6, -633.807, 125.486, -183.878, 100, 0, 0, 0),
(30214, 7, -612.51, 125.177, -182.301, 100, 0, 0, 0),
(30214, 8, -633.807, 125.486, -183.878, 100, 0, 0, 0),
(30214, 9, -637.146, 153.498, -183.91, 100, 0, 0, 0),
(30214, 10, -634.201, 167.707, -182.916, 100, 0, 0, 0),
(30214, 11, -612.701, 189.15, -174.724, 100, 0, 0, 0),
(30214, 12, -592.232, 208.268, -167.276, 100, 0, 0, 0),
(30214, 13, -566.934, 234.459, -159.428, 100, 0, 0, 0),
(30214, 14, -543.783, 214.482, -156.2, 100, 0, 0, 0);

DELETE FROM `creature_movement` WHERE `id`=30215;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30215, 1, -612.278, 124.827, -182.51, 100, 0, 0, 0),
(30215, 2, -630.214, 125.405, -183.879, 100, 0, 0, 0),
(30215, 3, -636.318, 155.386, -183.916, 100, 0, 0, 0),
(30215, 4, -630.214, 125.405, -183.879, 100, 0, 0, 0),
(30215, 5, -612.504, 124.834, -182.299, 100, 0, 0, 0),
(30215, 6, -599.614, 123.211, -194.325, 100, 0, 0, 0),
(30215, 7, -574.295, 116.139, -201.952, 100, 0, 0, 0),
(30215, 8, -570.938, 89.02, -202.208, 100, 0, 0, 0),
(30215, 9, -559.689, 73.406, -201.944, 100, 0, 0, 0),
(30215, 10, -535.605, 76.067, -202.052, 100, 0, 0, 0),
(30215, 11, -559.689, 73.406, -201.944, 100, 0, 0, 0),
(30215, 12, -570.938, 89.02, -202.208, 100, 0, 0, 0),
(30215, 13, -574.295, 116.139, -201.952, 100, 0, 0, 0),
(30215, 14, -599.614, 123.211, -194.325, 100, 0, 0, 0);

DELETE FROM `creature_movement` WHERE `id`=30213;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30213, 1, -365.645, 119.526, -154.743, 100, 0, 0, 0),
(30213, 2, -368.341, 79.028, -154.758, 100, 0, 0, 0),
(30213, 3, -401.703, 43.435, -154.772, 100, 0, 0, 0),
(30213, 4, -422.126, 38.166, -154.772, 100, 0, 0, 0),
(30213, 5, -466.135, 39.222, -154.748, 100, 0, 0, 0),
(30213, 6, -487.263, 60.588, -156.991, 100, 0, 0, 0),
(30213, 7, -505.569, 75.487, -154.747, 100, 0, 0, 0),
(30213, 8, -508.595, 93.2, -154.737, 100, 0, 0, 0),
(30213, 9, -508.214, 116.711, -154.724, 100, 0, 0, 0),
(30213, 10, -503.643, 140.105, -154.732, 100, 0, 0, 0),
(30213, 11, -471.353, 175.991, -154.729, 100, 0, 0, 0),
(30213, 12, -457.132, 179.701, -154.743, 100, 0, 0, 0),
(30213, 13, -412.42, 182.583, -154.743, 100, 0, 0, 0),
(30213, 14, -457.132, 179.701, -154.743, 100, 0, 0, 0),
(30213, 15, -471.353, 175.991, -154.729, 100, 0, 0, 0),
(30213, 16, -503.643, 140.105, -154.732, 100, 0, 0, 0),
(30213, 17, -508.214, 116.711, -154.724, 100, 0, 0, 0),
(30213, 18, -508.595, 93.2, -154.737, 100, 0, 0, 0),
(30213, 19, -505.569, 75.487, -154.747, 100, 0, 0, 0),
(30213, 20, -487.263, 60.588, -156.991, 100, 0, 0, 0),
(30213, 21, -466.135, 39.222, -154.748, 100, 0, 0, 0),
(30213, 22, -422.126, 38.166, -154.772, 100, 0, 0, 0),
(30213, 23, -401.703, 43.435, -154.772, 100, 0, 0, 0),
(30213, 24, -368.341, 79.028, -154.758, 100, 0, 0, 0);

DELETE FROM `creature_movement` WHERE `id`=30216;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30216, 1, -508.595, 93.2, -154.737, 100, 0, 0, 0),
(30216, 2, -505.569, 75.487, -154.747, 100, 0, 0, 0),
(30216, 3, -487.263, 60.588, -156.991, 100, 0, 0, 0),
(30216, 4, -466.135, 39.222, -154.748, 100, 0, 0, 0),
(30216, 5, -422.126, 38.166, -154.772, 100, 0, 0, 0),
(30216, 6, -401.703, 43.435, -154.772, 100, 0, 0, 0),
(30216, 7, -368.341, 79.028, -154.758, 100, 0, 0, 0),
(30216, 8, -365.645, 119.526, -154.743, 100, 0, 0, 0),
(30216, 9, -368.341, 79.028, -154.758, 100, 0, 0, 0),
(30216, 10, -401.703, 43.435, -154.772, 100, 0, 0, 0),
(30216, 11, -422.126, 38.166, -154.772, 100, 0, 0, 0),
(30216, 12, -466.135, 39.222, -154.748, 100, 0, 0, 0),
(30216, 13, -487.263, 60.588, -156.991, 100, 0, 0, 0),
(30216, 14, -505.569, 75.487, -154.747, 100, 0, 0, 0),
(30216, 15, -508.595, 93.2, -154.737, 100, 0, 0, 0),
(30216, 16, -508.214, 116.711, -154.724, 100, 0, 0, 0),
(30216, 17, -503.643, 140.105, -154.732, 100, 0, 0, 0),
(30216, 18, -471.353, 175.991, -154.729, 100, 0, 0, 0),
(30216, 19, -457.132, 179.701, -154.743, 100, 0, 0, 0),
(30216, 20, -412.42, 182.583, -154.743, 100, 0, 0, 0),
(30216, 21, -457.132, 179.701, -154.743, 100, 0, 0, 0),
(30216, 22, -471.353, 175.991, -154.729, 100, 0, 0, 0),
(30216, 23, -503.643, 140.105, -154.732, 100, 0, 0, 0),
(30216, 24, -508.214, 116.711, -154.724, 100, 0, 0, 0);

UPDATE `creature` SET `position_x`=-534.864, `position_y`=-31.667, `position_z`=-153.755, `orientation`=1.67356 WHERE `guid`=30217;
DELETE FROM `creature_movement` WHERE `id`=30217;
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(30217, 1, -537.295, -8.093, -156.381, 100, 0, 0, 0),
(30217, 2, -528.433, 16.562, -156.506, 100, 0, 0, 0),
(30217, 3, -494.313, 50.816, -156.926, 100, 0, 0, 0),
(30217, 4, -509.008, 87.631, -154.74, 100, 0, 0, 0),
(30217, 5, -506.075, 120.476, -154.723, 100, 0, 0, 0),
(30217, 6, -501.404, 147.635, -154.711, 100, 0, 0, 0),
(30217, 7, -487.952, 158.486, -154.714, 100, 0, 0, 0),
(30217, 8, -508.528, 179.469, -155.236, 100, 0, 0, 0),
(30217, 9, -531.651, 159.437, -155.236, 100, 0, 0, 0),
(30217, 10, -557.415, 172.668, -155.236, 100, 0, 0, 0),
(30217, 11, -527.898, 204.697, -155.238, 100, 0, 0, 0),
(30217, 12, -557.697, 172.813, -155.237, 100, 0, 0, 0),
(30217, 13, -531.651, 159.437, -155.236, 100, 0, 0, 0),
(30217, 14, -508.528, 179.469, -155.236, 100, 0, 0, 0),
(30217, 15, -487.952, 158.486, -154.714, 100, 0, 0, 0),
(30217, 16, -501.404, 147.635, -154.711, 100, 0, 0, 0),
(30217, 17, -506.075, 120.476, -154.723, 100, 0, 0, 0),
(30217, 18, -509.008, 87.631, -154.74, 100, 0, 0, 0),
(30217, 19, -494.313, 50.816, -156.926, 100, 0, 0, 0),
(30217, 20, -528.433, 16.562, -156.506, 100, 0, 0, 0),
(30217, 21, -537.295, -8.093, -156.381, 100, 0, 0, 0),
(30217, 22, -532.909, -46.197, -152.147, 100, 0, 0, 0);

INSERT INTO `creature` (`guid`, `id`, `id2`, `id3`, `id4`, `id5`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `wander_distance`, `health_percent`, `mana_percent`, `movement_type`, `spawn_flags`, `visibility_mod`, `patch_min`, `patch_max`) VALUES
(2751, 6207, 0, 0, 0, 0, 90, -583.11, 82.33, -203, 3.356, 7200, 7200, 0, 100, 100, 2, 0, 0, 0, 10);
INSERT INTO `creature_movement` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `waittime`, `wander_distance`, `script_id`) VALUES
(2751, 1, -614.81, 75.42, -199.65, 100, 0, 0, 0),
(2751, 2, -623.02, 61.58, -199.65, 100, 0, 0, 0),
(2751, 3, -642.62, 60.96, -192.06, 100, 0, 0, 0),
(2751, 4, -623.02, 61.58, -199.65, 100, 0, 0, 0),
(2751, 5, -614.81, 75.42, -199.65, 100, 0, 0, 0),
(2751, 6, -583.11, 82.33, -203, 100, 0, 0, 0),
(2751, 7, -580.02, 98.9, -202.03, 100, 0, 0, 0),
(2751, 8, -594.9, 110.48, -198.73, 100, 0, 0, 0),
(2751, 9, -615.15, 109.44, -199.65, 100, 0, 0, 0),
(2751, 10, -621.54, 100.82, -199.65, 100, 0, 0, 0),
(2751, 11, -638.28, 102.15, -193.93, 100, 0, 0, 0),
(2751, 12, -642.23, 113.2, -192.22, 100, 0, 0, 0),
(2751, 13, -594.54, 110.81, -199.06, 100, 0, 0, 0),
(2751, 14, -582.41, 117.14, -202.14, 100, 0, 0, 0),
(2751, 15, -587.13, 134.86, -202.13, 100, 0, 0, 0),
(2751, 16, -609.29, 141.49, -199.66, 100, 0, 0, 0),
(2751, 17, -614.34, 151.56, -199.66, 100, 0, 0, 0),
(2751, 18, -587.13, 134.86, -202.13, 100, 0, 0, 0),
(2751, 19, -582.41, 117.14, -202.14, 100, 0, 0, 0),
(2751, 20, -613.46, 110.61, -199.65, 100, 0, 0, 0),
(2751, 21, -642.23, 113.2, -192.22, 100, 0, 0, 0),
(2751, 22, -638.28, 102.15, -193.93, 100, 0, 0, 0),
(2751, 23, -621.54, 100.82, -199.65, 100, 0, 0, 0),
(2751, 24, -615.15, 109.44, -199.65, 100, 0, 0, 0),
(2751, 25, -594.95, 110.48, -198.68, 100, 0, 0, 0),
(2751, 26, -580.02, 98.9, -202.03, 100, 0, 0, 0),
(2751, 27, -583.11, 82.33, -203, 100, 0, 0, 0);

-- --------------------------------------------------------------------------------------------------
-- Instance-wide: Clean Room holdouts
-- --------------------------------------------------------------------------------------------------

DELETE FROM `creature_spells` WHERE `entry`=63910;
DELETE FROM `creature_ai_events` WHERE `creature_id` IN (6391, 6392, 6407);
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 639101 AND 639199;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 639201 AND 639299;
DELETE FROM `creature_ai_scripts` WHERE `id` BETWEEN 640701 AND 640799;

-- The holdouts on the spots of the random holdout family talk to each other, the guards around the camp, the
-- lying warriors and the kneeling medic do not.
INSERT INTO `conditions` (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`) VALUES
(506, 52, 30230, 30231, 30232, 30234, 0), -- Holdout spawns that talk
(517, 52, 30236, 30238, 30324, 0, 0), -- Holdout spawns that talk
(519, -2, 506, 517, 0, 0, 0), -- Holdout spawns that talk
(532, 52, 30323, 0, 0, 0, 0); -- Kneeling Holdout Medic

INSERT INTO `creature_spells` (`entry`, `name`,
    `spellId_1`, `probability_1`, `castTarget_1`, `targetParam1_1`, `targetParam2_1`, `castFlags_1`, `delayInitialMin_1`, `delayInitialMax_1`, `delayRepeatMin_1`, `delayRepeatMax_1`, `scriptId_1`,
    `spellId_2`, `probability_2`, `castTarget_2`, `targetParam1_2`, `targetParam2_2`, `castFlags_2`, `delayInitialMin_2`, `delayInitialMax_2`, `delayRepeatMin_2`, `delayRepeatMax_2`, `scriptId_2`) VALUES
(63910, 'Gnomeregan - Holdout Warrior',
    12555, 100, 1, 0, 0, 256, 0, 0, 11, 15, 0,  -- Pummel
    11976, 100, 1, 0, 0,   0, 0, 0,  7, 10, 0); -- Strike

INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(639101, 6391,   0, 8, 0, 100, 0,  9798,    -1,     0,     0, 639101, 0, 0, 'Holdout Warrior - Emote on Radiation Spellhit'),
(639102, 6391,   0, 2, 0, 100, 4,    15,     0,     0,     0, 639102, 0, 0, 'Holdout Warrior - Flee at 15% HP'),
(639103, 6391, 519, 1, 0, 100, 1,  1000, 25000, 11000, 25000, 639103, 0, 0, 'Holdout Warrior - Random Talk Emote OOC'),
(640701, 6407,   0, 2, 0, 100, 4,    15,     0,     0,     0, 640701, 0, 0, 'Holdout Technician - Flee at 15% HP'),
(640702, 6407, 519, 1, 0, 100, 1,  1000, 25000, 11000, 25000, 640702, 0, 0, 'Holdout Technician - Random Talk Emote OOC');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(639101, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 3367, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Warrior - Say Text'),
(639102, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Warrior - Flee'),
(639103, 0, 0,  1, 1, 1, 6, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Warrior - Emote OneShotTalk or OneShotQuestion'),
(640701, 0, 0, 47, 0, 0, 0, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Technician - Flee'),
(640702, 0, 0,  1, 1, 1, 6, 0, 0, 0, 0, 0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Technician - Emote OneShotTalk or OneShotQuestion');

-- The medic heals himself out of combat. A creature does not stand up to cast, so the heal script does. The
-- kneeling medic kneels down again on his own timer, often only after the next heal.
INSERT INTO `creature_ai_events` (`id`, `creature_id`, `condition_id`, `event_type`, `event_inverse_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action1_script`, `action2_script`, `action3_script`, `comment`) VALUES
(639201, 6392,   0, 1, 0, 100, 1, 20000, 35000,   14000,   26000, 639201, 0, 0, 'Holdout Medic - Cast Heal OOC'),
(639202, 6392,   0, 1, 0, 100, 1,  1000,  1000, 1800000, 1800000, 639202, 0, 0, 'Holdout Medic - Cast Power Word: Fortitude on Spawn'),
(639203, 6392,   0, 2, 0, 100, 4,    15,     0,       0,       0, 639203, 0, 0, 'Holdout Medic - Flee at 15% HP'),
(639204, 6392, 519, 1, 0, 100, 1,  1000, 25000,   11000,   25000, 639204, 0, 0, 'Holdout Medic - Random Talk Emote OOC'),
(639205, 6392, 532, 1, 0, 100, 5, 15000, 30000,   15000,   30000, 639205, 0, 0, 'Holdout Medic - Kneel OOC');

INSERT INTO `creature_ai_scripts` (`id`, `delay`, `priority`, `command`, `datalong`, `datalong2`, `datalong3`, `datalong4`, `target_param1`, `target_param2`, `target_type`, `data_flags`, `dataint`, `dataint2`, `dataint3`, `dataint4`, `x`, `y`, `z`, `o`, `condition_id`, `comments`) VALUES
(639201, 0, 0, 28,     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Stand Up'),
(639201, 0, 1, 15, 22167, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Cast Spell Heal'),
(639202, 0, 0, 15, 13864, 1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Cast Spell Power Word: Fortitude'),
(639203, 0, 0, 47,     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Flee'),
(639204, 0, 0,  1,     1, 1, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Emote OneShotTalk or OneShotQuestion'),
(639205, 0, 0, 28,     8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Holdout Medic - Kneel');


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
