-- Tabla actualizada para pedidos POR PERSONAJE
DROP TABLE IF EXISTS `mod_profession_orders_player`;
CREATE TABLE `mod_profession_orders_player` (
                                                `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
                                                `player_guid` INT UNSIGNED NOT NULL,
                                                `category` TINYINT UNSIGNED NOT NULL DEFAULT 0,
                                                `item_id` INT UNSIGNED NOT NULL,
                                                `item_count` INT UNSIGNED NOT NULL DEFAULT 1,
                                                `deliveries_left` INT UNSIGNED NOT NULL DEFAULT 5,
                                                `reward_xp_mult` FLOAT NOT NULL DEFAULT 1.0,
                                                `reward_money_mult` FLOAT NOT NULL DEFAULT 1.0,
                                                `min_level` TINYINT UNSIGNED NOT NULL DEFAULT 1,
                                                `last_refresh` TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                                                PRIMARY KEY (`id`),
                                                INDEX `idx_player_guid` (`player_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Tableros (Se mantienen igual)
DELETE FROM `gameobject_template` WHERE `entry` IN (180000, 180001);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`, `AIName`, `ScriptName`) VALUES
                                                                                                                                                                                                                                                                                                                                                                                         (180000, 2, 6901, 'Tablero de Pedidos de la Alianza', '', '', '', 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', 'ProfessionOrdersBoard'),
                                                                                                                                                                                                                                                                                                                                                                                         (180001, 2, 3053, 'Tablero de Pedidos de la Horda', '', '', '', 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '', 'ProfessionOrdersBoard');
