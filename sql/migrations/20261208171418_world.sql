DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261208171418');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261208171418');
-- Add your query below.


-- Fix Improved Wing Clip before patch 1.10.
INSERT INTO `spell_proc_event` (`entry`, `procFlags`, `build_max`) VALUES (19228, 87376, 5086);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
