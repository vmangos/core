DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230085637');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230085637');
-- Add your query below.


-- Words that hit normal chat: "g2g" (got to go), "WTS items"
DELETE FROM `antispam_blacklist` WHERE `word` IN ('G2G', 'WTSITEM');

-- Normal trade chat ("WTS cheap epic sword, good price") must stay below Antispam.ScoreThreshold
DELETE FROM `antispam_scores` WHERE `word` IN ('EPIC', 'NAX');
UPDATE `antispam_scores` SET `score` = 1 WHERE `word` IN ('CHEAP', 'PRICE');


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
