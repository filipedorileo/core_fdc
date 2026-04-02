#include "UOD_Arena.h"
#include "GetFunc.h"
#include "SendFunc.h"
#include <ctime>
#include "cEventHit.h"

CEventHit::CEventHit()
{
	hs_MinAreaPos.X = 1364;
	hs_MinAreaPos.Y = 1466;

	hs_MaxAreaPos.X = 1356;
	hs_MaxAreaPos.Y = 1452;
}

//1364  1466     1356 1452     

constexpr std::array<STRUCT_POSITION, 2> playerPosition =
{
	{
		{ 1364, 1466 },
		{ 1356, 1452 }
	}
};

bool CEventHit::entry(int usr, int npc)
{
	int len = 0;

	for (int i = 1; i < 1000; i++)
	{
		if (usr == i || pUser[i].Status != 22) continue;

		if (on_area(i) && memcmp(pUser[usr].MacAddress, pUser[i].MacAddress, 18) == 0 && pUser[usr].IP == pUser[i].IP)
		{
			len++;
			continue;
		}
	}

	if (len > 0)
	{
		SendClientMessage(usr, "Somente uma conta por PC.");
		return false;
	}

	len = 0;

	for (int i = 1; i < 1000; i++)
	{
		if (usr == i || pUser[i].Status != 22) continue;

		if (on_area(i) && pUser[i].IP == pUser[usr].IP)
		{
			len++;
			continue;
		}
	}

	if (len > 1)
	{
		SendClientMessage(usr, "Somente 1 IP por rede.");
		return false;
	}

	if (pMob[usr].Mobs.Player.Status.Level <= 400 && pMob[usr].Mobs.Player.Status.Level != 0)
	{
		SendClientMessage(usr, "Somente personagem nível 1 pode entrar na área do evento.");
		return false;
	}


	const STRUCT_POSITION& position = *select_randomly(std::begin(playerPosition), std::end(playerPosition));


	Teleportar(usr, position.X, position.Y);


	return true;
}

bool CEventHit::progress(int usr, int npc)
{
	if (usr <= 0 || usr >= 1000 || npc < 1000 || npc >= 30000) return false;

	if (on_area(usr))
	{
		CMob* mob = (CMob*)&pMob[npc];
		CMob* spw = (CMob*)&pMob[usr];

		if (!spw || !mob) return false;

		if (mob->Name() != ChiefName)
			return false;
		

		int FairyIndex = spw->Mobs.Player.Equip[13].Index;

		int TotalHit = 300;

		if (FairyIndex == m_FairyLv0)
			TotalHit = 200;

		if (FairyIndex == m_FairyLv1)
			TotalHit = 150;

		if (FairyIndex == m_FairyLv2)
			TotalHit = 150;


		spw->AttackEventCount++;

		SendCounterMob(usr, spw->AttackEventCount, TotalHit);

		if (spw->AttackEventCount >= TotalHit)
		{
			spw->AttackEventCount = 0; 
			int clientId = usr;

			STRUCT_ITEM Item;
			memset(&Item, 0, sizeof(STRUCT_ITEM));
			Item.Index = m_RewardPrize;
			Item.Effect[0].Index = 61;
			Item.Effect[0].Value = 1;

			// Adiciona o item ao inventário com agrupamento, se possível
			bool grouped = false;
			int slotDrop = GetFirstSlot(clientId, Item.Index); // Busca o primeiro slot para agrupar

			int FairyIndex = spw->Mobs.Player.Equip[13].Index;
			 

			if (slotDrop != -1)
			{
				if ((FairyIndex == m_FairyLv0) || (FairyIndex == m_FairyLv1) || (FairyIndex == m_FairyLv2))
				{
					if (AgroupItemFada(clientId, &Item, &pMob[clientId].Mobs.Player.Inventory[slotDrop]))
					{
						SendItem(clientId, SlotType::Inv, slotDrop, &pMob[clientId].Mobs.Player.Inventory[slotDrop]);
						grouped = true;
					}
				}
				else
				{
					grouped = false;

				}
			}

			// Se não foi possível agrupar, adiciona como um novo item
			if (!grouped)
			{
				if (!PutItem(clientId, &Item))
				{
					SendClientMessage(clientId, "Não foi possível adicionar o item ao inventário.");
					return false;
				}
			}
			// Atualiza o estado do jogador e envia mensagens relevantes
			SendCarry(clientId);
			SendEmotion(clientId, 14, 3);
			 
			return true;
		}

		return true;
	}

	return false;
}

bool CEventHit::on_area(int usr)
{
	if (usr && usr < 1000 && pUser[usr].Status == 22)
	{
		int X = pMob[usr].Target.X / 128;
		int Y = pMob[usr].Target.Y / 128;

		if (X == 10 && Y == 11)
			return true;
	}

	return false;
}

bool CEventHit::check_fairy(int usr)
{
	bool IsFairy = false;

	auto Fairy = pMob[usr].Mobs.Player.Equip[13].Index;

	if (Fairy == m_FairyLv0 || Fairy == m_FairyLv1 || Fairy == m_FairyLv2)
		IsFairy = true;

	return IsFairy;
}

CEventHit EventManager;
