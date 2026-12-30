SET NAMES utf8;
DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261230054002');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261230054002');
-- Add your query below.


SET NAMES utf8;

/*Table structure for table `antispam_blacklist` */

DROP TABLE IF EXISTS `antispam_blacklist`;

CREATE TABLE `antispam_blacklist` (
  `word` varchar(32) NOT NULL DEFAULT '',
  PRIMARY KEY (`word`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `antispam_blacklist` */

INSERT INTO `antispam_blacklist`(`word`) VALUES ('4GAMEPOWER'), ('ELYSIUMAEWOW'), ('ELYSIUMKYWOW'), ('ELYSIUMORWOW'), ('ELYSIUMRDWOW'), ('ELYSIUMRSWOW'), ('G4W@W'), ('G4WOW'), ('GOLD4MMO'), ('GOLDCEO'), ('GOLDDEAL'), ('GOLDINSIDER'), ('ILOVEUGOLD'), ('ITEM4GAME'), ('ITEM4WOW'), ('MMOGO'), ('MMOLORD'), ('MMOOK'), ('MMOSE'), ('MMOTANK'), ('MONEYFORGAMES'), ('NOST100'), ('NOST1OO'), ('OKOGAME'), ('OKOGAMES'), ('OKOGOMES'), ('PVPBANK'), ('RNRNOOK'), ('RNRNOSE'), ('SELLNGOLD'), ('SINBAGAME'), ('SINBAGOLD'), ('SINBAONLINE'), ('SUSANGAME'), ('WOWMARY'), ('WTSITEM'), ('X2GOLD'), ('XIAOBAIMOSHOUJINGJI'), ('CHICKSGOLD'), ('G2G'), ('GAMINGCY'), ('ELDORADO'), ('U4GM'), ('RPGSTASH'), ('PLAYERAUCTIONS'), ('OVERGEAR'), ('IGGM'), ('WOWVENDOR'), ('FUNPAY'), ('MMOPIXEL'), ('U7BUY'), ('SSEGOLD'), ('MMOGAH'), ('IGVAULT'), ('MMOEXP'), ('AOEAH'), ('ZEUSX'), ('GETBOOST'), ('MMOGA'), ('GAMERAREA'), ('COINLOOTING'), ('KRONOSGOLD'), ('VANILLAGAMES');

/*Table structure for table `antispam_detected` */

DROP TABLE IF EXISTS `antispam_detected`;

CREATE TABLE `antispam_detected` (
  `id` bigint(20) unsigned NOT NULL DEFAULT '0',
  `detect_score` mediumint(5) NOT NULL DEFAULT '0',
  `detect_time` bigint(20) unsigned NOT NULL DEFAULT '0',
  `unmute_time` bigint(20) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `antispam_detected` */

/*Table structure for table `antispam_replacement` */

DROP TABLE IF EXISTS `antispam_replacement`;

CREATE TABLE `antispam_replacement` (
  `from` varchar(32) NOT NULL DEFAULT '',
  `to` varchar(32) NOT NULL DEFAULT '',
  PRIMARY KEY (`from`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `antispam_replacement` */

INSERT INTO `antispam_replacement`(`from`,`to`) VALUES ('\\\\/\\\\/','W'),('/\\/\\','M'),('0','O'),('...hic!',''),('()','O'),('\\/\\/','W'),('/\\\\','A'),('VV','W'),('@','O'),('/V\\','M'),('/\\\\/\\\\','M'),('㎜','MM'),('!<','K'),('|)', 'D'),('|<', 'K'),('|\\|', 'N'),('}{', 'H'),('\\/', 'V');

/*Table structure for table `antispam_scores` */

DROP TABLE IF EXISTS `antispam_scores`;

CREATE TABLE `antispam_scores` (
  `word` varchar(32) NOT NULL DEFAULT '',
  `score` tinyint(3) unsigned NOT NULL DEFAULT '0',
  `type` tinyint(1) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`word`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `antispam_scores` */

INSERT INTO `antispam_scores`(`word`,`score`,`type`) VALUES ('>>',1,1),('<<',1,1),('5OG',1,1),('$',2,1),('MOTANK',4,0),('\\\\',2,1),('ACOUNT',1,0),('CHEAP',2,0),('LEVELING',1,0),('LEVLING',1,0),('LEVILING',1,0),('LVLING',1,0),('BOOST',1,0),('SAFE',1,0),('SERVICE',1,0),('NOST',1,0),('COM',1,0),('PRICE',2,0),('GOLD',2,0),('SKYPE',2,0),('EPIC',2,0),('DOLARS',2,0),('PROFESIONAL',2,0),('RELIABLE',2,0),('PROMOTION',2,0),('DELIVER',2,0),('NAX',2,0),('GAMES',2,0),('GRETINGS',2,0),('WEBSITE',2,0),('GOID',2,0),('ITEM4',5,1),('1OO',2,1),('POWER',1,0),('SELGOLD',2,0),('FAST',1,0),('25G',2,1),('981526249',3,1),('XIAOYUAN9921521',3,1),('MANFARM',1,1),('USD',2,0),('GWOW',3,0),('EUR',2,0),('80G',1,1),('OKO',1,0),('G4',2,1),('2OG',1,1),('MSD',3,0),('3VV',3,1),('3W',2,1),('SELL',1,1),('WVWOKO',4,0),('G=$',3,1),('1OG',1,0),('COIN',0,1),('P0VVER',2,1),('IEVEIING',2,1),('GO1D',2,1),('POWERLEVELING',2,0);

/*Table structure for table `antispam_unicode` */

DROP TABLE IF EXISTS `antispam_unicode`;

CREATE TABLE `antispam_unicode` (
  `from` mediumint(5) unsigned NOT NULL DEFAULT '0',
  `to` mediumint(5) unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`from`)
) ENGINE=MyISAM DEFAULT CHARSET=utf8;

/*Data for the table `antispam_unicode` */

INSERT INTO `antispam_unicode` (`from`, `to`) VALUES (1063, 52), (945, 65), (192, 65), (1072, 65), (1040, 65), (65313, 65), (913, 65), (65345, 65), (914, 66), (65314, 66), (1042, 66), (65346, 66), (1057, 67), (1089, 67), (1025, 69), (1045, 69), (1077, 69), (917, 69), (65319, 71), (1053, 72), (919, 72), (1048, 73), (921, 73), (1110, 73), (65353, 73), (65355, 75), (65323, 75), (954, 75), (922, 75), (1050, 75), (65324, 76), (1052, 77), (924, 77), (65325, 77), (65357, 77), (925, 78), (1055, 78), (59336, 78), (324, 78), (328, 78), (8745, 78), (65326, 78), (927, 79), (65359, 79), (1086, 79), (1054, 79), (12295, 79), (65296, 79), (242, 79), (332, 79), (959, 79), (211, 79), (210, 79), (9675, 79), (466, 79), (1088, 80), (1056, 80), (961, 80), (929, 80), (65330, 82), (932, 84), (1058, 84), (12562, 84), (1062, 85), (65333, 85), (1064, 87), (1065, 87), (968, 87), (65336, 88), (967, 88), (935, 88), (1093, 88), (1061, 88), (965, 89), (1091, 89), (65370, 90);


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
