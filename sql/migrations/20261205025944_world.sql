DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261205025944');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261205025944');
-- Add your query below.

-- Fix quest 1284: Suspicious Hoofprints dialogue
UPDATE `quest_end_scripts`
SET `data_flags` = 3
WHERE `id` = 1284
AND `dataint` = 1753;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
