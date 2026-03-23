#include "ScriptMgr.h"
#include "Player.h"
#include "GossipDef.h"
#include "ScriptedGossip.h"
#include "GameObject.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "ObjectMgr.h"
#include "Log.h"
#include "World.h"
#include "Chat.h"
#include <algorithm>
#include <random>
#include <vector>
#include <string>
#include <ctime>

struct ProfessionOrder
{
    uint32 id;
    uint8 category;
    uint32 item_id;
    uint32 item_count;
    uint32 deliveries_left;
    float xp_mult;
    float money_mult;
    uint8 min_level;
};

class ProfessionOrdersMgr
{
public:
    static ProfessionOrdersMgr* instance()
    {
        static ProfessionOrdersMgr instance;
        return &instance;
    }

    std::vector<ProfessionOrder> GetOrdersForPlayer(uint32 guid)
    {
        std::vector<ProfessionOrder> orders;
        
        QueryResult result = WorldDatabase.Query("SELECT id, category, item_id, item_count, deliveries_left, reward_xp_mult, reward_money_mult, min_level FROM mod_profession_orders_player WHERE player_guid = {}", guid);
        
        if (result)
        {
            do
            {
                Field* fields = result->Fetch();
                orders.push_back({
                    fields[0].Get<uint32>(),
                    fields[1].Get<uint8>(),
                    fields[2].Get<uint32>(),
                    fields[3].Get<uint32>(),
                    fields[4].Get<uint32>(),
                    fields[5].Get<float>(),
                    fields[6].Get<float>(),
                    fields[7].Get<uint8>()
                });
            } while (result->NextRow());
        }
        else
        {
            GenerateOrdersForPlayer(guid);
            return GetOrdersForPlayer(guid);
        }

        return orders;
    }

    void RefreshOrdersForPlayer(uint32 guid)
    {
        WorldDatabase.Execute("DELETE FROM mod_profession_orders_player WHERE player_guid = {}", guid);
        GenerateOrdersForPlayer(guid);
    }

private:
    void GenerateOrdersForPlayer(uint32 guid)
    {
        PickRandomOrdersForPlayer(guid, 0, 5);
        PickRandomOrdersForPlayer(guid, 1, 5);
    }

    void PickRandomOrdersForPlayer(uint32 guid, uint8 category, uint32 count)
    {
        std::string subclassFilter = (category == 0) ? "6, 7, 9" : "1, 4, 10, 12, 13";

        QueryResult result = WorldDatabase.Query("SELECT entry, RequiredLevel, ItemLevel, Quality, BuyPrice "
                                               "FROM item_template "
                                               "WHERE class = 7 AND subclass IN ({}) "
                                               "AND bonding <> 1 AND name <> '' AND BuyPrice > 0 "
                                               "ORDER BY RAND() LIMIT {}", subclassFilter, count);

        if (!result) return;

        uint32 maxDeliveries = sConfigMgr->GetOption<uint32>("ProfessionOrders.MaxDeliveriesPerOrder", 5);

        do
        {
            Field* fields = result->Fetch();
            uint32 entry = fields[0].Get<uint32>();
            uint32 reqLevel = fields[1].Get<uint32>();
            uint32 itemLevel = fields[2].Get<uint32>();
            uint32 quality = fields[3].Get<uint32>();

            uint32 itemCount = 20;
            if (itemLevel >= 70) itemCount = 5;
            else if (itemLevel >= 40) itemCount = 10;
            else if (itemLevel >= 20) itemCount = 15;

            if (quality > 1) itemCount = std::max(1u, itemCount / 2);

            WorldDatabase.Execute("INSERT INTO mod_profession_orders_player (player_guid, category, item_id, item_count, deliveries_left, reward_xp_mult, reward_money_mult, min_level) "
                                  "VALUES ({}, {}, {}, {}, {}, {}, {}, {})",
                                  guid, category, entry, itemCount, maxDeliveries, 1.0f, 1.0f, (uint8)std::max(1u, reqLevel));

        } while (result->NextRow());
    }
};

class ProfessionOrdersWorld : public WorldScript
{
public:
    ProfessionOrdersWorld() : WorldScript("ProfessionOrdersWorld") { }

    void OnStartup() override
    {
        LOG_INFO("module", "Profession Orders (Per-Player) loaded.");
    }
};

class ProfessionOrdersBoard : public GameObjectScript
{
public:
    ProfessionOrdersBoard() : GameObjectScript("ProfessionOrdersBoard") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!sConfigMgr->GetOption<bool>("ProfessionOrders.Enable", true))
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "|cFF0000FF--- Tablero de Pedidos ---|r", GOSSIP_SENDER_MAIN, 0);

        std::vector<ProfessionOrder> playerOrders = ProfessionOrdersMgr::instance()->GetOrdersForPlayer(player->GetGUID().GetCounter());

        for (auto const& order : playerOrders)
        {
            if (player->GetLevel() < order.min_level)
                continue;

            ItemTemplate const* item = sObjectMgr->GetItemTemplate(order.item_id);
            if (!item) continue;

            std::string itemName = item->Name1;
            if (ItemLocale const* il = sObjectMgr->GetItemLocale(item->ItemId))
                sObjectMgr->GetLocaleString(il->Name, player->GetSession()->GetSessionDbLocaleIndex(), itemName);

            std::string icon = (order.category == 0 ? "|TInterface\\Icons\\INV_Misc_Herb_01:16:16|t " : "|TInterface\\Icons\\INV_Hammer_11:16:16|t ");
            std::string orderText = icon + itemName + " x" + std::to_string(order.item_count) + " (" + std::to_string(order.deliveries_left) + " rest)";

            AddGossipItemFor(player, GOSSIP_ICON_BATTLE, orderText, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + order.id);
        }

        if (player->IsGameMaster())
            AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "|cFFFF0000[GM] Rotar Mis Pedidos Ahora|r", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 999);

        SendGossipMenuFor(player, 1, go->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* go, uint32 /*sender*/, uint32 action) override
    {
        if (action < GOSSIP_ACTION_INFO_DEF)
            return false;

        uint32 playerGuid = player->GetGUID().GetCounter();

        if (action == GOSSIP_ACTION_INFO_DEF + 999 && player->IsGameMaster())
        {
            ProfessionOrdersMgr::instance()->RefreshOrdersForPlayer(playerGuid);
            OnGossipHello(player, go);
            return true;
        }

        if (action == GOSSIP_ACTION_INFO_DEF + 888)
        {
            OnGossipHello(player, go);
            return true;
        }

        if (action >= GOSSIP_ACTION_INFO_DEF + 2000)
        {
            uint32 orderDbId = action - (GOSSIP_ACTION_INFO_DEF + 2000);
            
            QueryResult result = WorldDatabase.Query("SELECT item_id, item_count, deliveries_left, reward_xp_mult, reward_money_mult FROM mod_profession_orders_player WHERE id = {} AND player_guid = {}", orderDbId, playerGuid);
            if (!result) return false;

            Field* fields = result->Fetch();
            uint32 itemId = fields[0].Get<uint32>();
            uint32 itemCount = fields[1].Get<uint32>();
            uint32 deliveriesLeft = fields[2].Get<uint32>();
            float xpMult = fields[3].Get<float>();
            float moneyMult = fields[4].Get<float>();

            if (player->HasItemCount(itemId, itemCount))
            {
                player->DestroyItemCount(itemId, itemCount, true);
                uint32 moneyReward = sConfigMgr->GetOption<uint32>("ProfessionOrders.BaseMoneyReward", 10000) * moneyMult;
                uint32 xpReward = sConfigMgr->GetOption<uint32>("ProfessionOrders.BaseXPReward", 5000) * xpMult;

                player->ModifyMoney((int32)moneyReward);
                player->GiveXP(xpReward, nullptr);

                if (deliveriesLeft > 1)
                    WorldDatabase.Execute("UPDATE mod_profession_orders_player SET deliveries_left = deliveries_left - 1 WHERE id = {}", orderDbId);
                else
                    WorldDatabase.Execute("DELETE FROM mod_profession_orders_player WHERE id = {}", orderDbId);

                ChatHandler(player->GetSession()).SendNotification("Pedido entregado con exito!");
                player->CastSpell(player, 63660, true);
            }
            else
                ChatHandler(player->GetSession()).SendNotification("No tienes los materiales necesarios.");

            CloseGossipMenuFor(player);
            return true;
        }

        uint32 orderDbId = action - GOSSIP_ACTION_INFO_DEF;
        QueryResult result = WorldDatabase.Query("SELECT item_id, item_count, reward_xp_mult, reward_money_mult, category FROM mod_profession_orders_player WHERE id = {} AND player_guid = {}", orderDbId, playerGuid);
        
        if (result)
        {
            Field* fields = result->Fetch();
            uint32 itemId = fields[0].Get<uint32>();
            uint32 itemCount = fields[1].Get<uint32>();
            float xpMult = fields[2].Get<float>();
            float moneyMult = fields[3].Get<float>();
            uint8 category = fields[4].Get<uint8>();

            ItemTemplate const* item = sObjectMgr->GetItemTemplate(itemId);
            if (!item) return false;

            std::string itemName = item->Name1;
            if (ItemLocale const* il = sObjectMgr->GetItemLocale(item->ItemId))
                sObjectMgr->GetLocaleString(il->Name, player->GetSession()->GetSessionDbLocaleIndex(), itemName);

            uint32 moneyReward = sConfigMgr->GetOption<uint32>("ProfessionOrders.BaseMoneyReward", 10000) * moneyMult;
            uint32 xpReward = sConfigMgr->GetOption<uint32>("ProfessionOrders.BaseXPReward", 5000) * xpMult;

            ClearGossipMenuFor(player);
            
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "|cFF0000FF--- Confirmar Entrega ---|r", GOSSIP_SENDER_MAIN, 0);
            
            // Usamos el icono genérico de categoría ya que IconName no está disponible directamente
            std::string catIcon = (category == 0 ? "|TInterface\\Icons\\INV_Misc_Herb_01:20:20|t " : "|TInterface\\Icons\\INV_Hammer_11:20:20|t ");
            std::string itemReqText = catIcon + itemName + " x" + std::to_string(itemCount);
            AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, itemReqText, GOSSIP_SENDER_MAIN, 0);

            std::string rewardText = "|cFF00FF00Recompensas:|r\n- Oro: " + std::to_string(moneyReward / 10000) + "g\n- XP: " + std::to_string(xpReward);
            AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, rewardText, GOSSIP_SENDER_MAIN, 0);

            AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "|cFF00FF00[ENTREGAR PEDIDO]|r", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2000 + orderDbId);
            AddGossipItemFor(player, GOSSIP_ICON_TALK, "|cFFFF0000[REGRESAR]|r", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 888);

            SendGossipMenuFor(player, 1, go->GetGUID());
            return true;
        }

        return false;
    }
};

void AddSC_mod_profession_orders()
{
    new ProfessionOrdersWorld();
    new ProfessionOrdersBoard();
}
