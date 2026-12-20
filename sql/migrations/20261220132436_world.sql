DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261220132436');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261220132436');
-- Add your query below.

-- Fix Vampiric Embrace heal effect for patches prior to 1.10.2 (Build 5302)
-- EffectBasePoints1 was 0 (1%), should be 19 (20%)
UPDATE `spell_template` SET `EffectBasePoints1` = 19 WHERE `entry` = 15286 AND `build` IN (4222, 4375, 5086);

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
