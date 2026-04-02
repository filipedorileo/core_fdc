#include "cServer.h"
#include "Basedef.h"
#include "GetFunc.h"
#include "SendFunc.h"

ItemRoll_ ItemRoll[MAX_ROULETTEPACK]; 

char* GetItemName(STRUCT_ITEM* item)
{
	auto itemId = item->Index;
	return ItemList[itemId].Name;
}

bool GirarRoleta(const uint16_t clientId)
{
	auto BoxSlot = pMob[clientId].Mobs.Roleta.BauSlot;

	if (BoxSlot < 0 || BoxSlot >= 60)
		return false;

	auto BoxId = GetItemAbility(&pMob[clientId].Mobs.Player.Inventory[BoxSlot], EF_INFORMATION);

	if (ItemRoll[BoxId].Status == false)
	{
		SendClientMessage(clientId, "Roleta desativada temporariamente");
		return true;
	}
	if (pMob[clientId].Mobs.Player.Inventory[BoxSlot].Index != 5381)
	{
		SendClientMessage(clientId, "Selecione uma caixa para ser aberta");
		return false;
	}


	if (pMob[clientId].DropRoll.receive.Index != 0)
	{
		SendClientMessage(clientId, "Retire sua recompensa para usar novamente");
		return false;
	}

	auto usedSlot = GetFirstSlot(clientId, 0);

	if (usedSlot < 0)
	{
		SendClientMessage(clientId, "Não possui espaço para negociar");
		return false;
	}

	if (ItemRoll[BoxId].KeyId >= 0)
	{
		char keySlot = -1;

		for (int i = 0; i < 64; i++)
		{
			if (pMob[clientId].Mobs.Player.Inventory[i].Index == 5382)
			{
				for (int a = 0; a < 3; a++)
				{
					
					/*if (pMob[clientId].Mobs.Player.Inventory[i].Effect[a].Index == EF_INFORMATION)
					{
						if (pMob[clientId].Mobs.Player.Inventory[i].Effect[a].Value == ItemRoll[BoxId].KeyId)
						{
							keySlot = i;
							break;
						}
					}*/
				}
				keySlot = i;
				break;
				if (keySlot >= 0)
					break;
			}
		}

		if (keySlot < 0)
		{
			SendClientMessage(clientId, "Não possui a chave para esta caixa");
			return false;
		}
		else
		{
			AmountMinus(&pMob[clientId].Mobs.Player.Inventory[keySlot]);
			SendItem(clientId, SlotType::Inv, keySlot, &pMob[clientId].Mobs.Player.Inventory[keySlot]);
		}
	}

	MSG_RollItem packet;
	memset(&packet, 0, sizeof MSG_RollItem);
	packet.Header.Size = sizeof MSG_RollItem;
	packet.Header.PacketId = 0xF06;
	packet.Header.ClientId = 0x7530;
	packet.level = BoxId;

	if (ItemRoll[BoxId].HasSuperDrop == true)
		packet.evol = pMob[clientId].DropRoll.evol[BoxId];
	else
		packet.evol = -1;

	bool SuperDrop = false;

	// Começa

	if (ItemRoll[BoxId].HasSuperDrop == true)
	{
		if (pMob[clientId].DropRoll.evol[BoxId] >= 100)
		{
			SuperDrop = true;
			pMob[clientId].DropRoll.evol[BoxId] = 0;
		}
	}

	if (SuperDrop == false || ItemRoll[BoxId].HasSuperDrop == false)
	{
		auto chance = 0;
		for (int i = 0; i < 50; i++)
			if (ItemRoll[BoxId].Roll[i].random > 0)
				chance += ItemRoll[BoxId].Roll[i].random;

		auto random = 1 + (Rand() % chance);
		int soma = 0;

		for (int i = 0; i < 50; i++)
		{
			if (ItemRoll[BoxId].Roll[i].item.Index == 0 || ItemRoll[BoxId].Roll[i].random == 0)
				continue;

			if (random > soma && random <= soma + ItemRoll[BoxId].Roll[i].random)
			{
				auto slot = Rand() % 20;
				packet.slot = slot;
				memcpy(&packet.item[slot], &ItemRoll[BoxId].Roll[i].item, 8);
				packet.rare[slot] = ItemRoll[BoxId].Roll[i].rare;
				memcpy(&pMob[clientId].DropRoll.receive, &ItemRoll[BoxId].Roll[i].item, 8);
				pMob[clientId].Mobs.Roleta.DropMsg = ItemRoll[BoxId].Roll[i].sendMsg;

				if (ItemRoll[BoxId].HasSuperDrop == true)
				{
					auto value = pMob[clientId].DropRoll.evol[BoxId] + ItemRoll[BoxId].Roll[i].evolBar;

					if (value <= 0)
						pMob[clientId].DropRoll.evol[BoxId] = 0;
					if (value > 100)
						pMob[clientId].DropRoll.evol[BoxId] = 100;
					else
						pMob[clientId].DropRoll.evol[BoxId] = value;
				}

				break;
			}
			else
				soma += ItemRoll[BoxId].Roll[i].random;
		}

		for (int a = 0; a < 20; a++)
		{
			if (a != packet.slot)
			{
				auto random = 1 + (Rand() % chance);
				int soma = 0;

				for (int i = 0; i < 50; i++)
				{
					if (ItemRoll[BoxId].Roll[i].item.Index == 0 || ItemRoll[BoxId].Roll[i].random == 0)
						continue;

					if (random > soma && random <= soma + ItemRoll[BoxId].Roll[i].random)
					{
						memcpy(&packet.item[a], &ItemRoll[BoxId].Roll[i].item, 8);
						packet.rare[a] = ItemRoll[BoxId].Roll[i].rare;
						break;
					}
					else
						soma += ItemRoll[BoxId].Roll[i].random;
				}
			}
		}
	}
	else
	{
		/*
		auto stack = 1;
		auto missionType = MISSAO_SUPERPACKIT;
		CheckMission::DoCheck(client, missionType, stack, NULL, NULL, NULL, NULL);
		*/
		auto chance = 0;
		for (int i = 0; i < 50; i++)
			if (ItemRoll[BoxId].Roll[i].superDrop == TRUE)
				chance += ItemRoll[BoxId].Roll[i].random;

		auto random = 1 + (Rand() % chance);
		int soma = 0;

		for (int i = 0; i < 50; i++)
		{
			if (ItemRoll[BoxId].Roll[i].item.Index == 0 || ItemRoll[BoxId].Roll[i].random == 0 || ItemRoll[BoxId].Roll[i].superDrop == false)
				continue;

			if (random > soma && random <= soma + ItemRoll[BoxId].Roll[i].random)
			{
				auto slot = Rand() % 20;
				packet.slot = slot;
				memcpy(&packet.item[slot], &ItemRoll[BoxId].Roll[i].item, 8);
				packet.rare[slot] = ItemRoll[BoxId].Roll[i].rare;
				memcpy(&pMob[clientId].DropRoll.receive, &ItemRoll[BoxId].Roll[i].item, 8);
				pMob[clientId].Mobs.Roleta.DropMsg = ItemRoll[BoxId].Roll[i].sendMsg;
				break;
			}
			else
				soma += ItemRoll[BoxId].Roll[i].random;
		}

		for (int a = 0; a < 20; a++)
		{
			if (a != packet.slot)
			{
				auto random = 1 + (Rand() % chance);
				int soma = 0;

				for (int i = 0; i < 50; i++)
				{
					if (ItemRoll[BoxId].Roll[i].item.Index == 0 || ItemRoll[BoxId].Roll[i].random == 0 || ItemRoll[BoxId].Roll[i].superDrop == false)
						continue;

					if (random > soma && random <= soma + ItemRoll[BoxId].Roll[i].random)
					{
						memcpy(&packet.item[a], &ItemRoll[BoxId].Roll[i].item, 8);
						packet.rare[a] = ItemRoll[BoxId].Roll[i].rare;
						break;
					}
					else
						soma += ItemRoll[BoxId].Roll[i].random;
				}
			}
		}
	}

	pMob[clientId].Mobs.Roleta.BauId = BoxId;
	pUser[clientId].AddMessage((BYTE*)&packet, sizeof MSG_RollItem);

	AmountMinus(&pMob[clientId].Mobs.Player.Inventory[pMob[clientId].Mobs.Roleta.BauSlot]);
	SendItem(clientId, SlotType::Inv, pMob[clientId].Mobs.Roleta.BauSlot, &pMob[clientId].Mobs.Player.Inventory[pMob[clientId].Mobs.Roleta.BauSlot]);
	  





	return false;
}

bool GetRoletaReward(const uint16_t clientId, bool login)
{
	if (pMob[clientId].DropRoll.receive.Index != 0)
	{
		auto usedSlot = GetFirstSlot(clientId, 0);
		if (usedSlot < 0)
		{
			if (login == false)
				SendClientMessage(clientId, "Não possui espaço para negociar");
			return false;
		}
		else
		{
			SendClientMessage(clientId, "Recompensa retirada com sucesso");

			if (pMob[clientId].Mobs.Roleta.DropMsg == 1)
			{
				SendColorChat(TNColor::Yellow, strfmt("[Servidor] %s obteve %s na roleta", pMob[clientId].Mobs.Player.Name,
					GetItemName(&pMob[clientId].DropRoll.receive)));
			}

			PutItem(clientId, &pMob[clientId].DropRoll.receive);
			memset(&pMob[clientId].DropRoll.receive, 0, 8);
			return false;
		}
	}

	return false;
}

bool CUser::RequestOpenRoulette(p373* pack)
{
	auto BoxId = GetItemAbility(&pMob[clientId].Mobs.Player.Inventory[pack->SrcSlot], EF_INFORMATION);

	SendItem(clientId, SlotType::Inv, pack->SrcSlot, &pMob[clientId].Mobs.Player.Inventory[pack->SrcSlot]);

	if (ItemRoll[BoxId].Status == false)
	{
		SendClientMessage(clientId, "Roleta desativada temporariamente");
		return true;
	}

	if (pMob[clientId].DropRoll.receive.Index != 0)
		GetRoletaReward(clientId, false);

	MSG_SendRollInfo packet;
	memset(&packet, 0, sizeof MSG_SendRollInfo);
	packet.Header.Size = sizeof MSG_SendRollInfo;
	packet.Header.PacketId = 0xF05;
	packet.Header.ClientId = 0x7530;

	packet.boxId = BoxId;
	packet.KeyId = ItemRoll[BoxId].KeyId;

	if (ItemRoll[BoxId].HasSuperDrop == true)
		packet.evol = pMob[clientId].DropRoll.evol[BoxId];
	else
		packet.evol = -1;

	for (int i = 0; i < 11; i++)
	{
		if (ItemRoll[BoxId].ShowSlots[i] == -1)
			packet.item[i].Index = 0;
		else if (ItemRoll[BoxId].ShowSlots[i] == -2)
			packet.item[i].Index = 5900;
		else if (ItemRoll[BoxId].ShowSlots[i] == -3)
			packet.item[i].Index = 5901;
		else if (ItemRoll[BoxId].ShowSlots[i] == -4)
			packet.item[i].Index = 5902;
		else
			memcpy(&packet.item[i], &ItemRoll[BoxId].Roll[ItemRoll[BoxId].ShowSlots[i]].item, 8);
	}

	pUser[clientId].AddMessage((BYTE*)&packet, sizeof MSG_SendRollInfo);

	pMob[clientId].Mobs.Roleta.BauSlot = pack->SrcSlot;

	return true;
}
