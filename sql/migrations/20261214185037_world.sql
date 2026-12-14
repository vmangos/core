DROP PROCEDURE IF EXISTS add_migration;
DELIMITER ??
CREATE PROCEDURE `add_migration`()
BEGIN
DECLARE v INT DEFAULT 1;
SET v = (SELECT COUNT(*) FROM `migrations` WHERE `id`='20261214185037');
IF v = 0 THEN
INSERT INTO `migrations` VALUES ('20261214185037');
-- Add your query below.


UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=264; -- Commander Althea Ebonlocke
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=264; -- Commander Althea Ebonlocke
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=327; -- Goldtooth
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=332; -- Master Mathias Shaw
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=332; -- Master Mathias Shaw
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=332; -- Master Mathias Shaw
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=332; -- Master Mathias Shaw
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=332; -- Master Mathias Shaw
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=487; -- Protector Bialon
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=488; -- Protector Weaver
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=489; -- Protector Dutfield
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=490; -- Protector Gariel
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=494; -- Watcher Bukouris
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=494; -- Watcher Bukouris
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=495; -- Watcher Keefer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=495; -- Watcher Keefer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=499; -- Watcher Paige
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=499; -- Watcher Paige
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=634; -- Defias Overseer
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=634; -- Defias Overseer
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=634; -- Defias Overseer
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=634; -- Defias Overseer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=634; -- Defias Overseer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=636; -- Defias Blackguard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=636; -- Defias Blackguard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=636; -- Defias Blackguard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=636; -- Defias Blackguard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=636; -- Defias Blackguard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=657; -- Defias Pirate
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=657; -- Defias Pirate
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=657; -- Defias Pirate
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=657; -- Defias Pirate
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=657; -- Defias Pirate
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=820; -- Scout Riell
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=821; -- Captain Danuvin
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=826; -- Watcher Jan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=826; -- Watcher Jan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=827; -- Watcher Mocarski
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=827; -- Watcher Mocarski
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=828; -- Watcher Petras
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=828; -- Watcher Petras
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=840; -- Watcher Backus
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=840; -- Watcher Backus
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=869; -- Protector Dorana
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=870; -- Protector Deni
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=874; -- Protector Korelor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=876; -- Protector Leick
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=878; -- Scout Galiaan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=885; -- Watcher Keller
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=885; -- Watcher Keller
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=886; -- Watcher Hartin
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=886; -- Watcher Hartin
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=887; -- Watcher Jordan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=887; -- Watcher Jordan
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=888; -- Watcher Dodds
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=888; -- Watcher Dodds
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=999; -- Watcher Royce
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=999; -- Watcher Royce
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1652; -- Deathguard Burgess
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1729; -- Defias Evoker
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1729; -- Defias Evoker
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1729; -- Defias Evoker
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1729; -- Defias Evoker
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1729; -- Defias Evoker
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1738; -- Deathguard Terrence
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1744; -- Deathguard Mort
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1750; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1750; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1750; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1750; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1750; -- Grand Admiral Jes-Tereth
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1751; -- Mithras Ironhill
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1751; -- Mithras Ironhill
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1751; -- Mithras Ironhill
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1751; -- Mithras Ironhill
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1751; -- Mithras Ironhill
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=1756; -- Stormwind Royal Guard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=1756; -- Stormwind Royal Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1756; -- Stormwind Royal Guard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=1756; -- Stormwind Royal Guard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=1756; -- Stormwind Royal Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1867; -- Dalaran Apprentice
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1888; -- Dalaran Watcher
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1889; -- Dalaran Wizard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1912; -- Dalaran Protector
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1913; -- Dalaran Warder
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1914; -- Dalaran Mage
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1915; -- Dalaran Conjuror
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=1920; -- Dalaran Spellscribe
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=2142; -- Watcher Callahan
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=2142; -- Watcher Callahan
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2271; -- Dalaran Shield Guard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2272; -- Dalaran Theurgist
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2358; -- Dalaran Summoner
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=2470; -- Watcher Fraizer
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=2470; -- Watcher Fraizer
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=2628; -- Dalaran Worker
UPDATE `creature_template` SET `arcane_res`=66 WHERE `entry`=2691; -- Highvale Outrunner
UPDATE `creature_template` SET `arcane_res`=67 WHERE `entry`=2692; -- Highvale Scout
UPDATE `creature_template` SET `arcane_res`=68 WHERE `entry`=2693; -- Highvale Marksman
UPDATE `creature_template` SET `arcane_res`=70 WHERE `entry`=2694; -- Highvale Ranger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3441; -- Melor Stonehoof
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3441; -- Melor Stonehoof
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3441; -- Melor Stonehoof
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3441; -- Melor Stonehoof
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3441; -- Melor Stonehoof
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3468; -- Ancient of Lore
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3468; -- Ancient of Lore
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3468; -- Ancient of Lore
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3468; -- Ancient of Lore
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3468; -- Ancient of Lore
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=3469; -- Ancient of War
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=3469; -- Ancient of War
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3469; -- Ancient of War
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=3469; -- Ancient of War
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=3469; -- Ancient of War
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3577; -- Dalaran Brewmaster
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=3578; -- Dalaran Miner
UPDATE `creature_template` SET `nature_res`=75 WHERE `entry`=3797; -- Cenarion Protector
UPDATE `creature_template` SET `nature_res`=80 WHERE `entry`=3833; -- Cenarion Vindicator
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4046; -- Magatha Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4046; -- Magatha Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4046; -- Magatha Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4046; -- Magatha Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4046; -- Magatha Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4047; -- Zor Lonetree
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4047; -- Zor Lonetree
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4047; -- Zor Lonetree
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4047; -- Zor Lonetree
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4047; -- Zor Lonetree
UPDATE `creature_template` SET `fire_res`=50 WHERE `entry`=4054; -- Laughing Sister
UPDATE `creature_template` SET `nature_res`=50 WHERE `entry`=4054; -- Laughing Sister
UPDATE `creature_template` SET `frost_res`=50 WHERE `entry`=4054; -- Laughing Sister
UPDATE `creature_template` SET `shadow_res`=50 WHERE `entry`=4054; -- Laughing Sister
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4088; -- Elanaria
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4088; -- Elanaria
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4088; -- Elanaria
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4088; -- Elanaria
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4088; -- Elanaria
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4113; -- Gravelsnout Digger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4309; -- Gorm Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4309; -- Gorm Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4309; -- Gorm Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4309; -- Gorm Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4309; -- Gorm Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4310; -- Cor Grimtotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4310; -- Cor Grimtotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4310; -- Cor Grimtotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4310; -- Cor Grimtotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4310; -- Cor Grimtotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4417; -- Defias Taskmaster
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4417; -- Defias Taskmaster
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4417; -- Defias Taskmaster
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4417; -- Defias Taskmaster
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4417; -- Defias Taskmaster
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4418; -- Defias Wizard
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=4418; -- Defias Wizard
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=4418; -- Defias Wizard
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4418; -- Defias Wizard
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4418; -- Defias Wizard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4525; -- Razorfen Earthbreaker
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4525; -- Razorfen Earthbreaker
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4531; -- Razorfen Beast Trainer
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=4531; -- Razorfen Beast Trainer
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4783; -- Dawnwatcher Selgorm
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4783; -- Dawnwatcher Selgorm
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4784; -- Argent Guard Manados
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4784; -- Argent Guard Manados
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=4786; -- Dawnwatcher Shaedlass
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=4786; -- Dawnwatcher Shaedlass
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5256; -- Atal'ai Warrior
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5256; -- Atal'ai Warrior
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5259; -- Atal'ai Witch Doctor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5259; -- Atal'ai Witch Doctor
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=5273; -- Atal'ai High Priest
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=5273; -- Atal'ai High Priest
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=5295; -- Enraged Feral Scar
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6212; -- Dark Iron Agent
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=6393; -- Henen Ragetotem
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=6393; -- Henen Ragetotem
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=6393; -- Henen Ragetotem
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=6393; -- Henen Ragetotem
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6393; -- Henen Ragetotem
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=6395; -- Sergeant Rutger
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=6395; -- Sergeant Rutger
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=6395; -- Sergeant Rutger
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=6395; -- Sergeant Rutger
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=6395; -- Sergeant Rutger
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=7137; -- Immolatus
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=7809; -- Vilebranch Ambusher
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=8096; -- Protector of the People
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8310; -- Watcher Wollpert
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=8310; -- Watcher Wollpert
UPDATE `creature_template` SET `arcane_res`=88 WHERE `entry`=8563; -- Woodsman
UPDATE `creature_template` SET `arcane_res`=90 WHERE `entry`=8564; -- Ranger
UPDATE `creature_template` SET `arcane_res`=87 WHERE `entry`=8565; -- Pathstrider
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8891; -- Anvilrage Guardsman
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8891; -- Anvilrage Guardsman
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8892; -- Anvilrage Footman
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8892; -- Anvilrage Footman
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8893; -- Anvilrage Soldier
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8893; -- Anvilrage Soldier
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=8894; -- Anvilrage Medic
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=8894; -- Anvilrage Medic
UPDATE `creature_template` SET `arcane_res`=40 WHERE `entry`=10157; -- Moonkin Oracle
UPDATE `creature_template` SET `shadow_res`=177 WHERE `entry`=10398; -- Thuzadin Shadowcaster
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10431; -- Gregor Greystone
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10431; -- Gregor Greystone
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10618; -- Rivern Frostwind
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=10618; -- Rivern Frostwind
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=10618; -- Rivern Frostwind
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=10618; -- Rivern Frostwind
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10618; -- Rivern Frostwind
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=10838; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=10838; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=10838; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=10838; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=10838; -- Commander Ashlam Valorfist
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11102; -- Argent Rider
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11102; -- Argent Rider
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11441; -- Gordok Brute
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=11441; -- Gordok Brute
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=11441; -- Gordok Brute
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=11441; -- Gordok Brute
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11441; -- Gordok Brute
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11444; -- Gordok Mage-Lord
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=11444; -- Gordok Mage-Lord
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=11444; -- Gordok Mage-Lord
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=11444; -- Gordok Mage-Lord
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11444; -- Gordok Mage-Lord
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11863; -- Azore Aldamort
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11863; -- Azore Aldamort
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=11864; -- Tammra Windfield
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=11864; -- Tammra Windfield
UPDATE `creature_template` SET `fire_res`=25 WHERE `entry`=13737; -- Marandis' Sister
UPDATE `creature_template` SET `nature_res`=25 WHERE `entry`=13737; -- Marandis' Sister
UPDATE `creature_template` SET `frost_res`=25 WHERE `entry`=13737; -- Marandis' Sister
UPDATE `creature_template` SET `shadow_res`=25 WHERE `entry`=13737; -- Marandis' Sister
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=13839; -- Royal Dreadguard
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14471; -- Setis
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14471; -- Setis
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14471; -- Setis
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14471; -- Setis
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14471; -- Setis
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14748; -- Vilebranch Kidnapper
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14861; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14861; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14861; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14861; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14861; -- Blood Steward of Kirtonos
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=14983; -- Field Marshal Oslight
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=14983; -- Field Marshal Oslight
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=14983; -- Field Marshal Oslight
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=14983; -- Field Marshal Oslight
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=14983; -- Field Marshal Oslight
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=15162; -- Scarlet Inquisitor
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=15162; -- Scarlet Inquisitor
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=15162; -- Scarlet Inquisitor
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=15162; -- Scarlet Inquisitor
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=15162; -- Scarlet Inquisitor
UPDATE `creature_template` SET `fire_res`=0 WHERE `entry`=15202; -- Vyral the Vile
UPDATE `creature_template` SET `nature_res`=0 WHERE `entry`=15202; -- Vyral the Vile
UPDATE `creature_template` SET `frost_res`=0 WHERE `entry`=15202; -- Vyral the Vile
UPDATE `creature_template` SET `shadow_res`=0 WHERE `entry`=15202; -- Vyral the Vile
UPDATE `creature_template` SET `arcane_res`=0 WHERE `entry`=15202; -- Vyral the Vile


-- End of migration.
END IF;
END??
DELIMITER ;
CALL add_migration();
DROP PROCEDURE IF EXISTS add_migration;
