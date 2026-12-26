DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261214185037');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261214185037');
-- Add your query below.


UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=264 && `fire_res`=100; -- Commander Althea Ebonlocke
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=264 && `arcane_res`=100; -- Commander Althea Ebonlocke
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=327 && `fire_res`=24; -- Goldtooth
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=332 && `fire_res`=10; -- Master Mathias Shaw
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=332 && `nature_res`=10; -- Master Mathias Shaw
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=332 && `frost_res`=10; -- Master Mathias Shaw
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=332 && `shadow_res`=10; -- Master Mathias Shaw
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=332 && `arcane_res`=10; -- Master Mathias Shaw
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=487 && `arcane_res`=10; -- Protector Bialon
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=488 && `arcane_res`=10; -- Protector Weaver
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=489 && `arcane_res`=10; -- Protector Dutfield
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=490 && `arcane_res`=10; -- Protector Gariel
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=494 && `fire_res`=100; -- Watcher Bukouris
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=494 && `arcane_res`=100; -- Watcher Bukouris
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=495 && `fire_res`=100; -- Watcher Keefer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=495 && `arcane_res`=100; -- Watcher Keefer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=499 && `fire_res`=100; -- Watcher Paige
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=499 && `arcane_res`=100; -- Watcher Paige
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=634 && `fire_res`=10; -- Defias Overseer
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=634 && `nature_res`=10; -- Defias Overseer
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=634 && `frost_res`=10; -- Defias Overseer
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=634 && `shadow_res`=10; -- Defias Overseer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=634 && `arcane_res`=10; -- Defias Overseer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=636 && `fire_res`=10; -- Defias Blackguard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=636 && `nature_res`=10; -- Defias Blackguard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=636 && `frost_res`=10; -- Defias Blackguard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=636 && `shadow_res`=10; -- Defias Blackguard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=636 && `arcane_res`=10; -- Defias Blackguard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=657 && `fire_res`=10; -- Defias Pirate
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=657 && `nature_res`=10; -- Defias Pirate
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=657 && `frost_res`=10; -- Defias Pirate
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=657 && `shadow_res`=10; -- Defias Pirate
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=657 && `arcane_res`=10; -- Defias Pirate
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=820 && `arcane_res`=10; -- Scout Riell
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=821 && `arcane_res`=10; -- Captain Danuvin
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=826 && `fire_res`=100; -- Watcher Jan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=826 && `arcane_res`=100; -- Watcher Jan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=827 && `fire_res`=100; -- Watcher Mocarski
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=827 && `arcane_res`=100; -- Watcher Mocarski
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=828 && `fire_res`=100; -- Watcher Petras
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=828 && `arcane_res`=100; -- Watcher Petras
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=840 && `fire_res`=100; -- Watcher Backus
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=840 && `arcane_res`=100; -- Watcher Backus
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=869 && `arcane_res`=10; -- Protector Dorana
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=870 && `arcane_res`=10; -- Protector Deni
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=874 && `arcane_res`=10; -- Protector Korelor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=876 && `arcane_res`=10; -- Protector Leick
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=878 && `arcane_res`=10; -- Scout Galiaan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=885 && `fire_res`=100; -- Watcher Keller
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=885 && `arcane_res`=100; -- Watcher Keller
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=886 && `fire_res`=100; -- Watcher Hartin
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=886 && `arcane_res`=100; -- Watcher Hartin
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=887 && `fire_res`=100; -- Watcher Jordan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=887 && `arcane_res`=100; -- Watcher Jordan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=888 && `fire_res`=100; -- Watcher Dodds
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=888 && `arcane_res`=100; -- Watcher Dodds
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=999 && `fire_res`=100; -- Watcher Royce
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=999 && `arcane_res`=100; -- Watcher Royce
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1652 && `arcane_res`=10; -- Deathguard Burgess
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1729 && `fire_res`=10; -- Defias Evoker
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1729 && `nature_res`=10; -- Defias Evoker
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1729 && `frost_res`=10; -- Defias Evoker
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1729 && `shadow_res`=10; -- Defias Evoker
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1729 && `arcane_res`=10; -- Defias Evoker
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1738 && `arcane_res`=10; -- Deathguard Terrence
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1744 && `arcane_res`=10; -- Deathguard Mort
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1750 && `fire_res`=10; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1750 && `nature_res`=10; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1750 && `frost_res`=10; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1750 && `shadow_res`=10; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1750 && `arcane_res`=10; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1751 && `fire_res`=10; -- Mithras Ironhill
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1751 && `nature_res`=10; -- Mithras Ironhill
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1751 && `frost_res`=10; -- Mithras Ironhill
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1751 && `shadow_res`=10; -- Mithras Ironhill
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1751 && `arcane_res`=10; -- Mithras Ironhill
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1756 && `fire_res`=50; -- Stormwind Royal Guard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1756 && `nature_res`=50; -- Stormwind Royal Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1756 && `frost_res`=50; -- Stormwind Royal Guard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1756 && `shadow_res`=50; -- Stormwind Royal Guard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1756 && `arcane_res`=50; -- Stormwind Royal Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1867 && `frost_res`=50; -- Dalaran Apprentice
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1888 && `frost_res`=50; -- Dalaran Watcher
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1889 && `frost_res`=50; -- Dalaran Wizard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1912 && `frost_res`=50; -- Dalaran Protector
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1913 && `frost_res`=50; -- Dalaran Warder
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1914 && `frost_res`=50; -- Dalaran Mage
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1915 && `frost_res`=50; -- Dalaran Conjuror
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1920 && `frost_res`=50; -- Dalaran Spellscribe
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=2142 && `fire_res`=100; -- Watcher Callahan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=2142 && `arcane_res`=100; -- Watcher Callahan
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2271 && `frost_res`=50; -- Dalaran Shield Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2272 && `frost_res`=50; -- Dalaran Theurgist
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2358 && `frost_res`=50; -- Dalaran Summoner
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=2470 && `fire_res`=100; -- Watcher Fraizer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=2470 && `arcane_res`=100; -- Watcher Fraizer
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2628 && `frost_res`=50; -- Dalaran Worker
UPDATE `creature_template` SET `arcane_res`=66 WHERE `entry`=2691 && `arcane_res`=0; -- Highvale Outrunner
UPDATE `creature_template` SET `arcane_res`=67 WHERE `entry`=2692 && `arcane_res`=0; -- Highvale Scout
UPDATE `creature_template` SET `arcane_res`=68 WHERE `entry`=2693 && `arcane_res`=0; -- Highvale Marksman
UPDATE `creature_template` SET `arcane_res`=70 WHERE `entry`=2694 && `arcane_res`=0; -- Highvale Ranger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3441 && `fire_res`=10; -- Melor Stonehoof
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3441 && `nature_res`=10; -- Melor Stonehoof
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3441 && `frost_res`=10; -- Melor Stonehoof
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3441 && `shadow_res`=10; -- Melor Stonehoof
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3441 && `arcane_res`=10; -- Melor Stonehoof
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3468 && `fire_res`=10; -- Ancient of Lore
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3468 && `nature_res`=10; -- Ancient of Lore
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3468 && `frost_res`=10; -- Ancient of Lore
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3468 && `shadow_res`=10; -- Ancient of Lore
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3468 && `arcane_res`=10; -- Ancient of Lore
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3469 && `fire_res`=10; -- Ancient of War
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3469 && `nature_res`=10; -- Ancient of War
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3469 && `frost_res`=10; -- Ancient of War
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3469 && `shadow_res`=10; -- Ancient of War
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3469 && `arcane_res`=10; -- Ancient of War
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3577 && `frost_res`=50; -- Dalaran Brewmaster
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3578 && `frost_res`=50; -- Dalaran Miner
UPDATE `creature_template` SET `nature_res`=75 WHERE `entry`=3797 && `nature_res`=0; -- Cenarion Protector
UPDATE `creature_template` SET `nature_res`=80 WHERE `entry`=3833 && `nature_res`=0; -- Cenarion Vindicator
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4046 && `fire_res`=10; -- Magatha Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4046 && `nature_res`=10; -- Magatha Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4046 && `frost_res`=10; -- Magatha Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4046 && `shadow_res`=10; -- Magatha Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4046 && `arcane_res`=10; -- Magatha Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4047 && `fire_res`=10; -- Zor Lonetree
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4047 && `nature_res`=10; -- Zor Lonetree
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4047 && `frost_res`=10; -- Zor Lonetree
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4047 && `shadow_res`=10; -- Zor Lonetree
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4047 && `arcane_res`=10; -- Zor Lonetree
UPDATE `creature_template` SET `fire_res`=50 WHERE `entry`=4054 && `fire_res`=0; -- Laughing Sister
UPDATE `creature_template` SET `nature_res`=50 WHERE `entry`=4054 && `nature_res`=0; -- Laughing Sister
UPDATE `creature_template` SET `frost_res`=50 WHERE `entry`=4054 && `frost_res`=0; -- Laughing Sister
UPDATE `creature_template` SET `shadow_res`=50 WHERE `entry`=4054 && `shadow_res`=0; -- Laughing Sister
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4088 && `fire_res`=10; -- Elanaria
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4088 && `nature_res`=10; -- Elanaria
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4088 && `frost_res`=10; -- Elanaria
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4088 && `shadow_res`=10; -- Elanaria
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4088 && `arcane_res`=10; -- Elanaria
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4113 && `fire_res`=83; -- Gravelsnout Digger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4309 && `fire_res`=10; -- Gorm Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4309 && `nature_res`=10; -- Gorm Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4309 && `frost_res`=10; -- Gorm Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4309 && `shadow_res`=10; -- Gorm Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4309 && `arcane_res`=10; -- Gorm Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4310 && `fire_res`=10; -- Cor Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4310 && `nature_res`=10; -- Cor Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4310 && `frost_res`=10; -- Cor Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4310 && `shadow_res`=10; -- Cor Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4310 && `arcane_res`=10; -- Cor Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4417 && `fire_res`=10; -- Defias Taskmaster
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4417 && `nature_res`=10; -- Defias Taskmaster
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4417 && `frost_res`=10; -- Defias Taskmaster
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4417 && `shadow_res`=10; -- Defias Taskmaster
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4417 && `arcane_res`=10; -- Defias Taskmaster
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4418 && `fire_res`=10; -- Defias Wizard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4418 && `nature_res`=10; -- Defias Wizard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4418 && `frost_res`=10; -- Defias Wizard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4418 && `shadow_res`=10; -- Defias Wizard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4418 && `arcane_res`=10; -- Defias Wizard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4525 && `fire_res`=70; -- Razorfen Earthbreaker
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4525 && `shadow_res`=100; -- Razorfen Earthbreaker
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4531 && `fire_res`=70; -- Razorfen Beast Trainer
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4531 && `shadow_res`=100; -- Razorfen Beast Trainer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4783 && `fire_res`=30; -- Dawnwatcher Selgorm
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4783 && `arcane_res`=70; -- Dawnwatcher Selgorm
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4784 && `fire_res`=30; -- Argent Guard Manados
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4784 && `arcane_res`=70; -- Argent Guard Manados
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4786 && `fire_res`=30; -- Dawnwatcher Shaedlass
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4786 && `arcane_res`=70; -- Dawnwatcher Shaedlass
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5256 && `nature_res`=30; -- Atal'ai Warrior
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5256 && `arcane_res`=70; -- Atal'ai Warrior
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5259 && `nature_res`=30; -- Atal'ai Witch Doctor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5259 && `arcane_res`=70; -- Atal'ai Witch Doctor
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5273 && `nature_res`=30; -- Atal'ai High Priest
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5273 && `arcane_res`=70; -- Atal'ai High Priest
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=5295 && `frost_res`=125; -- Enraged Feral Scar
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6212 && `arcane_res`=100; -- Dark Iron Agent
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=6393 && `fire_res`=10; -- Henen Ragetotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=6393 && `nature_res`=10; -- Henen Ragetotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=6393 && `frost_res`=10; -- Henen Ragetotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=6393 && `shadow_res`=10; -- Henen Ragetotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6393 && `arcane_res`=10; -- Henen Ragetotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=6395 && `fire_res`=10; -- Sergeant Rutger
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=6395 && `nature_res`=10; -- Sergeant Rutger
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=6395 && `frost_res`=10; -- Sergeant Rutger
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=6395 && `shadow_res`=10; -- Sergeant Rutger
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6395 && `arcane_res`=10; -- Sergeant Rutger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=7137 && `fire_res`=300; -- Immolatus
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=7809 && `fire_res`=70; -- Vilebranch Ambusher
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=8096 && `arcane_res`=10; -- Protector of the People
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8310 && `fire_res`=100; -- Watcher Wollpert
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=8310 && `arcane_res`=100; -- Watcher Wollpert
UPDATE `creature_template` SET `arcane_res`=88 WHERE `entry`=8563 && `arcane_res`=0; -- Woodsman
UPDATE `creature_template` SET `arcane_res`=90 WHERE `entry`=8564 && `arcane_res`=0; -- Ranger
UPDATE `creature_template` SET `arcane_res`=87 WHERE `entry`=8565 && `arcane_res`=0; -- Pathstrider
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8891 && `fire_res`=100; -- Anvilrage Guardsman
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8891 && `shadow_res`=20; -- Anvilrage Guardsman
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8892 && `fire_res`=100; -- Anvilrage Footman
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8892 && `shadow_res`=20; -- Anvilrage Footman
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8893 && `fire_res`=100; -- Anvilrage Soldier
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8893 && `shadow_res`=20; -- Anvilrage Soldier
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8894 && `fire_res`=100; -- Anvilrage Medic
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8894 && `shadow_res`=20; -- Anvilrage Medic
UPDATE `creature_template` SET `arcane_res`=40 WHERE `entry`=10157 && `arcane_res`=0; -- Moonkin Oracle
UPDATE `creature_template` SET `shadow_res`=177 WHERE `entry`=10398 && `shadow_res`=80; -- Thuzadin Shadowcaster
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10431 && `fire_res`=30; -- Gregor Greystone
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10431 && `arcane_res`=70; -- Gregor Greystone
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10618 && `fire_res`=10; -- Rivern Frostwind
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=10618 && `nature_res`=10; -- Rivern Frostwind
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=10618 && `frost_res`=10; -- Rivern Frostwind
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=10618 && `shadow_res`=10; -- Rivern Frostwind
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10618 && `arcane_res`=10; -- Rivern Frostwind
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10838 && `fire_res`=5; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=10838 && `nature_res`=5; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=10838 && `frost_res`=5; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=10838 && `shadow_res`=5; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10838 && `arcane_res`=5; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11102 && `fire_res`=30; -- Argent Rider
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11102 && `arcane_res`=70; -- Argent Rider
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11441 && `fire_res`=58; -- Gordok Brute
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=11441 && `nature_res`=58; -- Gordok Brute
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=11441 && `frost_res`=58; -- Gordok Brute
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=11441 && `shadow_res`=58; -- Gordok Brute
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11441 && `arcane_res`=58; -- Gordok Brute
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11444 && `fire_res`=58; -- Gordok Mage-Lord
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=11444 && `nature_res`=58; -- Gordok Mage-Lord
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=11444 && `frost_res`=58; -- Gordok Mage-Lord
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=11444 && `shadow_res`=58; -- Gordok Mage-Lord
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11444 && `arcane_res`=58; -- Gordok Mage-Lord
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11863 && `fire_res`=30; -- Azore Aldamort
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11863 && `arcane_res`=70; -- Azore Aldamort
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11864 && `fire_res`=30; -- Tammra Windfield
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11864 && `arcane_res`=70; -- Tammra Windfield
UPDATE `creature_template` SET `fire_res`=25 WHERE `entry`=13737 && `fire_res`=0; -- Marandis' Sister
UPDATE `creature_template` SET `nature_res`=25 WHERE `entry`=13737 && `nature_res`=0; -- Marandis' Sister
UPDATE `creature_template` SET `frost_res`=25 WHERE `entry`=13737 && `frost_res`=0; -- Marandis' Sister
UPDATE `creature_template` SET `shadow_res`=25 WHERE `entry`=13737 && `shadow_res`=0; -- Marandis' Sister
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=13839 && `arcane_res`=10; -- Royal Dreadguard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14471 && `fire_res`=10; -- Setis
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14471 && `nature_res`=10; -- Setis
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14471 && `frost_res`=10; -- Setis
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14471 && `shadow_res`=10; -- Setis
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14471 && `arcane_res`=10; -- Setis
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14748 && `fire_res`=70; -- Vilebranch Kidnapper
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14861 && `fire_res`=5; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14861 && `nature_res`=5; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14861 && `frost_res`=5; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14861 && `shadow_res`=5; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14861 && `arcane_res`=5; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14983 && `fire_res`=10; -- Field Marshal Oslight
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14983 && `nature_res`=10; -- Field Marshal Oslight
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14983 && `frost_res`=10; -- Field Marshal Oslight
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14983 && `shadow_res`=10; -- Field Marshal Oslight
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14983 && `arcane_res`=10; -- Field Marshal Oslight
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=15162 && `fire_res`=5; -- Scarlet Inquisitor
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=15162 && `nature_res`=5; -- Scarlet Inquisitor
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=15162 && `frost_res`=5; -- Scarlet Inquisitor
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=15162 && `shadow_res`=5; -- Scarlet Inquisitor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=15162 && `arcane_res`=5; -- Scarlet Inquisitor
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=15202 && `fire_res`=5; -- Vyral the Vile
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=15202 && `nature_res`=5; -- Vyral the Vile
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=15202 && `frost_res`=5; -- Vyral the Vile
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=15202 && `shadow_res`=5; -- Vyral the Vile
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=15202 && `arcane_res`=5; -- Vyral the Vile


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
