#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include <array>
#include <io.h>
#include <fcntl.h>
#include <algorithm>
#include <string>
#include <sstream>
#include <filesystem>
#include <map>
#include "pugixml.hpp"
#include "CEventManager.h"
#include "ItemsAction.h"
#include "UOD_Arena.h"
#include <tuple>
#include <ctime>
 

struct MSG_BuyPremiumStore
{
	PacketHeader Header;
	short id;
	short gPrice;
	STRUCT_ITEM items;
	short Quant;
	int Aba;
	int Page;
	char Categoria[128];
	char Nickname[16];
};

struct MSG_ReqPremiumStore
{
    PacketHeader Header;
    short Aba;
    short Page;
};

struct MSG_CASHSHOPINFO
{
	PacketHeader Header;

	char Name[32];
	STRUCT_ITEM FreeReward[65];
	short price[65];
	short amount[65];
	short promo[65];
	short slotfree[65];
	short Aba;
	short Page;
	STRUCT_ITEMDATE LastUpdate;
};

void SendCashShop(int clientId)
{
	MSG_CASHSHOPINFO packet{};
	packet.Header.PacketId = 0xAF1;
	packet.Header.Size = sizeof packet;

	const auto& daily = pUser[clientId].StoreInfo;


	if (daily.AbaId == -1)
	{
		pUser[clientId].AddMessage(reinterpret_cast<BYTE*>(&packet), sizeof packet);

		return;
	}

	const auto& quest = std::find_if(std::begin(sServer.CashShopInfo), std::end(sServer.CashShopInfo), [&](const TOD_CashShopInfo& info) {
		return info.AbaId == daily.AbaId;
		});

	if (quest == std::end(sServer.CashShopInfo))
		return;

	strncpy_s(packet.Name, quest->AbaName.c_str(), sizeof packet.Name);


	for (int i = 0; i < 65; i++)
	{
		packet.FreeReward[i] = quest->FreeReward[i].Item;
		packet.price[i] = quest->FreeReward[i].Price;
		packet.promo[i] = quest->FreeReward[i].Promo;
		packet.amount[i] = quest->FreeReward[i].Amount;
		packet.slotfree[i] = quest->FreeReward[i].SlotFree;
	}


	packet.Aba = daily.AbaId;
	packet.Page = 0;
	packet.LastUpdate = daily.LastUpdate;  
	SendSignalParm(clientId, clientId, RefreshGoldPacket, pUser[clientId].User.Cash);
	pUser[clientId].AddMessage(reinterpret_cast<BYTE*>(&packet), sizeof packet);
}

bool ReadCashShop()
{
	const std::string filename = "Data\\CashShop.xml";
	if (!std::filesystem::exists(filename))
		return false;

	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(filename.c_str(), pugi::parse_full);
	if (!result)
	{
		//std::cout << "parsed with errors, attr value: [" << doc.child("node").attribute("attr").value() << "]\n";
		//std::cout << "Error description: " << result.description() << "\n";
		//std::cout << "Error offset: " << result.offset << " (error at [..." << (doc.text().as_string() + result.offset) << "]\n\n";

		return false;
	}

	sServer.CashShopInfo.clear();

	auto lojasNode = doc.child("lojas");
	for (auto AbaStoreNode = lojasNode.child("AbaStore"); AbaStoreNode; AbaStoreNode = AbaStoreNode.next_sibling("AbaStore"))
	{
		TOD_CashShopInfo pAba{};
		pAba.AbaId = std::stoi(AbaStoreNode.child_value("id"));
		pAba.AbaName = AbaStoreNode.child_value("name");


		{
			auto rewardNode = AbaStoreNode.child("rewards");

			auto readReward = [](pugi::xml_node node, std::array<TOD_CashShopInfo_RewardItem, 65>& reward) {
				auto items = node.child("items");
				if (items != nullptr)
				{
					for (auto itemNode = items.child("item"); itemNode; itemNode = itemNode.next_sibling("item"))
					{
						auto index = itemNode.attribute("index").as_uint();
						if (index >= reward.size())
							continue;

						STRUCT_ITEM item{};
						item.Index = itemNode.attribute("itemId").as_int(0);
						if (item.Index <= 0 || item.Index >= MAX_ITEMLIST)
							continue;

						for (int i = 0; i < 3; i++)
						{
							std::string childEffectName = "ef" + std::to_string(i);
							std::string childEffectValueName = "efv" + std::to_string(i);

							item.Effect[i].Index = itemNode.attribute(childEffectName.c_str()).as_int(0);
							item.Effect[i].Value = itemNode.attribute(childEffectValueName.c_str()).as_int(0);
						}

						reward[index].Amount = itemNode.attribute("amount").as_int(1);
						reward[index].Price = itemNode.attribute("price").as_int(1);
						reward[index].Promo = itemNode.attribute("promo").as_int(1);
						reward[index].SlotFree = itemNode.attribute("slotfree").as_int(1);
						reward[index].Item = item;
					}
				}
				};

			readReward(rewardNode.child("Lista"), pAba.FreeReward);

			sServer.CashShopInfo.push_back(pAba);
		}
	}

	return true;
}

/*Sistema de premiunStore*/
bool CUser::RequestPremiunStore(PacketHeader* Header)
{
    if (pMob[clientId].Mobs.Player.Status.curHP == 0 || pUser[clientId].Status != 22)
    {
        SendHpMode(clientId);

        AddCrackError(clientId, 140, 140);
        return true;
    }

	ReadCashShop();

    MSG_ReqPremiumStore* p = (MSG_ReqPremiumStore*)(Header);
    StoreInfo.AbaId = p->Aba;
    SendCashShop(clientId);
    return true;
}

bool CUser::RequestBuyDonateShop(PacketHeader* Header)
{
	if (pMob[clientId].Mobs.Player.Status.curHP == 0 || pUser[clientId].Status != 22)
	{
		SendHpMode(clientId);
		AddCrackError(clientId, 140, 140);
		return true;
	}

	MSG_BuyPremiumStore* p = (MSG_BuyPremiumStore*)(Header);

	// Iterar sobre as abas no seu arquivo XML
	for (const auto& abaStore : sServer.CashShopInfo)
	{
		if (abaStore.AbaId != p->Aba)
		{ 
			continue;
		}

		// Iterar sobre os itens da aba atual
		for (const auto& reward : abaStore.FreeReward)
		{
			if (reward.Price != p->gPrice)
			{ 
				continue;
			}

			if (!IsItemsEqual(reward.Item, p->items))
			{ 
				continue;
			}

			if (reward.Item.Index != p->items.Index)
			{ 
				continue;
			}
			 

			// Verificar se o ID e os itens correspondem 
			if (reward.Item.Index == p->items.Index)
			{
				if (reward.SlotFree != -1 && reward.SlotFree <= 0)
				{
					SendClientMessage(clientId, "Item esgotado no momento. Aguarde a reposição.");
					return true;
				}

				BYTE giftId = 0;
				bool isGift = reward.Item.hasAdd(EF_GIFTID, giftId);

				int curPrice = reward.Price; // Preço da aba correspondente a p->id

				unsigned int totalPrice = curPrice * p->Quant;
				int userId = clientId;

				if (User.Cash < totalPrice)
				{
					SendClientMessage(clientId, "Você não possui Cash suficientes.");

					return true;
				}

				if (reward.SlotFree == -1)
				{
					SendClientMessage(clientId, "Não esta disponível");

					return true;
				}
				if (reward.SlotFree < p->Quant)
				{
					SendClientMessage(clientId, "Limite de compra de %d", reward.SlotFree);

					return true;
				}

				int freeSlot = GetInventoryAmount(userId, 0);
				if (freeSlot < p->Quant)
				{
					if (userId != clientId)
						SendClientMessage(clientId, "O outro jogador não possui espaço no inventário para receber o presente!");
					else
						SendClientMessage(clientId, "Não possui espaço suficiente no inventário");

					return true;
				}

				for (int i = 0; i < p->Quant; ++i)
				{
					INT32 slotId = GetFirstSlot(userId, 0);
					if (slotId == -1)
					{
						SendClientMessage(clientId, "Não possui espaço suficiente no inventário");

						return true;
					}

					pMob[userId].Mobs.Player.Inventory[slotId] = reward.Item;

					/*if (reward.SlotFree != -1)
						reward.SlotFree--;*/

					SendItem(userId, SlotType::Inv, slotId, &pMob[userId].Mobs.Player.Inventory[slotId]);

					if (clientId != userId)
					{
						Log(userId, LOG_INGAME, "Recebido presente de %s. Item %s %s no slot %d", pMob[clientId].Mobs.Player.Name, ItemList[reward.Item.Index].Name, reward.Item.toString().c_str(), slotId);
						User.Cash -= 50;
					}
					else
						Log(userId, LOG_INGAME, "Adicionado o item %s %s no slot %d", reward.Item.toString().c_str(), ItemList[reward.Item.Index].Name, slotId);

					if (!isGift)
					{
						User.Cash -= reward.Price;

						if (userId != clientId)
							SendClientMessage(userId, "Você recebeu um presente de %s da Store: [%s]", pMob[clientId].Mobs.Player.Name, ItemList[reward.Item.Index].Name);
					}
					else
						User.SingleGift |= (uint64_t(1) << giftId);
				}

				Log(clientId, LOG_INGAME, "Compra item DONATE [%s] %s preço %hd. Quantidade comprado: %d. Enviado para (%s) %s", ItemList[reward.Item.Index].Name,
					reward.Item.toString().c_str(), reward.Price, p->Quant, pMob[userId].Mobs.Player.Name, pUser[userId].User.Username);

				Log(SERVER_SIDE, LOG_INGAME, "%s - Compra item DONATE [%s]%s preço %hd. Quantidade comprado: %d. Quantidades restantes: %d. Enviado para (%s) %s", User.Username, ItemList[reward.Item.Index].Name,
					reward.Item.toString().c_str(), reward.Price, p->Quant, reward.SlotFree, pMob[userId].Mobs.Player.Name, pUser[userId].User.Username);

				Log(clientId, LOG_INGAME, "Cash restante na conta: %u", User.Cash);
				LogPlayer(clientId, "Comprou o item %s na loja cash por %hd", ItemList[reward.Item.Index].Name, reward.Price);

				SendClientMessage(clientId, "Você comprou %d %s por um total de %d. Restam %d Cash.", p->Quant, ItemList[reward.Item.Index].Name, totalPrice, User.Cash);
				SendSignalParm(clientId, clientId, RefreshGoldPacket, User.Cash);

				return true;
			}
		}
	}

	return false;
}


bool CUser::IsItemsEqual(const STRUCT_ITEM& item1, const STRUCT_ITEM& item2)
{
	// Comparar os campos relevantes dos itens, por exemplo, índices de efeito, valores, etc.
	// Aqui você deve implementar a lógica de comparação específica do seu jogo
	return (item1.Index == item2.Index &&
		item1.Effect[0].Index == item2.Effect[0].Index &&
		item1.Effect[0].Value == item2.Effect[0].Value &&
		item1.Effect[1].Index == item2.Effect[1].Index &&
		item1.Effect[1].Value == item2.Effect[1].Value &&
		item1.Effect[2].Index == item2.Effect[2].Index &&
		item1.Effect[2].Value == item2.Effect[2].Value
		// Continue comparando os outros campos necessários...
		);
}