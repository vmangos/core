DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261227181503');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261227181503');
-- Add your query below.

-- Disciple of Naralex: the escort goes on without players in range and fails only with the death of the Disciple
-- (condition 121). Spawn flag 1 = active object, keeps him updated without players nearby.
UPDATE `creature` SET `spawn_flags` = `spawn_flags` | 1 WHERE `guid`=18675;
UPDATE `gossip_scripts` SET `dataint3`=121 WHERE `id`=202 AND `command`=61;
DELETE FROM `conditions` WHERE `condition_entry`=240;

-- No player near: skip the target instead of logging an error.
UPDATE `generic_scripts` SET `data_flags` = `data_flags` | 16 WHERE `id` IN (367813, 367837) AND `command`=26;
UPDATE `creature_ai_scripts` SET `data_flags` = `data_flags` | 16 WHERE `id`=367803 AND `command`=72;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
