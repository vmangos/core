DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261222211914');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261222211914');
-- Add your query below.

-- --------------------------------------------------------------------------------------------------
-- Phylactery of Kel'Thuzad
-- --------------------------------------------------------------------------------------------------
UPDATE `quest_template` SET `RequestItemsText`='BLESSED LIGHT! What foulness do you hold, $g boy:girl;?' WHERE `entry`=9120;
UPDATE `quest_template` SET `OfferRewardText`='In all my days of living I would have never expected to see this...$B$B<Father Montoy appears to be salivating.>$B$BOh yes, you will be rewarded dear $g boy:girl;. You will be greatly rewarded. Give it here. Now!' WHERE `entry`=9120;

-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
