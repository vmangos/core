DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261212231748');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261212231748');
-- Add your query below.


-- Add missing coordinates for AV recall spells.
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`, `build_min`) VALUES (22563, 30, -1345.82, -289.861, 90.8835, 5.19479, 4297);
INSERT INTO `spell_target_position` (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`, `build_min`) VALUES (22564, 30, 665.02, -27.7919, 50.6199, 3.36559, 4297);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
