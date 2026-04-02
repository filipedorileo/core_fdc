#include "cServer.h"
#include "Basedef.h"
#include "GetFunc.h"
#include "SendFunc.h"
#include "UOD_Arena.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <ctime>
#include <algorithm>

#include <iostream>
#include <chrono>
#include <filesystem>
#include <cctype>
#include <random>
#include <mutex>
#include <array>
#define NOMINMAX
#include <windows.h>
#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif
#include <algorithm>
#include <cctype>
#include <string>

static inline void ltrim_inplace(std::string& s) {
	s.erase(s.begin(), std::find_if(s.begin(), s.end(),
		[](unsigned char ch) { return !std::isspace(ch); }));
}

static inline void rtrim_inplace(std::string& s) {
	s.erase(std::find_if(s.rbegin(), s.rend(),
		[](unsigned char ch) { return !std::isspace(ch); }).base(), s.end());
}

static inline std::string trim(std::string s) {
	ltrim_inplace(s);
	rtrim_inplace(s);
	return s;
}

// helpers (pode colocar no topo do arquivo)
struct ExpAreaRule
{
	std::string area;
	int x1, y1, x2, y2;
	long long levelMin, levelMax;
	double fatorXP; // ex: 1.20, 1.35, 0.80 etc
};

static std::vector<ExpAreaRule> g_expAreaRules;

static inline bool InRect(int x, int y, int x1, int y1, int x2, int y2)
{
	const int minX = (x1 < x2) ? x1 : x2;
	const int maxX = (x1 > x2) ? x1 : x2;
	const int minY = (y1 < y2) ? y1 : y2;
	const int maxY = (y1 > y2) ? y1 : y2;

	return (x >= minX && x <= maxX && y >= minY && y <= maxY);
}

static inline bool InLevelRange(long long level, long long minLv, long long maxLv)
{
	return (level >= minLv && level <= maxLv);
}


int	g_pDistanceTable[8][8] =
{ 0,1,2,3,4,5,6,7,
	1,1,2,3,4,5,6,7,
	2,2,3,4,4,5,6,7,
	3,3,4,4,5,5,6,7,
	4,4,4,5,5,5,6,7,
	5,5,5,5,5,6,6,7,
	6,6,6,6,6,6,7,7,
	7,7,7,7,7,7,7,7
};

unsigned int g_pArenaArea[5][4] =
{
	{2052, 2171, 2052, 2163},
	{2432, 2675, 1672, 1767},
	{2448, 2476, 1966, 2024},
	{1070, 1110, 1130, 1158},
	{1036, 1072, 1700, 1760}
};



int GetOverPower(const CMob& mob)
{
	const STRUCT_CHARINFO& charInfo = mob.Mobs;
	const STRUCT_MOB& player = charInfo.Player;
	int points = 0;
	int evolution = player.Equip[0].Effect[1].Value;

	int level = player.Status.Level;
	if (evolution >= CELESTIAL)
		level += 400;

	points = level * 2;

	if (evolution >= ARCH)
	{
		if (charInfo.Info.Elime)
			points += 100;

		if (charInfo.Info.Thelion)
			points += 100;

		if (charInfo.Info.Noas)
			points += 100;

		if (charInfo.Info.Sylphed)
			points += 100;
	}

	for (int i = 1; i < 16; i++)
	{
		const STRUCT_ITEM& item = player.Equip[i];
		if (item.Index <= 0 || item.Index >= MAX_ITEMLIST)
			continue;

		int itemType = GetItemAbility(const_cast<STRUCT_ITEM*>(&item), EF_MOBTYPE);

		// verifica se é um item arch
		if (itemType == 1)
			points += 30;

		if (i != 14)
		{
			int sanc = GetItemSanc(const_cast<STRUCT_ITEM*>(&item));
			points += (sanc * 5);
		}
		else
		{
			int mountLevel = item.Effect[1].Index;
			if (mountLevel == 120)
				points += 100;

			if (mountLevel > 120)
				points += ((mountLevel - 120) * 15);

			points += (mountLevel * 2);
		}
	}

	return points;
}
INT32 CreateMobAutoTrade(int posX, int posY, int seller)
{
	INT32 LOCAL_1 = mGener.GetEmptyNPCMob();
	if (LOCAL_1 == 0)
		return -1;

	pMob[LOCAL_1] = CMob{};
	pMob[LOCAL_1].BossInfoId = MAXUINT32;
	pMob[LOCAL_1].clientId = LOCAL_1;
	strncpy_s(pMob[LOCAL_1].Mobs.Player.Name, "Base", 16);
	memset(&pMob[LOCAL_1].PartyList, 0, sizeof(INT16) * 12);

	INT32 LOCAL_2 = ReadMob(&pMob[LOCAL_1].Mobs.Player, "npc");
	if (LOCAL_2 == 0)
		return false;

	strncpy_s(pMob[LOCAL_1].Mobs.Player.Name, pMob[seller].Mobs.Player.Name, 16);
	pMob[LOCAL_1].Mobs.Player.Name[15] = 0;

	for (INT32 LOCAL_3 = 0; LOCAL_3 < 16; LOCAL_3++)
	{
		if (pMob[LOCAL_1].Mobs.Player.Name[LOCAL_3] == '_')
			pMob[LOCAL_1].Mobs.Player.Name[LOCAL_3] = ' ';
		if (pMob[LOCAL_1].Mobs.Player.Name[LOCAL_3] == '@')
			pMob[LOCAL_1].Mobs.Player.Name[LOCAL_3] = ' ';
	}

	memset(&pMob[LOCAL_1].Mobs.Affects, 0, sizeof(STRUCT_AFFECT) * 32);

	// Trava para não andar: inicializar a posição e manter fixa
	for (INT32 LOCAL_3 = 0; LOCAL_3 < 5; LOCAL_3++)
	{
		pMob[LOCAL_1].Segment.ListX[LOCAL_3] = posX;
		pMob[LOCAL_1].Segment.ListY[LOCAL_3] = posY;
	}

	strncpy_s(pMob[LOCAL_1].Tab, "", 16);

	pMob[LOCAL_1].Mobs.Player.Equip[0].Index = 230;
	pMob[LOCAL_1].Mobs.Player.Equip[6].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Equip[7].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Equip[14].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Status.CON = 400;

	pMob[LOCAL_1].GenerateID = -1;
	pMob[LOCAL_1].Formation = 0;
	pMob[LOCAL_1].RouteType = 0;
	pMob[LOCAL_1].Mode = 4; // Modo específico para NPC de comércio
	pMob[LOCAL_1].Segment.Progress = 0;
	pMob[LOCAL_1].Leader = 0;
	pMob[LOCAL_1].WaitSec = 10;

	pMob[LOCAL_1].AutoTrade.IsAutoTrading = true;
	pMob[LOCAL_1].clientId = LOCAL_1;

	pMob[LOCAL_1].GetCurrentScore(MAX_PLAYER);

	pMob[LOCAL_1].Mobs.Player.Status.curHP = pMob[LOCAL_1].Mobs.Player.Status.maxHP;
	pMob[LOCAL_1].Segment.Direction = 0;

	memset(&pMob[LOCAL_1].EnemyList, 0, 8);

	UINT32 LOCAL_5 = pMob[LOCAL_1].Segment.ListX[0];
	UINT32 LOCAL_6 = pMob[LOCAL_1].Segment.ListY[0];

	INT32 LOCAL_7 = GetEmptyMobGrid(LOCAL_1, &LOCAL_5, &LOCAL_6);
	if (LOCAL_7 == 0)
	{
		pMob[LOCAL_1].Mode = 0;
		pMob[LOCAL_1].Mobs.Player.Name[0] = 0;
		pMob[LOCAL_1].GenerateID = -1;
		return -2;
	}

	pMob[LOCAL_1].Last.Time = clock();

	pMob[LOCAL_1].Segment.X = LOCAL_5;
	pMob[LOCAL_1].Target.X = LOCAL_5;
	pMob[LOCAL_1].Last.X = LOCAL_5;

	pMob[LOCAL_1].Segment.Y = LOCAL_6;
	pMob[LOCAL_1].Target.Y = LOCAL_6;
	pMob[LOCAL_1].Last.Y = LOCAL_6;

	INT32 LOCAL_17 = pMob[LOCAL_1].Mobs.Player.bStatus.maxMP;
	if (LOCAL_17 != 0)
	{
		SetAffect(LOCAL_1, LOCAL_17, 30000, 200);
		SetTick(LOCAL_1, LOCAL_17, 30000, 200);
	}

	g_pMobGrid[LOCAL_6][LOCAL_5] = LOCAL_1;

	pMob[LOCAL_1].SpawnType = 2;

	SendGridMob(seller);
	SendGridMob(LOCAL_1);
	pMob[LOCAL_1].SpawnType = 1;

	// Certifique-se de que o modo está correto para um NPC de comércio
	pMob[LOCAL_1].Mode = 1; // Substitua por um valor de modo adequado

	return LOCAL_1;
}

void UpdateMobMovement(INT32 mobId)
{
	if (pMob[mobId].AutoTrade.IsAutoTrading)
	{
		// Travar posição: Reinicializar para a posição de comércio
		pMob[mobId].Segment.X = pMob[mobId].Segment.ListX[0];
		pMob[mobId].Segment.Y = pMob[mobId].Segment.ListY[0];
		pMob[mobId].Target.X = pMob[mobId].Segment.ListX[0];
		pMob[mobId].Target.Y = pMob[mobId].Segment.ListY[0];
		pMob[mobId].Last.X = pMob[mobId].Segment.ListX[0];
		pMob[mobId].Last.Y = pMob[mobId].Segment.ListY[0];

		// Garantir que a lista de posições não se altere
		for (INT32 i = 0; i < 5; i++)
		{
			pMob[mobId].Segment.ListX[i] = pMob[mobId].Segment.X;
			pMob[mobId].Segment.ListY[i] = pMob[mobId].Segment.Y;
		}

		return;
	}


}

void AtualizarJogador(INT32 clientId)
{
	pMob[clientId].GetCurrentScore(clientId);
	pMob[clientId].CheckGetLevel();
	SendScore(clientId);
	SendEtc(clientId);
}

void CompartilharExperienciaComGrupo(INT32 leader, INT32 clientId, int exp, int questIndex)
{
	if (leader <= 0 || leader > MAX_PLAYER)
		return;

	for (INT32 i = 0; i < 12; i++)
	{
		INT32 memberId = pMob[leader].PartyList[i];
		if (memberId <= 0 || memberId >= MAX_PLAYER || memberId == clientId)
			continue;

		if (pMob[memberId].Mobs.Player.Equip[0].EFV2 == MORTAL)
		{
			if (pMob[memberId].Mobs.Player.Status.Level < g_pQuestLevel[questIndex][1])
			{
				pMob[memberId].Mobs.Player.Exp += (exp / 2);

				SendClientMessage(memberId, ".+++ %d de Experiência +++", exp / 2);

				AtualizarJogador(memberId);
			}
		}
	}

	// Compartilhar experiência com o líder
	if (leader != clientId && leader > 0 && leader <= MAX_PLAYER)
	{
		if (pMob[leader].Mobs.Player.Equip[0].EFV2 == MORTAL)
		{
			if (pMob[leader].Mobs.Player.Status.Level < g_pQuestLevel[questIndex][1])
			{
				pMob[leader].Mobs.Player.Exp += (exp / 2);

				SendClientMessage(leader, ".+++ %d de Experiência +++", exp / 2);

				AtualizarJogador(leader);
			}
		}
	}
}


void GetCreateMob(int clientId, BYTE* bufPak)
{
	memset(bufPak, 0x00, sizeof p364);

	CMob* mob = (CMob*)&pMob[clientId];

	p364* p = (p364*)(bufPak);

	p->Header.ClientId = 0x7530;
	p->Header.PacketId = 0x364;
	p->Header.Size = sizeof p364;

	memcpy(&p->Status, &mob->Mobs.Player.Status, sizeof STRUCT_STATUS);

	int len = strlen(mob->Mobs.Player.Name);
	if (clientId >= MAX_PLAYER)
	{
		if (len >= 16)
			len = 15;

		p364_Mob* packetMob = reinterpret_cast<p364_Mob*>(bufPak);
		strncpy_s(packetMob->Name, 16, mob->Mobs.Player.Name, 16);

		for (INT32 i = len; i > 0; i--)
		{
			if (packetMob->Name[i] != ' ' && packetMob->Name[i] != '_' && packetMob->Name[i] != 0)
				break;

			packetMob->Name[i] = 0;
		}

		packetMob->Name[len] = 0;

		if (pMob[clientId].Mobs.Player.CapeInfo == 4)
			packetMob->Status.Defense = 0;
		else
			packetMob->Status.Defense = 1;
	}
	else
	{
		if (len >= 12)
		{
			p364_Mob* packetMob = reinterpret_cast<p364_Mob*>(bufPak);

			strncpy_s(packetMob->Name, 16, mob->Mobs.Player.Name, 16);
		}
		else
			strncpy_s(p->Name, 12, mob->Mobs.Player.Name, 16);
	}
	p->Spawn.Type = mob->SpawnType;

	if (pMob[clientId].Motion != 0)
		p->Spawn.Type |= (pMob[clientId].Motion << 4);

	p->Index = clientId;

	p->Current.X = pMob[clientId].Target.X;
	p->Current.Y = pMob[clientId].Target.Y;
	p->Header.TimeStamp = CurrentTime;

	bool isUsingCostume = pMob[clientId].Mobs.Player.Equip[12].Index != 0;
	for (int i = 0; i < 20; i++)
	{
		short effValue = 0;
		STRUCT_ITEM eqItem = mob->Mobs.Player.Equip[i];

		if (i == 14)
		{
			if (eqItem.Index >= 2360 && eqItem.Index <= 2390)
			{
				if (*(INT16*)&eqItem.Effect[0].Index <= 0)
				{
					p->Item_Refine[i] = 0;
					p->pAnctCode[i] = 0;

					continue;
				}
			}
		}

		/*if (i == 18)
		{
			if (pMob[clientId].Mobs.Player.Equip[18].Index == 0)
			{
				p->Item_Refine[i] = 0;
				p->pAnctCode[i] = 0;
				pMob[clientId].Mobs.Player.Equip[14].Effect[2].Value = 0;

				continue;
			}
		}*/

		if (i == 0)
		{
			// se tiver um traje equipado
			if (pMob[clientId].Mobs.Player.Equip[12].Index != 0 && pMob[clientId].Mobs.Player.ClassInfo == 2)
				eqItem.Index = eqItem.EF2;
		}


		p->Item_Refine[i] = GetItemIDAndEffect(&eqItem, i, isUsingCostume);
		p->pAnctCode[i] = GetAnctCode(&eqItem, isUsingCostume);

	}

	for (int i = 0; i < 32; i++)
	{
		if (mob->Mobs.Affects[i].Index == 0 || mob->Mobs.Affects[i].Time <= 0)
		{
			p->Affect[i].Index = 0;
			p->Affect[i].Time = 0;
			continue;
		}

		p->Affect[i].Index = mob->Mobs.Affects[i].Index & 255;
		p->Affect[i].Time = mob->Mobs.Affects[i].Time & 255;
	}

	p->GuildIndex = mob->Mobs.Player.GuildIndex;
	p->GuildMemberType = mob->Mobs.Player.GuildMemberType;

	if (pMob[clientId].GuildDisable == 1)
	{
		p->GuildMemberType = 0;
		p->GuildIndex = 0;
	}

	if (mob->Mobs.Player.GuildMemberType == 9)
		p->Spawn.Type |= 0x80;

	else if (mob->Mobs.Player.GuildMemberType >= 6)
		p->Spawn.Type |= 0x40;

	if (clientId < MAX_PLAYER)
	{
		p->ChaosPoints = GetPKPoint(clientId);
		p->CurrentKill = GetCurKill(clientId);
		p->TotalKill = GetTotKill(clientId);

		if (GetGuilty(clientId) > 0)
			p->ChaosPoints = 0;

		if (pMob[clientId].Mobs.Player.Info.Merchant & 1)
			p->Status.Merchant.Merchant = 1;

		p->Life = pMob[clientId].Lifes;
	}

	if ((pMob[clientId].Mobs.Player.Status.Level >= 69 && pMob[clientId].Mobs.Player.Equip[0].EFV2 == MORTAL) || pMob[clientId].Mobs.Player.Equip[0].EFV2 >= ARCH)
		strncpy_s(p->pTab, mob->Tab, 26);

	if (pMob[clientId].Target.X >= 2604 && pMob[clientId].Target.Y >= 1708 && pMob[clientId].Target.X <= 2648 && pMob[clientId].Target.Y <= 1744)
	{
		p->GuildIndex = 0;
		p->GuildMemberType = 0;

		p->Item_Refine[15] = 0;
		p->pAnctCode[15] = 0;
	}

	/*if (clientId < MAX_PLAYER && pUser[clientId].CostumeHide != -1)
	{
		STRUCT_ITEM Traje{};

		p->Item_Refine[12] = 0;
		p->pAnctCode[12] = 0;

	}*/


	if (clientId < MAX_PLAYER && pUser[clientId].Arena.GroupIndex != -1 && pMob[clientId].Target.X >= 143 && pMob[clientId].Target.Y >= 546 && pMob[clientId].Target.X <= 195 && pMob[clientId].Target.Y <= 625)
	{
		p->GuildIndex = 0;
		p->GuildMemberType = 0;

		p->Item_Refine[15] = 0;
		p->pAnctCode[15] = 0;

		sprintf_s(p->pTab, "Grupo %s (%d)", GroupsName[pUser[clientId].Arena.GroupIndex], pUser[clientId].Arena.Kills);
	}
}




void GetCreateMobTrade(int mobID, BYTE* bufPak)
{
	memset(bufPak, 0x00, sizeof p363);

	CMob* mob = (CMob*)&pMob[mobID];
	p363* p = (p363*)(bufPak);

	p->Header.Size = sizeof p363;
	p->Header.ClientId = 0x7530;
	p->Header.PacketId = 0x363;

	memcpy(&p->Status, &mob->Mobs.Player.Status, sizeof STRUCT_STATUS);


	for (int i = 0; i < 12; i++)
		p->Name[i] = mob->Mobs.Player.Name[i];

	p->Index = mobID;

	p->Spawn.Type = mob->SpawnType;

	p->GuildIndex = mob->Mobs.Player.GuildIndex;
	p->Unknow = mob->Mobs.Player.GuildMemberType;

	p->Current.X = mob->Target.X;
	p->Current.Y = mob->Target.Y;

	for (int i = 0; i < 32; i++)
	{
		if (mob->Mobs.Affects[i].Index == 0 || mob->Mobs.Affects[i].Time <= 0)
		{
			p->Affect[i].Index = 0;
			p->Affect[i].Time = 0;
			continue;
		}

		p->Affect[i].Index = mob->Mobs.Affects[i].Index;
		p->Affect[i].Time = mob->Mobs.Affects[i].Index & 255;
	}

	p->ChaosPoints = GetPKPoint(mobID);
	p->CurrentKill = GetCurKill(mobID);
	p->TotalKill = GetTotKill(mobID);
	p->ChaosPoints = 0;


	if (pMob[mobID].Mobs.Player.Info.Merchant & 1)
		p->Status.Merchant.Merchant = 1;

	strncpy_s(p->pTab, mob->Tab, 26);
	strncpy_s(p->StoreName, pMob[mobID].AutoTrade.List->Name, 24);

}

//Original
//void GetCreateMobTrade(int clientId, BYTE *bufPak)
//{
//	memset(bufPak, 0x00, sizeof p363);
//
//	CMob *mob = (CMob*)&pMob[clientId];
//	p363 *p = (p363*)(bufPak);
//
//	p->Header.Size = sizeof p363;
//	p->Header.ClientId = 0x7530;
//	p->Header.PacketId = 0x363;
//
//	memcpy(&p->Status, &mob->Mobs.Player.Status, sizeof STRUCT_STATUS);
//	
//	for (int i = 0; i < 12; i++)
//		p->Name[i] = mob->Mobs.Player.Name[i];
//
//	p->Index = clientId;
//	
//	p->Spawn.Type = mob->SpawnType;
//	
//	p->GuildIndex = mob->Mobs.Player.GuildIndex;
//	p->Unknow = mob->Mobs.Player.GuildMemberType;
//
//	p->Current.X = mob->Target.X;
//	p->Current.Y = mob->Target.Y;
//
//	bool isUsingCostume = pMob[clientId].Mobs.Player.Equip[12].Index != 0;
//	for(int i = 0;i < 20; i++) //18
//	{
//		short effValue = 0;
//		STRUCT_ITEM eqItem{ mob->Mobs.Player.Equip[i] };
//
//		if(i == 14)
//			if(eqItem.Index >= 2360 && eqItem.Index <= 2390)
//				if(*(short*)&eqItem.Effect[0].Index <= 0)
//					eqItem.Index = 0;
//		
//		p->Item_Refine[i] = GetItemIDAndEffect(&eqItem, i, isUsingCostume);
//		p->pAnctCode[i] = GetAnctCode(&eqItem, isUsingCostume);
//	}
//
//	for(int i = 0 ; i < 32; i++)
//	{
//		if(mob->Mobs.Affects[i].Index == 0 || mob->Mobs.Affects[i].Time <= 0)
//		{
//			p->Affect[i].Index = 0;
//			p->Affect[i].Time = 0;
//			continue;
//		}
//		
//		p->Affect[i].Index = mob->Mobs.Affects[i].Index;
//		p->Affect[i].Time = mob->Mobs.Affects[i].Index & 255;
//	}
//
//	p->ChaosPoints = GetPKPoint(clientId);
//	p->CurrentKill = GetCurKill(clientId);
//	p->TotalKill = GetTotKill(clientId);
//
//	if (GetGuilty(clientId) > 0)
//		p->ChaosPoints = 0;
//
//	if (pMob[clientId].Mobs.Player.Info.Merchant & 1)
//		p->Status.Merchant.Merchant = 1;
//	
//	strncpy_s(p->pTab, mob->Tab, 26);
//	strncpy_s(p->StoreName, pUser[clientId].AutoTradeName, 24);
//}

int GetAnctCode(STRUCT_ITEM* item, bool usingCostume)
{
	int value = 0;

	if (item->Index >= 2360 && item->Index < 2389)
	{
		if (item->EFV3 >= 11)
			return item->EFV3;

		return 0;
	}
	if (item->EF1 == 43)
		value = item->EFV1;
	else if (item->EF2 == 43)
		value = item->EFV2;
	else if (item->EF3 == 43)
		value = item->EFV3;
	else if (item->EF1 >= 116 && item->EF1 <= 125)
		return usingCostume ? item->EFV1 : item->EF1;
	else if (item->EF2 >= 116 && item->EF2 <= 125)
		return usingCostume ? item->EFV2 : item->EF2;
	else if (item->EF3 >= 116 && item->EF3 <= 125)
		return usingCostume ? item->EFV3 : item->EF3;

	if (value == 0)
		return 0;
	if (value < 230)
		return 43;

	switch (value % 4)
	{
	case 0:
		return 0x30;
	case 1:
		return 0x40;
	case 2:
		return 0x10;
	case 3:
		return 0x20;
	default:
		return 0x20;
	}
}

int GetItemIDAndEffect(STRUCT_ITEM* Item, int mnt, bool usingCostume)
{
	int value;
	bool colored = false;

	if (mnt == 14)
	{
		return Item->Index | (Item->EF2 / 10 * 4096);
	}
	else
	{
		if (Item->EF1 >= 116 && Item->EF1 <= 125)
		{
			if (!usingCostume)
			{
				value = Item->EF1;
				colored = true;
			}
			else
				value = Item->EFV1;
		}
		else if (Item->EF2 >= 116 && Item->EF2 <= 125)
		{
			if (!usingCostume)
			{
				value = Item->EF2;
				colored = true;
			}
			else
				value = Item->EFV2;
		}
		else if (Item->EF3 >= 116 && Item->EF3 <= 125)
		{
			if (!usingCostume)
			{
				value = Item->EF3;
				colored = true;
			}
			else
				value = Item->EFV3;
		}
		else if (Item->EF1 == 43)
			value = Item->EFV1;
		else if (Item->EF2 == 43)
			value = Item->EFV2;
		else if (Item->EF3 == 43)
			value = Item->EFV3;
		else
			return Item->Index;
	}

	if (value > 9 && mnt != 14 && !colored)
	{
		if (value < 234)
			value = 10;
		else if (value < 238)
			value = 11;
		else if (value < 242)
			value = 12;
		else if (value < 246)
			value = 13;
		else if (value < 250)
			value = 14;
		else if (value < 254)
			value = 15;
		else
			value = 16;
	}
	else if (colored)
		if (value >= 9)
			value = 9;

	return Item->Index | (value * 0x1000);
}
bool GetEmptyMobGrid(int Index, unsigned int* posX, unsigned int* posY)
{
	if (*posX < 0 || *posX >= 4096 || *posY < 0 || *posY >= 4096)
		return false;

	if (g_pMobGrid[*posY][*posX] == Index)
		return true;

	int LOCAL1 = g_pMobGrid[*posY][*posX];

	if (LOCAL1 < 0 || LOCAL1 >= 30000)
	{
		g_pMobGrid[*posY][*posX] = 0;
		LOCAL1 = 0;
	}

	if (pMob[LOCAL1].Mode == 0)
	{
		g_pMobGrid[*posY][*posX] = 0;
		LOCAL1 = 0;
	}

	if (LOCAL1 == 0)
	{
		if (g_pHeightGrid[*posY][*posX] != 127)
			return true;
	}

	for (unsigned int nY = (*posY - 1); nY <= (*posY + 1); nY++)
	{
		for (unsigned int nX = (*posX - 1); nX <= (*posX + 1); nX++)
		{
			if (nX >= 4096 || nY >= 4096)
				continue;

			if (g_pMobGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	for (unsigned int nY = (*posY - 2); nY <= (*posY + 2); nY++)
	{
		for (unsigned int nX = (*posX - 2); nX <= (*posX + 2); nX++)
		{
			if (nX >= 4096 || nY >= 4096)
				continue;

			if (g_pMobGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	for (unsigned int nY = (*posY - 3); nY <= (*posY + 3); nY++)
	{
		for (unsigned int nX = (*posX - 3); nX <= (*posX + 3); nX++)
		{
			if (nX < 0 || nY < 0 || nX >= 4096 || nY >= 4096)
				continue;

			if (g_pMobGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	for (unsigned int nY = (*posY - 4); nY <= (*posY + 4); nY++)
	{
		for (unsigned int nX = (*posX - 4); nX <= (*posX + 4); nX++)
		{
			if (nX < 0 || nY < 0 || nX >= 4096 || nY >= 4096)
				continue;

			if (g_pMobGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	for (unsigned int nY = (*posY - 5); nY <= (*posY + 5); nY++)
	{
		for (unsigned int nX = (*posX - 5); nX <= (*posX + 5); nX++)
		{
			if (nX < 0 || nY < 0 || nX >= 4096 || nY >= 4096)
				continue;

			if (g_pMobGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	return false;
}

/*
bool GetEmptyMobGrid_7556(int clientId, int *posX, int *posY)
{
	if (*posX < 0 || *posX >= 4096 || *posY < 0 || *posY >= 4096)
	{
		Log(clientId, LOG_ERROR, "GetEmptyMobGrid of Range %d %d", posX, posY);

		return false;
	}

	if (g_pMobGrid[*posY][*posX] == clientId)
		return true;

	int LOCAL1 = g_pMobGrid[*posY][*posX];

	if (LOCAL1 <= 0 || LOCAL1 >= 12800)
	{
		g_pMobGrid[*posY][*posX] = 0;
		LOCAL1 = 0;
	}

	if (pMob[LOCAL1].Mode == 0)
	{
		g_pMobGrid[*posY][*posX] = 0;
		LOCAL1 = 0;
	}

	if (LOCAL1 == 0)
	{
		if (g_pHeightGrid[*posY][*posX] != 127)
			return true;
	}

	int LOCAL2 = 0;
	int LOCAL3 = 0;

	LOCAL2 = *posY - 1;

	for (; LOCAL2 < (*posY + 1); LOCAL2++)
	{
		LOCAL3 = *posX - 1;
		for (; LOCAL3 < (*posX + 1); LOCAL3++)
		{
			if (LOCAL3 < 0 || LOCAL2 < 0 || LOCAL3 >= 4096 || LOCAL2 >= 4096)
				continue;

			if (g_pMobGrid[LOCAL2][LOCAL3] == 0)
			{
				if (g_pHeightGrid[LOCAL2][LOCAL3] != 127)
				{
					*posY = LOCAL2;
					*posX = LOCAL3;

					return true;
				}
			}
		}
	}

	LOCAL2 = *posY - 2;

	for (; LOCAL2 < (*posY + 2); LOCAL2++)
	{
		LOCAL3 = *posX - 2;
		for (; LOCAL3 < (*posX + 2); LOCAL3++)
		{
			if (LOCAL3 < 0 || LOCAL2 < 0 || LOCAL3 >= 4096 || LOCAL2 >= 4096)
				continue;

			if (g_pMobGrid[LOCAL2][LOCAL3] == 0)
			{
				if (g_pHeightGrid[LOCAL2][LOCAL3] != 127)
				{
					*posY = LOCAL2;
					*posX = LOCAL3;

					return true;
				}
			}
		}
	}

	LOCAL2 = *posY - 3;

	for (; LOCAL2 < (*posY + 3); LOCAL2++)
	{
		LOCAL3 = *posX - 3;
		for (; LOCAL3 < (*posX + 3); LOCAL3++)
		{
			if (LOCAL3 < 0 || LOCAL2 < 0 || LOCAL3 >= 4096 || LOCAL2 >= 4096)
				continue;

			if (g_pMobGrid[LOCAL2][LOCAL3] == 0)
			{
				if (g_pHeightGrid[LOCAL2][LOCAL3] != 127)
				{
					*posY = LOCAL2;
					*posX = LOCAL3;

					return true;
				}
			}
		}
	}

	return false;
}
*/

void GetAction(int clientId, short posX, short posY, void* buf)
{
	p36C* p = (p36C*)buf;

	CMob* mob = (CMob*)(&pMob[clientId]);

	p->Header.ClientId = clientId;
	p->Header.PacketId = 0x36C;
	p->Header.Size = sizeof p36C;

	p->LastPos.X = mob->Target.X;
	p->LastPos.Y = mob->Target.Y;

	p->Destiny.X = posX;
	p->Destiny.Y = posY;

	p->MoveSpeed = GetSpeed(&mob->Mobs.Player.Status);
	p->MoveType = 0;

	memcpy(&p->Command[0], &pMob[clientId].Route, 24);
}


int GetItemSanc(STRUCT_ITEM* item)
{
	int value = 0;

	if (item->Index >= 2360 && item->Index <= 2389)
	{
		//Montarias.
		value = (item->Effect[2].Index / 10);

		if (value > 9)
			value = 9;

		return value;
	}

	if (item->Index >= 2330 && item->Index <= 2359)
	{
		//Crias.
		return 0;
	}

	if (item->Effect[0].Index == 43)
		value = item->Effect[0].Value;
	else if (item->Effect[1].Index == 43)
		value = item->Effect[1].Value;
	else if (item->Effect[2].Index == 43)
		value = item->Effect[2].Value;
	else
	{
		for (INT32 i = 0; i < 3; i++)
		{
			if (item->Effect[i].Index >= 116 && item->Effect[i].Index <= 125)
			{
				value = item->Effect[i].Value;

				break;
			}
		}
	}

	if (value >= 230)
	{
		value = 10 + ((value - 230) / 4);
		if (value > 15)
			value = 15;
	}
	else
		value %= 10;

	return value;
}

bool IsImpossibleToRefine(STRUCT_ITEM* item)
{
	if (item->Index <= 0 || item->Index >= MAX_ITEMLIST)
		return false;

	bool haveRef = false;
	for (int i = 0; i < 3; i++)
	{
		if (item->Effect[i].Index == 0)
			return false;

		if (item->Effect[i].Index == 43 || (item->Effect[i].Index >= 116 && item->Effect[i].Index <= 125))
			return false;
	}

	return true;
}

int GetInfoClass(int face)
{
	if (face < 10)
		return 0;
	else if (face < 20)
		return 1;
	else if (face < 30 || face == 32)
		return 2;
	else if (face < 40)
		return 3;

	return 4;
}

short GetEffectValueByIndex(int ItemID, int Index)
{
	STRUCT_ITEMLIST* item = &ItemList[ItemID];
	for (int i = 0; i < 12; i++)
	{
		if (item->Effect[i].Index == Index)
			return item->Effect[i].Value;
	}
	return 0;
}


eMapAttribute GetAttribute(int posX, int posY)
{
	if (posX < 0 || posX > 4096 || posY < 0 || posY > 4096)
		return g_pAttributeMap[0][0];

	int gridX = (posX >> 2) & 0x3FF;
	int gridY = (posY >> 2) & 0x3FF;

	return g_pAttributeMap[gridY][gridX];
}

int GetSpeed(STRUCT_STATUS* status)
{
	int speed = status->Move.Speed;

	if (speed < 1)
		speed = 1;
	else if (speed > 6)
		speed = 6;

	return speed;
}

int GetDistance(int x1, int y1, int x2, int y2)
{
	int x, y;
	if (x1 > x2)
		x = x1 - x2;
	else
		x = x2 - x1;

	if (y1 > y2)
		y = y1 - y2;
	else
		y = y2 - y1;

	if (x <= 7 && y <= 7)
		return g_pDistanceTable[y][x]; // array com dist ncias

	if (x > y)
		return x + 1;

	return y + 1;
}

/*
INT32 GetRoute(int arg1,int arg2,int *arg3,int *arg4,char *arg5,int arg6,char *arg7)
{
	int LOCAL_1 = arg1;
	int LOCAL_2 = arg2;
	int LOCAL_3 = *arg3;
	int LOCAL_4 = *arg4;

	memset(arg5, 0, 24);
	int LOCAL_5 = 0;
	for( ; LOCAL_5 <= arg6 || LOCAL_5 < 23; LOCAL_5++)
	{
		if((arg1 - g_HeightPosX) < 1 || (arg2 - g_HeightPosY) < 1 || (arg1 - g_HeightPosX) > (g_HeightWidth - 2) || (arg2 - g_HeightPosY) > (g_HeightHeight - 2))
		{
			arg5[LOCAL_5] = 0;

			break;
		}

		// 0040C544
		INT32  LOCAL_6 = arg7[arg2 * 4096 + arg1],
			  LOCAL_7 = 0;

		if(LOCAL_6 > 8)
			LOCAL_7 = 0;

		INT32 LOCAL_8   =  arg7[(arg2 - 1) * 4096  + arg1];	//	nw
		INT32 LOCAL_9   =  arg7[(arg2 - 1) * 4096  + arg1 + 1];   // n
		INT32 LOCAL_10   = arg7[(arg2      * 4096) + arg1 + 1];   // ne
		INT32 LOCAL_11   = arg7[(arg2 + 1) * 4096  + arg1 + 1];   // w
		INT32 LOCAL_12   = arg7[(arg2 + 1) * 4096  + arg1];   // e
		INT32 LOCAL_13   = arg7[(arg2 + 1) * 4096  + arg1 - 1];   // sw
		INT32 LOCAL_14   = arg7[(arg2      * 4096) + arg1 - 1];   // s
		INT32 LOCAL_15   = arg7[(arg2 - 1) * 4096  + arg1 - 1];   // se

		if (LOCAL_3==arg1 && LOCAL_4==arg2) {
			arg5[LOCAL_5]=0;
			break;
		}

		if(LOCAL_3 == arg1 && LOCAL_4 < arg2 && LOCAL_8 < (LOCAL_6 + 8) && LOCAL_8 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '2'; // 0x32
			arg2 --;
			continue;
		}

		// 0040C70F
		if(LOCAL_3 > arg1 && LOCAL_4 < arg2 && LOCAL_9 < (LOCAL_6 + 8) && LOCAL_9 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '3';
			arg2 --;
			continue;
		}

		// 0040C755
		if(LOCAL_3 > arg1 && LOCAL_4 == arg2 && LOCAL_10 < (LOCAL_6 + 8) && LOCAL_10 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '6';
			arg1 ++;
			continue;
		}

		// 00040C792
		if(LOCAL_3 > arg1 && LOCAL_4 > arg2 && LOCAL_11 < (LOCAL_6 + 8) && LOCAL_11 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '9';
			arg1++;
			arg2++;
			continue;
		}

		// 0040C7D8
		if(LOCAL_3 == arg1 && LOCAL_4 > arg2 && LOCAL_12 < (LOCAL_6 + 8) && LOCAL_12 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '8';
			arg2++;
			continue;
		}

		// 0040C815
		if(LOCAL_3 < arg1 && LOCAL_4 > arg2 && LOCAL_13 < (LOCAL_6 + 8) && LOCAL_13 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '7';
			arg1 --;
			arg2 ++;
			continue;
		}

		// 0040C85B
		if(LOCAL_3 < arg1 && LOCAL_4 == arg2 && LOCAL_14 < (LOCAL_6 + 8) && LOCAL_14 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '4';
			arg1--;
			continue;
		}

		// 0040C898
		if(LOCAL_3 < arg1 && LOCAL_4 < arg2 && LOCAL_15 < (LOCAL_6 + 8) && LOCAL_15 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '1';
			arg1--;
			arg2--;
			continue;
		}

		//0040C8DE
		if(LOCAL_3 > arg1 && LOCAL_4 < arg2 && LOCAL_10 < (LOCAL_6 + 8) && LOCAL_10 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '6';
			arg1++;
			continue;
		}

		// 0040C91B
		if(LOCAL_3 > arg1 && LOCAL_4 < arg2 && LOCAL_8 < (LOCAL_6 + 8) && LOCAL_8 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '2';
			arg2--;
			continue;
		}

		// 0040C958
		if(LOCAL_3 > arg1 && LOCAL_4 > arg2 && LOCAL_10 < (LOCAL_6 + 8) && LOCAL_10 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '6';
			arg1++;
			continue;
		}

		// 0040C995
		if(LOCAL_3 > arg1 && LOCAL_4 > arg2 && LOCAL_12 < (LOCAL_6 + 8) && LOCAL_12 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '8';
			arg2++;
			continue;
		}

		//0040C9D2
		if(LOCAL_3 < arg1 && LOCAL_4 > arg2 && LOCAL_14 < (LOCAL_6 + 8) && LOCAL_14 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '4';
			arg1 --;
			continue;
		}

		//0040CA0F
		if(LOCAL_3 < arg1 && LOCAL_4 > arg2 && LOCAL_12 < (LOCAL_6 + 8) && LOCAL_12 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '8';
			arg2++;
			continue;
		}

		// 0040CA4C
		if(LOCAL_3 < arg1 && LOCAL_4 < arg2 && LOCAL_14 < (LOCAL_6 + 8) &&LOCAL_14 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '4';
			arg1--;
			continue;
		}

		//0040CA89
		if(LOCAL_3 < arg1 && LOCAL_4 < arg2 && LOCAL_8 < (LOCAL_6 + 8) && LOCAL_8 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '2';
			arg2--;
			continue;
		}

		// 0040CAC6
		if(LOCAL_3 == (arg1 + 1) || LOCAL_4 == (arg2 + 1) || LOCAL_3 == (arg1 - 1) || LOCAL_4 == (arg2 - 1))
		{
			arg5[LOCAL_5] = 0;

			break;
		}

		// 0040CB00
		if(LOCAL_3 == arg1 && LOCAL_4 > arg2 && LOCAL_11 < (LOCAL_6 + 8) && LOCAL_11 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '9';
			arg1++;
			arg2++;
			continue;
		}

		// 0040CB46
		if(LOCAL_3 == arg1 && LOCAL_4 > arg2 && LOCAL_13 < (LOCAL_6 + 8) && LOCAL_13 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '7';
			arg1--;
			arg2++;
			continue;
		}

		//0040CB8C
		if(LOCAL_3 == arg1 && LOCAL_4 < arg2 && LOCAL_9 < (LOCAL_6 + 8) && LOCAL_9 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '3';
			arg1++;
			arg2--;
			continue;
		}

		// 0040CBD2
		if(LOCAL_3 == arg1 && LOCAL_4 < arg2 && LOCAL_15 < (LOCAL_6 + 8) && LOCAL_15 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '1';
			arg1--;
			arg2--;
			continue;
		}

		// 0040CC18
		if(LOCAL_3 < arg1 && LOCAL_4 == arg2 && LOCAL_13 < (LOCAL_6 + 8) && LOCAL_13 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '7';
			arg1--;
			arg2++;
			continue;
		}

		//0040CC5E
		if(LOCAL_3 < arg1 && LOCAL_4 == arg2 && LOCAL_15 < (LOCAL_6 + 8) && LOCAL_15 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '1';
			arg1--;
			arg2--;
			continue;
		}

		// 0040CCA4
		if(LOCAL_3 > arg1 && LOCAL_4 == arg2 && LOCAL_11 < (LOCAL_6 + 8) && LOCAL_11 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '9';
			arg1++;
			arg2++;
			continue;
		}

		// 0040CCEA
		if(LOCAL_3 > arg1 && LOCAL_4 == arg2 && LOCAL_9 < (LOCAL_6 + 8) && LOCAL_9 > (LOCAL_6 - 8))
		{
			arg5[LOCAL_5] = '3';
			arg1++;
			arg2--;
			continue;
		}
	}

	arg5[LOCAL_5] = 0;

	if(LOCAL_1 == arg1 && LOCAL_2 == arg2)
		return 0;

	INT32 LOCAL_16 = 0;

	*arg3 = arg1;
	*arg4 = arg2;

	 if (LOCAL_1 == arg1 && LOCAL_2 == arg2)
		 return 0;

	 return 1;
}
*/

INT32 GetRoute(unsigned int x, unsigned int y, unsigned int* targetX, unsigned int* targetY, char* route, int distance)
{
	unsigned int lastX = x; //local1
	unsigned int lastY = y; //local2
	unsigned int tX = *targetX; //local3
	unsigned int tY = *targetY; //local4

	memset(route, 0, 24);

	int i = 0; // LOCAL5
	for (; i < distance || i < 23; i++)
	{
		if ((x - g_HeightPosX) < 1 || (y - g_HeightPosY) < 1 || (x - g_HeightPosX) > (g_HeightWidth - 2) || (y - g_HeightPosY) > (g_HeightHeight - 2))
		{
			route[i] = 0;

			break;
		}

		// 0040C544
		INT32 cul = g_pHeightGrid[y - g_HeightPosY][x - g_HeightPosX], // local6
			kk = 0; // local7

		if (cul > 8)
			kk = 0;

		INT32 nw = g_pHeightGrid[(y - g_HeightPosY - 1)][x - g_HeightPosX - 1];	  //nw
		INT32 n = g_pHeightGrid[(y - g_HeightPosY - 1)][x - g_HeightPosX];   // n
		INT32 ne = g_pHeightGrid[(y - g_HeightPosY - 1)][x - g_HeightPosX + 1];   // ne
		INT32 w = g_pHeightGrid[(y - g_HeightPosY)][x - g_HeightPosX - 1];   // w
		INT32 e = g_pHeightGrid[(y - g_HeightPosY)][x - g_HeightPosX + 1];   // e
		INT32 sw = g_pHeightGrid[(y - g_HeightPosY + 1)][x - g_HeightPosX - 1];   // sw
		INT32 s = g_pHeightGrid[(y - g_HeightPosY + 1)][x - g_HeightPosX];   // s
		INT32 se = g_pHeightGrid[(y - g_HeightPosY + 1)][x - g_HeightPosX + 1];   // se LOCAL15

		if (tX == x && tY == y)
		{
			route[i] = 0;
			break;
		}
		if (tX == x && tY < y && n < cul + 8 && n > cul - 8)
		{
			route[i] = '2';
			y--;
			continue;
		}
		if (tX > x && tY < y && ne < cul + 8 && ne > cul - 8)
		{
			route[i] = '3';
			x++;
			y--;
			continue;
		}
		if (tX > x && tY == y && e < cul + 8 && e > cul - 8)
		{
			route[i] = '6';
			x++;
			continue;
		}
		if (tX > x && tY > y && se < cul + 8 && se > cul - 8)
		{
			route[i] = '9';
			x++;
			y++;
			continue;
		}
		if (tX == x && tY > y && s <cul + 8 && s > cul - 8)
		{
			route[i] = '8';
			y++;
			continue;
		}
		if (tX < x && tY > y && sw < cul + 8 && sw > cul - 8)
		{
			route[i] = '7';
			x--;
			y++;
			continue;
		}
		if (tX < x && tY == y && w < cul + 8 && w > cul - 8)
		{
			route[i] = '4';
			x--;
			continue;
		}
		if (tX < x && tY < y && nw < cul + 8 && nw > cul - 8)
		{
			route[i] = '1';
			x--;
			y--;
			continue;
		}
		if (tX > x && tY < y && e < cul + 8 && e > cul - 8)
		{
			route[i] = '6';
			x++;
			continue;
		}
		if (tX > x && tY < y && n < cul + 8 && n > cul - 8)
		{
			route[i] = '2';
			y--;
			continue;
		}
		if (tX > x && tY > y && e < cul + 8 && e > cul - 8)
		{
			route[i] = '6';
			x++;
			continue;
		}
		if (tX > x && tY > y && s < cul + 8 && s > cul - 8)
		{
			route[i] = '8';
			y++;
			continue;
		}
		if (tX < x && tY > y && w < cul + 8 && w > cul - 8)
		{
			route[i] = '4';
			x--;
			continue;
		}
		if (tX < x && tY > y && s < cul + 8 && s > cul - 8)
		{
			route[i] = '8';
			y++;
			continue;
		}
		if (tX < x && tY < y && w < cul + 8 && w > cul - 8)
		{
			route[i] = '4';
			x--;
			continue;
		}
		if (tX < x && tY < y && n < cul + 8 && n > cul - 8)
		{
			route[i] = '2';
			y--;
			continue;
		}
		if (tX == x + 1 || tY == y + 1 || tX == x - 1 || tY == y - 1)
		{
			route[i] = 0;
			break;
		}

		//0040CAC6
		if (tX == x && tY > y && se < cul + 8 && se > cul - 8)
		{
			route[i] = '9';
			x++;
			y++;
			continue;
		}
		if (tX == x && tY > y && sw <cul + 8 && sw > cul - 8)
		{
			route[i] = '7';
			x--;
			y++;
			continue;
		}
		if (tX == x && tY < y && ne < cul + 8 && ne > cul - 8)
		{
			route[i] = '3';
			x++;
			y--;
			continue;
		}
		if (tX == x && tY < y && nw < cul + 8 && nw > cul - 8)
		{
			route[i] = '1';
			x--;
			y--;
			continue;
		}
		if (tX < x && tY == y && sw < cul + 8 && sw > cul - 8)
		{
			route[i] = '7';
			x--;
			y++;
			continue;
		}
		if (tX < x && tY == y && nw  < cul + 8 && nw > cul - 8)
		{
			route[i] = '1';
			x--;
			y--;
			continue;
		}
		if (tX > x && tY == y && se < cul + 8 && se > cul - 8)
		{
			route[i] = '9';
			x++;
			y++;
			continue;
		}
		if (tX > x && tY == y && ne < cul + 8 && ne > cul - 8)
		{
			route[i] = '3';
			x++;
			y--;
			continue;
		}

		break;
	}

	route[i] = 0;

	if (lastX == x && lastY == y)
		return 0;

	*targetX = x;
	*targetY = y;

	if (lastX == x && lastY == y)
		return 0;

	return 1;
}

int GetDamage(int dam, int ac, int combat)
{
	int calcDmg = dam - (ac >> 1);
	combat >>= 1;
	if (combat > 7)
		combat = 7;

	int calcRand = 12 - combat;
	int incDmg = (Rand() % calcRand) + combat + 99;

	calcDmg = (calcDmg * incDmg) / 100;
	if (calcDmg < -50)
		calcDmg = 0;
	else if (calcDmg >= -50 && calcDmg < 0)
		calcDmg = (calcDmg + 50) / 7;
	else if (calcDmg >= 0 && calcDmg <= 50)
		calcDmg = ((calcDmg * 5) >> 2) + 7;

	if (calcDmg <= 0)
		calcDmg = 1;

	return calcDmg;
}
/*
INT32 GetParryRate(CMob *mob, INT32 bonus, INT32 dex, INT32 *info)
{
	if(bonus > 100)
		bonus = 100;

	if(bonus < 0)
		bonus = 0;

	INT32 LOCAL_1 = mob->Mobs.Player.Status.DEX;
	if(LOCAL_1 > 1000)
		LOCAL_1 = 1000;

	INT32 LOCAL_2 = mob->Mobs.Player.Status.DEX - 1000;
	if(LOCAL_2 < 0)
		LOCAL_2 = 0;

	if(LOCAL_2 > 2000)
		LOCAL_2 = 2000;

	INT32 LOCAL_3 = mob->Mobs.Player.Status.DEX - 3000;
	if(LOCAL_3 < 0)
		LOCAL_3 = 0;

	INT32 LOCAL_4 = (LOCAL_1 >> 1) + ((LOCAL_2 >> 2) + bonus) + (LOCAL_3 >> 3);
	LOCAL_4 -= dex;

	INT32 LOCAL_5 = *info;
	if(LOCAL_5 & 20)
		LOCAL_4 += 100;

	if(LOCAL_5 & 0x80)
		LOCAL_4 += 50;

	if(LOCAL_5 & 200)
		LOCAL_5 += 50;

	if(LOCAL_4 > 650)
		LOCAL_4 = 650;

	if(LOCAL_4 < 1)
		LOCAL_4 = 1;
,}*/

//MISS FROST
INT32 GetParryRate(int clientId, int mobId, int type)
{
	constexpr std::array pEvadeEsfera =
	{
		0, 10, 0, 0, 10, 0, 0, 10, 0, 16, 10, 0, 0, 60, 60, 50, 60, 0, 0, 0
	};

	INT32 dex = pMob[clientId].Mobs.Player.Status.DEX / 5; // arg3?
	if (pMob[clientId].Mobs.Player.AffectInfo.Evasion)
		dex += 150;

	if (type == -2)
		dex += 300;

	if (pMob[clientId].Mobs.Player.AffectInfo.SpeedMov)
		dex += 50;

	INT32 targetDex = pMob[mobId].Mobs.Player.Status.DEX; // local1
	if (targetDex > 700)
		targetDex = 700;

	INT32 targetDexCalc1 = pMob[mobId].Mobs.Player.Status.DEX - 700; // local2
	if (targetDexCalc1 < 0)
		targetDexCalc1 = 0;

	if (targetDexCalc1 > 1000)
		targetDexCalc1 = 1000;

	INT32 targetDexCalc2 = pMob[mobId].Mobs.Player.Status.DEX - 2000;
	if (targetDexCalc2 < 0)
		targetDexCalc2 = 0;

	// ECX = LOCAL_1 >> 1
	// ESI = LOCAL_2 >> 2 + arg2
	// EAX = LOCAL_3 >> 3
	// LOCAL_4 = ESI + ECX + EAX
	INT32 calcParry = (targetDex >> 1) + (targetDexCalc1 >> 2) + (targetDexCalc2 >> 3);//(LOCAL_3 >> 3) + ((LOCAL_2 + (LOCAL_1 >> 1)) >> 2 + player[clientId].Parry);
	calcParry -= dex;

	if (pMob[mobId].Mobs.Player.Equip[14].Index >= 3980 && pMob[mobId].Mobs.Player.Equip[14].Index <= 3999)
	{
		int itemId = pMob[mobId].Mobs.Player.Equip[14].Index - 3980;
		calcParry += pEvadeEsfera[itemId];
	}

	if (pMob[clientId].Mobs.Player.Equip[14].Index >= 3980 && pMob[clientId].Mobs.Player.Equip[14].Index <= 3999)
	{
		int itemId = pMob[clientId].Mobs.Player.Equip[14].Index - 3980;
		calcParry += pEvadeEsfera[itemId];
	}

	if (calcParry > 750)
		calcParry = 750;

	if (pMob[clientId].Mobs.Player.ClassInfo == 1 && (pMob[clientId].Mobs.Player.Learn[0] & (1 << (47 % 24))) && type == -2)
		calcParry -= 50;

	if (pMob[clientId].Mobs.Player.ClassInfo == 0 && ((pMob[clientId].Mobs.Player.Learn[0] & (1 << 7)) || (pMob[clientId].Mobs.Player.Learn[0] & (1 << 23))) && type == -1)
		calcParry -= 75;

	calcParry += pMob[mobId].Parry;

	int jewelIndex = pMob[clientId].Jewel;
	if (jewelIndex >= 0 && jewelIndex < 32 && (pMob[clientId].Mobs.Affects[jewelIndex].Value & 64) != 0)
		calcParry -= 50;

	if ((pMob[clientId].Mobs.Player.Learn[0] & (1 << 28)))
		calcParry -= 75;

	calcParry -= pMob[clientId].HitRate;

	if (calcParry < 1)
		calcParry = 1;

	return calcParry;
}

int GetPKPoint(int Index)
{
	return pMob[Index].Mobs.Player.Inventory[63].Effect[0].Index;
}

INT32 GetSkillDamage_PvP(INT32 skillId, CMob* player, INT32 weather, INT32 weaponDamage)
{ //7DCDD8
	INT32 value[5];
	INT32 damage[2];

	INT32 type = SkillData[skillId].InstanceType;  // local1

	auto mob = &player->Mobs.Player;
	INT32 mod = skillId % 0x18;
	value[0] = (mod >> 3) + 1; // local2  - 3 

	value[1] = mob->Status.Level; // local3  - 199
	if (mob->Equip[0].EFV2 >= CELESTIAL)
		value[1] += 400;



	if (value[1] < 0)
		value[1] = 0;

	if (value[1] > 600)
		value[1] = 600;

	value[2] = mob->Status.Mastery[value[0]]; //local4

	damage[0] = SkillData[skillId].InstanceValue; //local5
	damage[1] = SkillData[skillId].AffectValue; //local6 - TickValue old

	INT32 retn = 0; //local7

	if (type == 0)
	{
		switch (skillId)
		{

		case 11:
			retn = value[2] / 10 + damage[1];
			break;
		case 13:
			retn = ((value[2] * 3) >> 2) + damage[1];
			break;
		case 41:
			retn = value[2] / 25 + 2;
			break;
		case 43:
			retn = value[2] / 3 + damage[1];
			break;
		case 44:
			retn = ((value[2] * 3) / 20 + damage[1]) << 1;
			break;
		case 45:
			retn = (value[2] / 10 + damage[1]);
			break;
			//	default:
			//		return retn;
		}
	}
	else if (type >= 1 && type <= 5)
	{
		int local8 = skillId >> 3;

		if (skillId == 97)
			retn = value[1] * 15 + damage[0];
		else if (mob->ClassInfo == 0 && local8 == 1) // TK
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.DEX * 2) + (weaponDamage * 2.3);

		else if (mob->ClassInfo == 0 && local8 != 1)
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + (mob->Status.INT / 2);

			if (skillId == 7 || skillId >= 17 && skillId <= 23 && (mob->Learn[0] & 0x800000))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 110 / 100);

			if (skillId == 7)
				retn += (retn * 10 / 100);
		}
		else if (mob->ClassInfo == 1) //Foema
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 1); //quanto maior menos dano e

			if (skillId == 28) // CHOQUE DIVINO
				retn += (mob->Status.curHP * 10 / 100);
		}
		else if (mob->ClassInfo == 2) ////BeastMaster
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 0.7);

			// Com oitava habilidade
			if (skillId == 48 || skillId == 50 || skillId == 52 || skillId == 55 && (mob->Learn[0] & 0x80))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 108 / 100);

			retn += (retn * 5 / 100);
		}
		else if (mob->ClassInfo == 3) //Huntress
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.STR * 3) + (weaponDamage * 3);


		//teste aumentar ataque arch
		switch (mob->ClassInfo) {
		case 0: // tk mg
			if (mob->Equip[0].EFV2 == ARCH) {
				retn = ((damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT * 4.3)) * 0.3;

			}
			break;
		case 1: // Foema
			if (mob->Equip[0].EFV2 == ARCH) {
				retn = ((damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT * 4.3)) * 0.3;
			}
			break;
		case 2: // bm mg
			if (mob->Equip[0].EFV2 == ARCH) {
				retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT * 0.9);
			}
			break;
		default:
			// Trate de outros casos, se necessário
			break;
		}




		//ataque celestial
		switch (mob->Equip[0].EFV2) {
		case CELESTIAL:
		case SUBCELESTIAL:
			switch (mob->ClassInfo) {
			case 1: // Foema
				retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 2.1);
				break;
			case 0: // tk mg
				retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 1.9);
				break;

			case 2: // bm mg
				retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 2.3);
				break;
			default:
				// Tratar outros casos, se necessário
				break;
			}
			break;
		default:
			// Tratar outros casos, se necessário
			break;
		}



		if (weather == 1)
		{
			if (skillId == 39)
				retn = retn * 100 / 100;  // Aumento de 0% no ataque
			else if (skillId == 48)
				retn = retn * 90 / 100;
			else if (skillId == 17)
				retn = retn * 90 / 100;
			else if (skillId == 33)
				retn = retn * 150 / 100;
		}
		else if (weather == 2 && type == 3)
			retn = retn * 120 / 100;

		if (skillId == 97)
		{
			retn = retn;
			return retn;
		}
		else if (mob->ClassInfo || local8 != 1)
		{
			if (mob->ClassInfo == 3)
				retn = (retn * 5 / 4);
			else
			{
				retn = ((player->MagicIncrement * 2) + 100) * retn / 100;
				retn += (retn * 10 / 100);
			}
		}
		else
			return (retn * 5 / 4);
	}
	else if (type == 6)
		retn = (value[2] * 3 + damage[0]);
	else if (type == 11)
	{
		retn = damage[0];
		return retn;
	}
	else
		retn = player->MagicIncrement;


	//Tempestade de Raios 
	if (skillId == 79)
		retn = mob->Status.Attack * 95 / 100; //aqui aumenta o dano da 8 skill



	return retn;
}

INT32 GetSkillDamage_PvM(INT32 skillId, CMob* player, INT32 weather, INT32 weaponDamage)
{ //7DCDD8
	INT32 value[5];
	INT32 damage[2];

	INT32 type = SkillData[skillId].InstanceType;  // local1

	auto mob = &player->Mobs.Player;

	INT32 mod = skillId % 0x18;
	value[0] = (mod >> 3) + 1; // local2  - 3 
	value[1] = mob->Status.Level; // local3  - 199

	if (mob->Equip[0].EFV2 >= CELESTIAL)
		value[1] += 400;

	if (value[1] < 0)
		value[1] = 0;

	if (value[1] > 600)
		value[1] = 600;

	value[2] = mob->Status.Mastery[value[0]]; //local4

	damage[0] = SkillData[skillId].InstanceValue; //local5
	damage[1] = SkillData[skillId].AffectValue; //local6 - TickValue old

	INT32 retn = 0; //local7

	if (type == 0)
	{
		switch (skillId)
		{

		case 11:
			retn = value[2] / 10 + damage[1];
			break;
		case 13:
			retn = ((value[2] * 3) >> 2) + damage[1];
			break;
		case 41:
			retn = value[2] / 25 + 2;
			break;
		case 43:
			retn = value[2] / 3 + damage[1];
			break;
		case 44:
			retn = ((value[2] * 3) / 20 + damage[1]) << 1;
			break;
		case 45:
			retn = (value[2] / 10 + damage[1]);
			break;
			//	default:
			//		return retn;
		}
	}
	else if (type >= 1 && type <= 5)
	{
		int local8 = skillId >> 3;

		if (skillId == 97)
			retn = value[1] * 15 + damage[0];
		else if (mob->ClassInfo == 0 && local8 == 1) // TK
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.DEX) + (weaponDamage * 3);
		else if (mob->ClassInfo == 0 && local8 != 1)
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + (mob->Status.INT / 2);

			if (skillId == 7 || skillId >= 17 && skillId <= 23 && (mob->Learn[0] & 0x800000))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 108 / 100);

			if (skillId == 7)
				retn += (retn * 10 / 100);
		}
		else if (mob->ClassInfo == 1)
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 2) + weaponDamage;

			if (skillId >= 32 && skillId <= 39 && (mob->Learn[0] & 0x8000))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 115 / 100);

			if (skillId == 40 && (mob->Learn[0] & 0x800000))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 115 / 100);

			if (skillId == 28) // CHOQUE DIVINO
				retn += (mob->Status.curHP * 10 / 100);
		}
		else if (mob->ClassInfo == 2)
		{
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.INT / 2);

			// Com oitava habilidade
			if (skillId == 48 || skillId == 50 || skillId == 52 || skillId == 55 && (mob->Learn[0] & 0x80))
				retn = (damage[0] + value[2]) + (value[1] >> 1) + weaponDamage + ((mob->Status.INT / 2) * 115 / 100);

			retn += (retn * 8 / 100);
		}
		else if (mob->ClassInfo == 3)
			retn = (damage[0] + value[2]) + (value[1] >> 1) + (mob->Status.STR * 3) + (weaponDamage * 3);

		if (weather == 1)
		{
			if (skillId == 39 || skillId == 48)
				retn = retn * 90 / 100;
			else if (skillId == 17)
				retn = retn * 90 / 100;
			else if (skillId == 33)
				retn = retn * 150 / 100;
		}
		else if (weather == 2 && type == 3)
			retn = retn * 120 / 100;

		if (skillId == 97)
		{
			retn = retn;
			return retn;
		}
		else if (mob->ClassInfo || local8 != 1)
		{
			if (mob->ClassInfo == 3)
				retn = (retn * 5 / 4);
			else
			{
				retn = ((player->MagicIncrement * 2) + 100) * retn / 100;
				retn = retn * 5 / 4;
			}
		}
		else
			return (retn * 5 / 4);
	}
	else if (type == 6)
		retn = (value[2] * 3 + damage[0]);
	else if (type == 11)
	{
		retn = damage[0];
		return retn;
	}
	else
		retn = player->MagicIncrement;

	if (skillId == 79)
		retn = mob->Status.Attack;

	return retn;
}

INT32 GetSkillDamage_2(INT32 damage, INT32 defenserAC, INT32 master)
{
	int calcDmg = damage - (defenserAC >> 1); // local_1

	if (master > 15)
		master = 15;

	int delta = 21 - master;
	int rnd = (Rand() % delta) + master + 90; // local3

	calcDmg = calcDmg * rnd / 100;

	if (calcDmg < -50)
		calcDmg = 0;
	else if (calcDmg >= -50 && calcDmg <= 0)
		calcDmg = (calcDmg + 50) / 10;
	else if (calcDmg >= 0 && calcDmg <= 45)
		calcDmg = ((calcDmg * 5) >> 2) + 5;
	else if (calcDmg <= 0)
		calcDmg = 1;

	return calcDmg;
}

int GetVillage(unsigned int x, unsigned int y)
{
	for (int i = 0; i < 5; i++)
	{
		if (x >= g_pCityZone[i].city_min_x && x <= g_pCityZone[i].city_max_x &&
			y >= g_pCityZone[i].city_min_y && y <= g_pCityZone[i].city_max_y)
			return i;
	}
	return 5;
}




int GetArena(unsigned int x, unsigned int y)
{
	for (int i = 0; i < 4; i++)
	{
		if (x >= g_pArenaArea[i][0] && x <= g_pArenaArea[i][1] && y >= g_pArenaArea[i][2] && y <= g_pArenaArea[i][3])
			return i;
	}

	return 5;
}

int GetEmptyAffect(int mobId, int buffId)
{
	for (int i = 0; i < 32; i++)
		if (pMob[mobId].Mobs.Affects[i].Index == buffId)
			return i;

	for (int i = 0; i < 32; i++)
		if (!pMob[mobId].Mobs.Affects[i].Index)
			return i;

	return -1;
}

int GetCurKill(int Index)
{
	return pMob[Index].Mobs.Player.Inventory[63].EFV1;
}

int GetTotKill(int Index)
{
	unsigned char f_tFrag = pMob[Index].Mobs.Player.Inventory[63].EFV2;
	unsigned char s_tFrag = pMob[Index].Mobs.Player.Inventory[63].EFV3;
	return f_tFrag + (s_tFrag << 8);
}

int GetGuilty(int Index)
{// 0x004012CB
	int guilty = pMob[Index].Mobs.Player.Inventory[63].EF2;
	int value = guilty & 0xFF;

	if (value > 50)
	{
		pMob[Index].Mobs.Player.Inventory[63].EF2 = 0; // 0041E775  |. C680 906C5C01 >MOV BYTE PTR DS:[EAX+15C6C90],0
		value = 0;
	}

	return value;
}

void GetHitPosition(int arg1, int arg2, int* arg3, int* arg4)
{
	if (arg1 == *arg3 && arg2 == *arg4)
		return;

	if (arg1 == 0 || arg2 == 0 || *arg3 == 0 || *arg4 == 0)
		return;

	INT32 LOCAL_1, LOCAL_2, LOCAL_3, LOCAL_4, LOCAL_5, LOCAL_6;
	//0040D0E5
	if (arg1 > *arg3)
		LOCAL_1 = arg1 - *arg3;
	else
		LOCAL_1 = *arg3 - arg1;

	if (arg2 > *arg4)
		LOCAL_2 = arg2 - *arg4;
	else
		LOCAL_2 = *arg4 - arg2;

	INT32 LOCAL_7 = GetDistance(arg1, arg2, *arg3, *arg4);

	if (LOCAL_7 <= 1)
		return;

	INT32 LOCAL_8;
	if (LOCAL_1 > LOCAL_2)
	{
		if (!(*arg3 - arg1))
			return;

		// 0040D170
		LOCAL_5 = ((*arg4 - arg2) * 1000) / (*arg3 - arg1);
		LOCAL_6 = (arg2 * 1000) - (LOCAL_5 * arg1);

		if (arg1 < *arg3)
			LOCAL_3 = 1;
		else
			LOCAL_3 = -1;

		arg1 = arg1 + LOCAL_3;
		if (LOCAL_1 == LOCAL_2)
		{
			if (arg2 < *arg4)
				arg2++;
			else
				arg2--;
		}

		INT32 LOCAL_9 = LOCAL_5 * arg1 + LOCAL_6;
		INT32 LOCAL_10 = LOCAL_9 / 1000;

		LOCAL_8 = g_pHeightGrid[LOCAL_10 - g_HeightPosY][arg1 - g_HeightPosX]; // look

		if (LOCAL_8 == 127)
		{
			*arg3 = 0;
			*arg4 = 0;

			return;
		}

		INT32 LOCAL_11 = LOCAL_1;
		for (INT32 LOCAL_12 = arg1; (LOCAL_12 != *arg3); LOCAL_12 += LOCAL_3)
		{
			if (LOCAL_12 == arg1)
			{
				LOCAL_11 = LOCAL_11 - 1;
				if (LOCAL_11 < 1)
					break;

				continue;
			}

			LOCAL_9 = LOCAL_5 * LOCAL_12 + LOCAL_6;
			LOCAL_10 = LOCAL_9 / 1000;

			LOCAL_4 = LOCAL_8;

			LOCAL_8 = g_pHeightGrid[LOCAL_10 - g_HeightPosY][LOCAL_12 - g_HeightPosX];
			if (LOCAL_8 == 127)
			{
				*arg3 = 0;
				*arg4 = 0;

				return;
			}

			if (LOCAL_8 > (LOCAL_4 + 8) || LOCAL_8 < LOCAL_4 - 8)
			{
				*arg3 = LOCAL_12;
				*arg4 = LOCAL_10;

				return;
			}
			LOCAL_11 = LOCAL_11 - 1;

			if (LOCAL_11 < 1)
				break;
		}
	}

	else
	{
		if (!(*arg4 - arg2))
			return;

		LOCAL_5 = (*arg3 - arg1) * 1000 / (*arg4 - arg2);
		LOCAL_6 = (arg1 * 1000) - (LOCAL_5 * arg2);

		if (arg2 < *arg4)
			LOCAL_3 = 1;
		else
			LOCAL_3 = -1;

		arg2 = arg2 + LOCAL_3;
		if (LOCAL_1 == LOCAL_2)
		{
			if (arg1 < *arg3)
				arg1++;
			else
				arg1--;
		}

		INT32 LOCAL_13 = LOCAL_5 * arg2 + LOCAL_6;
		INT32 LOCAL_14 = LOCAL_13 / 1000;

		LOCAL_8 = g_pHeightGrid[arg2 - g_HeightPosY][LOCAL_14 - g_HeightPosX];

		if (LOCAL_8 == 127)
		{
			*arg3 = 0;
			*arg4 = 0;

			return;
		}

		INT32 LOCAL_15 = LOCAL_2;
		for (INT32 LOCAL_16 = arg2; LOCAL_16 != *arg4; LOCAL_16 += LOCAL_3)
		{
			if (LOCAL_16 == arg2)
			{
				LOCAL_15--;

				if (LOCAL_15 < 1)
					break;

				continue;
			}

			LOCAL_13 = LOCAL_5 * LOCAL_16 + LOCAL_6;
			LOCAL_14 = LOCAL_13 / 1000;

			LOCAL_4 = LOCAL_8;
			LOCAL_8 = g_pHeightGrid[LOCAL_16 - g_HeightPosY][LOCAL_14 - g_HeightPosX];
			if (LOCAL_8 == 127)
			{
				*arg3 = 0;
				*arg4 = 0;

				return;
			}

			if (LOCAL_8 > (LOCAL_4 + 8) || LOCAL_8 < LOCAL_4 - 8)
			{
				*arg3 = LOCAL_14;
				*arg4 = LOCAL_16;

				return;
			}

			LOCAL_15--;
			if (LOCAL_15 < 1)
				break;
		}
	}
}

void GetMultiAttack(int attackerId, int* target, p367* p)
{
	INT32 first = 0;
	for (INT32 i = 0; i < 13; i++)
	{
		if (target[i] > 0 && target[i] < MAX_MOB)
		{
			first = target[i];
			break;
		}
	}

	if (first == 0)
		return;

	p->Header.ClientId = 0x7530;
	p->attackerId = attackerId;
	p->Header.TimeStamp = clock();

	p->attackerPos.X = pMob[attackerId].Target.X;
	p->attackerPos.Y = pMob[attackerId].Target.Y;

	p->targetPos.X = pMob[first].Target.X;
	p->targetPos.Y = pMob[first].Target.Y;

	p->Header.Size = sizeof p367;
	p->Header.PacketId = 0x367;

	p->doubleCritical = 0;
	p->currentMp = 0;
	p->currentExp = -1;

	p->skillParm = 0;
	p->skillId = -1;
	p->reqMP = 0;
	p->Motion = -1;

	if (attackerId >= MAX_PLAYER)
	{
		INT32 _rand = Rand() % 100;
		if (pMob[attackerId].Mobs.Player.SkillBar1[0] != -1 && _rand >= 25 && _rand <= 40)
			p->skillId = pMob[attackerId].Mobs.Player.SkillBar1[0];
		else if (pMob[attackerId].Mobs.Player.SkillBar1[1] != -1 && _rand >= 0 && _rand <= 49)
			p->skillId = pMob[attackerId].Mobs.Player.SkillBar1[1];
		else if (pMob[attackerId].Mobs.Player.SkillBar1[2] != -1 && _rand >= 50 && _rand <= 84)
			p->skillId = pMob[attackerId].Mobs.Player.SkillBar1[2];
		else if (pMob[attackerId].Mobs.Player.SkillBar1[3] != -1 && _rand >= 85 && _rand <= 99)
			p->skillId = pMob[attackerId].Mobs.Player.SkillBar1[3];

		if (p->skillId != -1)
		{
			//Skill recuperar
			if (p->skillId == 29)
			{
				INT32 leader = pMob[attackerId].Leader;
				if (leader <= 0)
					leader = attackerId;

				// Pega 5% do HP do leader
				INT32 heal = pMob[leader].Mobs.Player.Status.maxHP * 5 / 100;

				p->Target[0].Index = leader;
				p->Target[0].Damage = -heal;
				return;
			}
		}
	}

	INT32 total = 0;
	for (INT32 i = 0; i < 13; i++)
	{
		if (p->skillId == -1 && total == 1)
			break;

		INT32 mobId = target[i];
		if (mobId <= 0 || mobId >= MAX_PLAYER)
			continue;

		INT32 damage = 0;
		if (p->skillId != -1)
		{
			damage = GetSkillDamage_PvM(p->skillId, &pMob[attackerId], sServer.Weather, pMob[attackerId].WeaponDamage);

			damage = GetSkillDamage_2(damage, pMob[attackerId].Mobs.Player.Status.Defense, 15);
		}
		else
			damage = GetDamage(pMob[attackerId].Mobs.Player.Status.Attack, pMob[mobId].Mobs.Player.Status.Defense, 0);

		if (damage > 0 && mobId < MAX_PLAYER && pMob[mobId].ReflectDamage > 0)
		{
			damage -= pMob[mobId].ReflectDamage;

			if (damage < 0)
				damage = 0;
		}

		p->Target[total].Index = mobId;
		p->Target[total].Damage = damage;

		total++;
	}
}

void GetAttack(int clientId, int mobId, p39D* p)
{
	memset(p, 0, sizeof p39D);

	p->Header.ClientId = 0x7531;
	p->attackerId = clientId;
	p->Header.TimeStamp = clock();

	p->attackerPos.X = pMob[clientId].Target.X;
	p->attackerPos.Y = pMob[clientId].Target.Y;

	p->targetPos.X = pMob[mobId].Target.X;
	p->targetPos.Y = pMob[mobId].Target.Y;

	//0041D27A
	p->Header.Size = sizeof p39D;
	p->Header.PacketId = 0x39D;

	p->doubleCritical = 0;
	p->currentMp = -1;
	p->currentExp = -1;

	p->Target.Damage = 0;

	//p->unknow_2 = -2;
	p->Target.Index = mobId;

	INT32 LOCAL_1 = -1;
	p->skillParm = 0;
	p->skillId = -1;

	p->Motion = Rand() % 3 + 4;

	if (clientId >= MAX_PLAYER)
	{
		INT32 LOCAL_2 = GetDistance(pMob[clientId].Target.X, pMob[clientId].Target.Y, pMob[mobId].Target.X, pMob[mobId].Target.Y);

		INT16 LOCAL_3;
		INT32 LOCAL_4;
		if (LOCAL_2 < 3)
		{
			LOCAL_3 = pMob[clientId].Mobs.Player.Status.Mastery[0];
			LOCAL_4 = pMob[clientId].Mobs.Player.Status.Mastery[1];
		}
		else
		{
			LOCAL_3 = pMob[clientId].Mobs.Player.Status.Mastery[2];
			LOCAL_4 = pMob[clientId].Mobs.Player.Status.Mastery[3];
		}

		p->Motion = 0;

		if ((LOCAL_3 & 0xFF) == 0xFF)
			LOCAL_3 = 0xFF;

		// 0041D3B1
		//LOCAL_3 &= 0xFF;

		if (LOCAL_3 == 0x79)
		{
			p->skillId = 103;
			p->skillParm = 5;
		}
		else if (LOCAL_3 == 0x7A)
		{
			p->skillId = 0x69;
			p->skillParm = 1;
		}
		else if (LOCAL_3 == 0x7B)
		{
			p->skillId = 0x65;
			p->skillParm = 1;
		}
		else if (LOCAL_3 == 0x7C)
		{
			p->skillId = 0x65;
			p->skillParm = 2;
		}
		else if (LOCAL_3 == 0x7D)
		{
			p->skillId = 0x28;
			p->skillParm = 1;
		}
		else if (LOCAL_3 == 0x7E)
		{
			p->skillId = 0x28;
			p->skillParm = 2;
		}

		else if (LOCAL_3 == 0x7F)
		{
			p->skillId = 0x28;
			p->skillParm = 3;
		}
		else if (LOCAL_3 == 0x80)
		{
			p->skillId = 0x21;
			p->skillParm = 0xFC;
			p->Motion = 0xFC;
		}
		else
			p->skillId = LOCAL_3;

		if (LOCAL_4 != 0)
		{
			p->Motion = 4;

			INT32 LOCAL_5 = Rand() & 0x80000003;
			if (LOCAL_4 == 3)
			{
				if (LOCAL_5 <= 1)
					p->Motion++;
			}
			else if (LOCAL_4 == 6)
			{
				if (LOCAL_5 <= 1)
					p->Motion++;
				else
					p->Motion += 2;
			}
			else if (LOCAL_4 == 7)
			{
				if (LOCAL_5 == 1)
					p->Motion++;
				else
					p->Motion += 2;
			}
			else if (LOCAL_4 == 15)
			{
				if (LOCAL_5 == 1)
					p->Motion++;
				else if (LOCAL_5 == 2)
					p->Motion += 2;
				else if (LOCAL_5 == 3)
					p->Motion += 3;
			}
			else if (LOCAL_4 == 0x18)
			{
				if (LOCAL_5 <= 1)
					p->Motion += 3;
				else
					p->Motion += 4;
			}
			else if (LOCAL_4 == 0x1B)
			{
				if (LOCAL_5 == 1)
					p->Motion++;
				else if (LOCAL_5 == 2)
					p->Motion += 3;
				else if (LOCAL_5 == 3)
					p->Motion += 4;
			}
			else if (LOCAL_4 == 0x17)
			{
				if (LOCAL_5 == 1)
					p->Motion++;
				else if (LOCAL_5 == 2)
					p->Motion += 2;
				else if (LOCAL_5 == 3)
					p->Motion += 4;
			}
		}

		INT32 LOCAL_6 = Rand() % 100;
		if (pMob[clientId].Mobs.Player.SkillBar1[3] != -1 && LOCAL_6 >= 0x19 && LOCAL_6 <= 40)
		{// skillData base = 7DCDD8
			INT32 LOCAL_7 = pMob[clientId].Mobs.Player.SkillBar1[3];
			INT32 LOCAL_8 = SkillData[LOCAL_7].InstanceType;
			INT32 LOCAL_9 = pMob[clientId].Leader;

			if (LOCAL_9 <= 0)
				LOCAL_9 = clientId;

			INT32 LOCAL_10 = pMob[clientId].Mobs.Player.Status.curHP;
			LOCAL_10 = LOCAL_10 * 10;
			LOCAL_10 = LOCAL_10 / pMob[clientId].Mobs.Player.Status.maxHP;
			INT32 LOCAL_11 = pMob[LOCAL_9].Mobs.Player.Status.curHP;
			LOCAL_11 = LOCAL_11 * 10;
			LOCAL_11 = LOCAL_11 / pMob[clientId].Mobs.Player.Status.maxHP;

			if (LOCAL_8 == 6 && LOCAL_10 <= 8 && LOCAL_11 <= 8)
			{
				p->skillId = LOCAL_7;

				INT32 LOCAL_12 = clientId;
				if (LOCAL_10 > LOCAL_11)
					LOCAL_12 = LOCAL_9;

				INT32 LOCAL_13 = pMob[LOCAL_12].Mobs.Player.Status.curHP / 10;

				p->Target.Index = LOCAL_12;
				p->Target.Damage = -LOCAL_13;

				return;
			}
		}

		if (pMob[clientId].Mobs.Player.SkillBar1[0] != -1 && LOCAL_6 >= 0 && LOCAL_6 <= 25)
		{
			INT32 LOCAL_14 = pMob[clientId].Mobs.Player.SkillBar1[0];
			INT32 LOCAL_15 = SkillData[LOCAL_14].InstanceType;

			LOCAL_1 = LOCAL_15 - 2;

			p->skillId = LOCAL_14;
		}
		else if (pMob[clientId].Mobs.Player.SkillBar1[1] != -1 && LOCAL_6 >= 26 && LOCAL_6 <= 50)
		{
			INT32 LOCAL_16 = pMob[clientId].Mobs.Player.SkillBar1[1];
			INT32 LOCAL_17 = SkillData[LOCAL_16].InstanceType;

			LOCAL_1 = LOCAL_17 - 2;

			p->skillId = LOCAL_16;
		}
		else if (pMob[clientId].Mobs.Player.SkillBar1[2] != -1 && LOCAL_6 >= 51 && LOCAL_6 <= 75)
		{
			INT32 LOCAL_16 = pMob[clientId].Mobs.Player.SkillBar1[2];
			INT32 LOCAL_17 = SkillData[LOCAL_16].InstanceType;

			LOCAL_1 = LOCAL_17 - 2;

			p->skillId = LOCAL_16;
		}
		else if (pMob[clientId].Mobs.Player.SkillBar1[3] != -1 && LOCAL_6 >= 51 && LOCAL_6 <= 75)
		{
			INT32 LOCAL_16 = pMob[clientId].Mobs.Player.SkillBar1[3];
			INT32 LOCAL_17 = SkillData[LOCAL_16].InstanceType;

			LOCAL_1 = LOCAL_17 - 2;

			p->skillId = LOCAL_16;
		}
	}

	INT32 LOCAL_20 = pMob[clientId].Mobs.Player.Status.Attack;

	LOCAL_20 = GetDamage(LOCAL_20, pMob[mobId].Mobs.Player.Status.Defense, 0);

	if (LOCAL_1 >= 0 && LOCAL_1 <= 3)
		LOCAL_20 = LOCAL_20 * (100 - *(BYTE*)(&pMob[mobId].Mobs.Player.Resist + LOCAL_1)) / 100;

	if (LOCAL_20 > 0 && mobId < MAX_PLAYER && pMob[mobId].ReflectDamage > 0)
	{
		LOCAL_20 -= pMob[mobId].ReflectDamage;

		if (LOCAL_20 < 0)
			LOCAL_20 = 0;
	}

	if (LOCAL_20 > 0)
	{
		if (clientId < MAX_PLAYER || pMob[clientId].Mobs.Player.CapeInfo == 4)
		{
			if (mobId < MAX_PLAYER || pMob[mobId].Mobs.Player.CapeInfo == 4)
			{
				LOCAL_20 = LOCAL_20 * 3 / 10;

				eMapAttribute LOCAL_21 = GetAttribute(pMob[mobId].Target.X, pMob[mobId].Target.Y);
				eMapAttribute LOCAL_22 = GetAttribute(pMob[clientId].Target.X, pMob[clientId].Target.Y);

				if (LOCAL_21.Village || !LOCAL_21.PvP)
					LOCAL_20 = 0;

				if (LOCAL_22.Village || !LOCAL_22.PvP)
					LOCAL_20 = 0;
			}
		}

		INT32 LOCAL_23 = pMob[clientId].Leader;
		if (LOCAL_23 == 0)
			LOCAL_23 = clientId;

		INT32 LOCAL_24 = pMob[mobId].Leader;
		if (LOCAL_24 == 0)
			LOCAL_24 = mobId;

		INT32 LOCAL_25 = pMob[clientId].Mobs.Player.GuildIndex;
		INT32 LOCAL_26 = pMob[mobId].Mobs.Player.GuildIndex;    // quem esta sendo atacado
		INT32 ally = g_pGuildAlly[LOCAL_25];
		if (ally == 0)
			ally = -1;

		if (LOCAL_25 == 0 && LOCAL_26 == 0)
			LOCAL_25 = -1;

		if (mobId < MAX_PLAYER && pMob[mobId].GuildDisable)
			LOCAL_26 = -2;

		if (pMob[LOCAL_23].Target.X >= 1041 && pMob[LOCAL_23].Target.X <= 1248 &&
			pMob[LOCAL_23].Target.Y >= 1950 && pMob[LOCAL_23].Target.Y <= 2158 && sServer.RvR.Status == 1)
		{ // se estiver dentro da area
			if (pMob[LOCAL_23].Mobs.Player.CapeInfo == pMob[LOCAL_24].Mobs.Player.CapeInfo)
			{
				LOCAL_20 = 0;
				pMob[clientId].CurrentTarget = 0;
			}
		}

		if (LOCAL_23 == LOCAL_24 || LOCAL_25 == LOCAL_26 || ally == LOCAL_26)
		{
			LOCAL_20 = 0;
			pMob[clientId].CurrentTarget = 0;
		}
	}

	p->Target.Damage = LOCAL_20;
}

STRUCT_ITEM* GetItemPointer(int clientIndex, int invType, int invSlot)
{
	if (clientIndex <= 0 || clientIndex >= MAX_MOB)
		return NULL;

	switch (invType)
	{
	case 0:
		return &pMob[clientIndex].Mobs.Player.Equip[invSlot];
	case 1:
		return &pMob[clientIndex].Mobs.Player.Inventory[invSlot];
	case 2:
	{
		if (clientIndex < MAX_PLAYER)
			return &pUser[clientIndex].User.Storage.Item[invSlot];

		return NULL;
	}
	}

	return NULL;
}

bool GetEmptyItemGrid(int* posX, int* posY)
{
	// segurança de bounds (se pos inicial vier fora)
	if (*posX < 0 || *posY < 0 || *posX >= 4096 || *posY >= 4096)
		return false;

	// Se a posição atual já serve (vazio e height OK)
	if (g_pItemGrid[*posY][*posX] == 0)
	{
		if (g_pHeightGrid[*posY][*posX] != 127)
			return true;
	}

	// Procura em volta (3x3)
	for (int nY = (*posY - 1); nY <= (*posY + 1); nY++)
	{
		for (int nX = (*posX - 1); nX <= (*posX + 1); nX++)
		{
			if (nX < 0 || nY < 0 || nX >= 4096 || nY >= 4096)
				continue;

			if (g_pItemGrid[nY][nX] == 0)
			{
				if (g_pHeightGrid[nY][nX] != 127)
				{
					*posX = nX;
					*posY = nY;
					return true;
				}
			}
		}
	}

	return false;
}

void GetCreateItem(int Index, p26E* p)
{
	const STRUCT_INITITEM* init = &g_pInitItem[Index];

	p->Header.Size = sizeof p26E;
	p->Header.PacketId = 0x26E;
	p->Header.ClientId = 0x7530;

	p->Init.X = init->PosX;
	p->Init.Y = init->PosY;

	p->Index = (Index + 10000);

	memcpy(&p->Item, &init->Item, 8);

	p->Rotation = init->Rotation;
	p->Status = init->Status;
	p->Create = 0;
	p->HeightGrid = init->HeightGrid;
}

INT32 GetUserByName(char* name)
{
	for (INT32 i = 1; i < MAX_PLAYER; i++)
	{
		if (pUser[i].Status != USER_PLAY)
			continue;

		if (!strcmp(pMob[i].Mobs.Player.Name, name))
			return i;
	}

	return 0;
}

INT32 GetEmptyItem()
{
	for (int i = 1; i < 4096; i++)
	{
		if (g_pInitItem[i].Open == 0)
			return i;
	}

	return 0;
}

long long GetExpApply(long long exp, int attackerId, int targetId)
{
	CMob* spwAttacker = &pMob[attackerId];
	CMob* spwTarget = &pMob[targetId];

	long long attacker = spwAttacker->Mobs.Player.Status.Level;
	long long target = spwTarget->Mobs.Player.Status.Level;
	long long ev = spwAttacker->Mobs.Player.Equip[0].EFV2;
	if ((ev <= ARCH && attacker >= MAX_LEVEL) || (ev >= CELESTIAL && attacker >= MAX_LEVEL_CELESTIAL))
		return 0;

	if (attacker >= 400 || target >= 400 || attacker < 0 || target < 0)
		return exp;

	attacker++;
	target++;

	if (ev >= CELESTIAL)
		attacker += (400 + (ev - ARCH) * 50);

	long long	multiexp = target * 100 / attacker;
	if (multiexp < 80 && attacker >= 50)
		multiexp = ((multiexp - 80) * 2) + 100;
	else if (multiexp > 200)
		multiexp = 200;
	else if (multiexp < 0)
		multiexp = 0;

	exp = exp * multiexp / 100;
	if (exp <= 0)
		return 0;

	INT32 posX = spwAttacker->Target.X,
		posY = spwAttacker->Target.Y;

	if (posX >= 1152 && posX <= 1282 && posY >= 130 && posY <= 217)
	{
		INT32 count = 0;
		for (INT32 x = 0; x < 8; x++)
		{
			if (sServer.Nightmare[2].Alive[x])
				continue;

			count++;
		}

		if (ev == MORTAL)
			exp += exp * 20ULL / 100ULL;
		else if (ev == ARCH)
			exp += exp * 15ULL / 100ULL;

		count = 8 - count;

		if (count != 0)
			exp -= static_cast<long long>((exp * (((count * 7) / 0.70f) / 100.0f)));
	}
	else if (posX >= 1049 && posX <= 1130 && posY >= 272 && posY <= 334)
	{
		INT32 count = 0;
		for (INT32 x = 0; x < 8; x++)
		{
			if (sServer.Nightmare[1].Alive[x])
				continue;

			count++;
		}

		if (ev == MORTAL)
			exp += exp * 20ULL / 100ULL;
		else if (ev == ARCH)
			exp += exp * 15ULL / 100ULL;

		count = 8 - count;

		if (count != 0)
			exp -= static_cast<long long>((exp * (((count * 7) / 0.70) / 100)));
	}

	if (spwAttacker->ExpBonus != 0)
		exp = exp + (exp * static_cast<long long>(spwAttacker->ExpBonus) / 100);

	if (sServer.KefraDead)
		exp += (exp / 100ULL) * 50ULL;

	return exp;
}



#pragma region SISTEMA DROP POR TXT


// =====================
// DROP TXT SYSTEM (FIXED / READY)
// =====================
#include <filesystem>
#include <mutex>

// ---- util (ordem correta) ----


static inline std::vector<std::string> splitCSV(const std::string& line)
{
	std::vector<std::string> out;
	std::string cur;
	for (char c : line)
	{
		if (c == ',') { out.push_back(trim(cur)); cur.clear(); }
		else cur.push_back(c);
	}
	out.push_back(trim(cur));
	return out;
}

static inline std::string toUpper(std::string s)
{
	for (auto& ch : s) ch = (char)std::toupper((unsigned char)ch);
	return s;
}

static inline std::string StripInlineComment(std::string s)
{
	// remove comentário # e //
	size_t p = s.find('#');
	if (p != std::string::npos) s = s.substr(0, p);
	p = s.find("//");
	if (p != std::string::npos) s = s.substr(0, p);
	return trim(s);
}

static double ToDoubleSafe(std::string s, double defValue, const char* ctx = "")
{
	s = StripInlineComment(s);
	if (s.empty()) return defValue;

	for (char& c : s) if (c == ',') c = '.';

	try { return std::stod(s); }
	catch (...)
	{
		std::cout << "[Drop] stod invalido (" << ctx << "): '" << s << "'\n";
		return defValue;
	}
}

static int ToIntSafe(std::string s, int defValue, const char* ctx = "")
{
	s = StripInlineComment(s);
	if (s.empty()) return defValue;

	try { return std::stoi(s); }
	catch (...)
	{
		std::cout << "[Drop] stoi invalido (" << ctx << "): '" << s << "'\n";
		return defValue;
	}
}

static inline bool fileExists(const std::string& path)
{
	std::error_code ec;
	return std::filesystem::exists(path, ec);
}

static std::mt19937& rng()
{
	static std::mt19937 gen((unsigned)std::chrono::high_resolution_clock::now().time_since_epoch().count());
	return gen;
}

static inline double rand01()
{
	static std::uniform_real_distribution<double> dist(0.0, 1.0);
	return dist(rng());
}

static inline int randInt(int a, int b)
{
	std::uniform_int_distribution<int> d(a, b);
	return d(rng());
}

static inline std::string normalizeMobName(const std::string& mobName)
{
	std::string s = trim(mobName);

	auto sp = s.find(' ');
	if (sp != std::string::npos) s = s.substr(0, sp);

	auto us = s.find('_');
	if (us != std::string::npos) s = s.substr(0, us);

	while (!s.empty() && s.back() == '_') s.pop_back();
	return s;
}

static bool parseBool(const std::string& s)
{
	std::string u = toUpper(trim(s));
	return (u == "1" || u == "TRUE" || u == "YES" || u == "SIM");
}

// =====================
// 1) PATHS (VOCÊ SÓ MUDA AQUI)
// =====================
static std::string g_dropBaseDirNormal = "C:\\Release\\TMSRV\\Controlador DropNormal\\";
static std::string g_dropBaseDirLists = "C:\\Release\\TMSRV\\controle drop\\";

static std::string g_fileDropNormalConfig = "DropNormal_Config.txt";
static std::string g_fileAffixCount = "Affix_Count.txt";
static std::string g_fileAffixPool = "Affix_Pool.txt";
static std::string g_fileDropSpecialAreas = "DropSpecial_Areas.txt";
static std::string g_fileDropSpecialMobs = "DropSpecial_Mobs.txt";

static std::vector<std::string> g_itemListFiles =
{
	"Acessorios.txt",
	"Arcos_W101.txt",
	"Armas_1M_W1_11.txt",
	"Armas_2M_W3_13.txt",
	"Cajados_Foema.txt",
	"Escudos.txt",
	"Garras_W41.txt",
	"Lancas.txt",
	"Machados.txt",
	"Outras_Armas.txt",
	"Roupas_BeastMaster.txt",
	"Roupas_Foema.txt",
	"Roupas_Huntress.txt",
	"Roupas_TransKnight.txt"
};

// =====================
// 2) DADOS
// =====================
struct DropNormalConfig
{
	double baseChance = 0.002;   // 0.2%
	double pityAdd = 0.0005;  // +0.05% por kill sem drop
	double maxChance = 0.05;    // 5%

	double pNone = 0.70;
	double p1 = 0.25;
	double p2 = 0.05;

	double valueBiasExp = 6.0;
	int levelDropOffset = 40;
};

struct AffixDef
{
	int effectIndex = 0;
	int minValue = 0;
	int maxValue = 0;
	int weight = 1;
};

struct ItemRow
{
	int id = 0;
	int itemType = 0; // 1=WEAPON, 2=ARMOR, 3=ACCESS

	std::string name;
	int levelReal = 0;
	int levelDrop = 0;
	std::string raridade;
	bool isAnct = false;
	bool canDrop = true;
	std::string noDropReason;
};

struct SpecialEntry
{
	int itemId = 0;
	double chance = 0.0;
};

struct PityState
{
	int noDropKills = 0;
};

static DropNormalConfig g_cfg;
static std::vector<AffixDef> g_affixPool;
static std::vector<ItemRow>  g_allItems;

static std::unordered_map<std::string, std::vector<SpecialEntry>> g_specialByArea;
static std::unordered_map<std::string, std::vector<SpecialEntry>> g_specialByMob;

static bool HasSpecialRule(const std::string& mobName, const std::string& areaKey)
{
	if (!areaKey.empty())
	{
		auto itA = g_specialByArea.find(areaKey);
		if (itA != g_specialByArea.end() && !itA->second.empty())
			return true;
	}

	std::string nmob = normalizeMobName(mobName);
	auto itM = g_specialByMob.find(nmob);
	if (itM != g_specialByMob.end() && !itM->second.empty())
		return true;

	return false;
}

static std::unordered_map<int, PityState> g_pityByPlayer;

static std::chrono::steady_clock::time_point g_lastReload = (std::chrono::steady_clock::time_point::min)();
static const std::chrono::minutes g_reloadEvery(10);

static std::mutex g_dropReloadMutex;


static const std::unordered_set<int> g_allowWeapon = { 2,7,8,9,10,11,12,13,14,15,26,42,60 };
static const std::unordered_set<int> g_allowArmor = { 2,3,11,12,13,14,44,45,46,47,54,60 };
static const std::unordered_set<int> g_allowAccess = { 2,3,4,5,7,8,9,10,11,12,13,14,26,29,42,44,45,46,47,48,49,50,51,52,54,60 };

static bool IsAffixAllowed(int itemType, int effectIndex)
{
	if (itemType == 1) return g_allowWeapon.count(effectIndex) != 0;
	if (itemType == 2) return g_allowArmor.count(effectIndex) != 0;
	if (itemType == 3) return g_allowAccess.count(effectIndex) != 0;
	return true; // fallback
}

// =====================
// 3) LOADERS
// =====================
static void loadDropNormalConfig()
{
	std::string path = g_dropBaseDirNormal + g_fileDropNormalConfig;
	if (!fileExists(path))
	{
		std::cout << "[Drop] Arquivo nao encontrado: " << path << " (defaults)\n";
		return;
	}

	std::ifstream in(path);
	std::string line;
	while (std::getline(in, line))
	{
		line = trim(line);
		if (line.empty() || line[0] == '#') continue;

		std::string key, val;
		auto eq = line.find('=');
		if (eq != std::string::npos)
		{
			key = trim(line.substr(0, eq));
			val = trim(line.substr(eq + 1));
		}
		else
		{
			auto parts = splitCSV(line);
			if (parts.size() < 2) continue;
			key = parts[0];
			val = parts[1];
		}

		std::string k = toUpper(key);

		if (k == "BASECHANCE")       g_cfg.baseChance = ToDoubleSafe(val, g_cfg.baseChance, "BASECHANCE");
		else if (k == "PITYADD")     g_cfg.pityAdd = ToDoubleSafe(val, g_cfg.pityAdd, "PITYADD");
		else if (k == "MAXCHANCE")   g_cfg.maxChance = ToDoubleSafe(val, g_cfg.maxChance, "MAXCHANCE");
		else if (k == "PNONE")       g_cfg.pNone = ToDoubleSafe(val, g_cfg.pNone, "PNONE");
		else if (k == "P1")          g_cfg.p1 = ToDoubleSafe(val, g_cfg.p1, "P1");
		else if (k == "P2")          g_cfg.p2 = ToDoubleSafe(val, g_cfg.p2, "P2");
		else if (k == "VALUEBIASEXP")g_cfg.valueBiasExp = ToDoubleSafe(val, g_cfg.valueBiasExp, "VALUEBIASEXP");
		else if (k == "LEVELDROPOFFSET") g_cfg.levelDropOffset = ToIntSafe(val, g_cfg.levelDropOffset, "LEVELDROPOFFSET");
	}
}

static void loadAffixCount()
{
	std::string path = g_dropBaseDirNormal + g_fileAffixCount;
	if (!fileExists(path)) return;

	std::ifstream in(path);
	std::string line;
	while (std::getline(in, line))
	{
		line = trim(line);
		if (line.empty() || line[0] == '#') continue;

		auto parts = splitCSV(line);
		if (parts.size() < 2) continue;

		std::string k = toUpper(parts[0]);
		double v = ToDoubleSafe(parts[1], 0.0, "AffixCount");

		if (k == "PNONE") g_cfg.pNone = v;
		else if (k == "P1") g_cfg.p1 = v;
		else if (k == "P2") g_cfg.p2 = v;
	}
}

static void loadAffixPool()
{
	g_affixPool.clear();

	std::string path = g_dropBaseDirNormal + g_fileAffixPool;
	if (!fileExists(path))
	{
		std::cout << "[Drop] Arquivo nao encontrado: " << path << " (sem affix)\n";
		return;
	}

	std::ifstream in(path);
	std::string line;
	bool skippedHeader = false;

	while (std::getline(in, line))
	{
		line = trim(line);
		if (line.empty() || line[0] == '#') continue;

		auto cols = splitCSV(line);

		if (!skippedHeader)
		{
			skippedHeader = true;
			if (!cols.empty() && !cols[0].empty() && !std::isdigit((unsigned char)cols[0][0]))
				continue;
		}

		if (cols.size() < 4) continue;

		AffixDef a;
		a.effectIndex = ToIntSafe(cols[0], 0, "AffixPool.effectIndex");
		a.minValue = ToIntSafe(cols[1], 0, "AffixPool.min");
		a.maxValue = ToIntSafe(cols[2], 0, "AffixPool.max");
		a.weight = (std::max)(1, ToIntSafe(cols[3], 1, "AffixPool.weight"));

		g_affixPool.push_back(a);
	}
}

static void applyItemRules(ItemRow& it)
{
	it.noDropReason.clear();

	if (it.levelReal == 0) it.levelDrop = 0;
	else it.levelDrop = it.levelReal + g_cfg.levelDropOffset;

	std::string rar = toUpper(it.raridade);
	if (rar == "LE")
	{
		it.canDrop = false;
		it.noDropReason = "RARIDADE_LE_NAO_DROP";
		return;
	}

	if (it.isAnct)
	{
		if (it.levelReal < 100)
		{
			// ok
		}
		else
		{
			it.canDrop = false;
			it.noDropReason = "ANCT_ACIMA_100_NAO_DROP";
			return;
		}
	}
}

static void loadItemLists()
{
	g_allItems.clear();

	for (const auto& f : g_itemListFiles)
	{

		int fileType = 0;
		std::string uf = toUpper(f);

		if (uf.find("ARMAS") != std::string::npos || uf.find("ARCOS") != std::string::npos ||
			uf.find("CAJADOS") != std::string::npos || uf.find("GARRAS") != std::string::npos ||
			uf.find("LANCAS") != std::string::npos || uf.find("MACHADOS") != std::string::npos ||
			uf.find("OUTRAS_ARMAS") != std::string::npos)
			fileType = 1; // WEAPON
		else if (uf.find("ROUPAS") != std::string::npos)
			fileType = 2; // ARMOR
		else if (uf.find("ACESSORIOS") != std::string::npos)
			fileType = 3; // ACCESS


		std::string path = g_dropBaseDirLists + f;
		if (!fileExists(path))
		{
			std::cout << "[Drop] ItemList nao encontrado: " << path << "\n";
			continue;
		}

		std::ifstream in(path);
		std::string line;
		bool skippedHeader = false;

		while (std::getline(in, line))
		{
			line = trim(line);
			if (line.empty() || line[0] == '#') continue;

			auto cols = splitCSV(line);

			if (!skippedHeader)
			{
				skippedHeader = true;
				if (!cols.empty() && toUpper(cols[0]) == "ID") continue;
			}

			// ID,NOME,LEVEL_REAL,LEVEL_DROP,RARIDADE,IS_ANCT,CAN_DROP,NO_DROP_REASON
			if (cols.size() < 7) continue;

			ItemRow it;
			it.id = ToIntSafe(cols[0], 0, "Item.ID");
			it.name = cols[1];
			it.levelReal = ToIntSafe(cols[2], 0, "Item.LevelReal");
			it.levelDrop = ToIntSafe(cols[3], 0, "Item.LevelDrop");
			it.raridade = cols[4];
			it.isAnct = parseBool(cols[5]);
			it.canDrop = parseBool(cols[6]);
			it.itemType = fileType;

			if (cols.size() >= 8) it.noDropReason = cols[7];

			applyItemRules(it);
			g_allItems.push_back(it);
		}
	}
}

static void loadDropSpecial()
{
	g_specialByArea.clear();
	g_specialByMob.clear();

	// Areas: AreaKey,ItemID,Chance
	{
		std::string path = g_dropBaseDirNormal + g_fileDropSpecialAreas;
		if (fileExists(path))
		{
			std::ifstream in(path);
			std::string line;
			bool skippedHeader = false;

			while (std::getline(in, line))
			{
				line = trim(line);
				if (line.empty() || line[0] == '#') continue;

				auto cols = splitCSV(line);

				if (!skippedHeader)
				{
					skippedHeader = true;
					if (!cols.empty() && toUpper(cols[0]).find("AREA") != std::string::npos)
						continue;
				}

				if (cols.size() < 3) continue;

				std::string areaKey = trim(cols[0]);
				SpecialEntry e;
				e.itemId = ToIntSafe(cols[1], 0, "SpecialArea.itemId");
				e.chance = ToDoubleSafe(cols[2], 0.0, "SpecialArea.chance");

				if (e.itemId > 0 && e.chance > 0.0)
					g_specialByArea[areaKey].push_back(e);
			}
		}
	}

	// Mobs: MobName,ItemID,Chance
	{
		std::string path = g_dropBaseDirNormal + g_fileDropSpecialMobs;
		if (fileExists(path))
		{
			std::ifstream in(path);
			std::string line;
			bool skippedHeader = false;

			while (std::getline(in, line))
			{
				line = trim(line);
				if (line.empty() || line[0] == '#') continue;

				auto cols = splitCSV(line);

				if (!skippedHeader)
				{
					skippedHeader = true;
					if (!cols.empty() && toUpper(cols[0]).find("MOB") != std::string::npos)
						continue;
				}

				if (cols.size() < 3) continue;

				std::string mob = normalizeMobName(cols[0]);
				SpecialEntry e;
				e.itemId = ToIntSafe(cols[1], 0, "SpecialMob.itemId");
				e.chance = ToDoubleSafe(cols[2], 0.0, "SpecialMob.chance");

				if (e.itemId > 0 && e.chance > 0.0)
					g_specialByMob[mob].push_back(e);
			}
		}
	}
}

// =====================
// 4) RELOAD
// =====================
static void ReloadDropFiles_IfNeeded()
{
	std::lock_guard<std::mutex> lg(g_dropReloadMutex);

	auto now = std::chrono::steady_clock::now();
	if (g_lastReload != (std::chrono::steady_clock::time_point::min)())
	{
		if (now - g_lastReload < g_reloadEvery)
			return;
	}

	g_lastReload = now;

	loadDropNormalConfig();
	loadAffixCount();
	loadAffixPool();
	loadItemLists();
	loadDropSpecial();

	std::cout << "[Drop] Reload OK. Items=" << g_allItems.size()
		<< " AffixPool=" << g_affixPool.size()
		<< " SpecialAreas=" << g_specialByArea.size()
		<< " SpecialMobs=" << g_specialByMob.size()
		<< "\n";
}

// =====================
// 5) AFFIX / ITEM PICK
// =====================
static int rollAffixCount()
{
	double r = rand01();
	if (r < g_cfg.pNone) return 0;
	r -= g_cfg.pNone;
	if (r < g_cfg.p1) return 1;
	return 2;
}

static bool weightedPickAffix(AffixDef& out, const std::unordered_set<int>& used, int itemType)

{
	if (g_affixPool.empty()) return false;

	int total = 0;
	for (auto& a : g_affixPool)
	{
		if (!IsAffixAllowed(itemType, a.effectIndex)) continue;

		if (used.count(a.effectIndex)) continue;
		total += a.weight;
	}
	if (total <= 0) return false;

	int r = randInt(1, total);
	int acc = 0;

	for (auto& a : g_affixPool)
	{
		if (!IsAffixAllowed(itemType, a.effectIndex)) continue;

		if (used.count(a.effectIndex)) continue;
		acc += a.weight;
		if (r <= acc) { out = a; return true; }
	}
	return false;
}

static int rollAffixValue(const AffixDef& a)
{
	if (a.maxValue <= a.minValue) return a.minValue;

	double u = rand01();
	double t = std::pow(u, g_cfg.valueBiasExp);
	double v = (double)a.minValue + ((double)(a.maxValue - a.minValue) * t);
	return (int)std::round(v);
}

static bool pickRandomDroppableItemForPlayer(int playerID, ItemRow& out)
{
	std::vector<const ItemRow*> pool;
	pool.reserve(g_allItems.size());

	const bool filterEnabled = (pMob[playerID].Mobs.g_kFilterDrop.IsEnabled != 0);

	for (auto& it : g_allItems)
	{
		if (!it.canDrop)
			continue;

		if (filterEnabled)
		{
			STRUCT_ITEM tmp{};
			tmp.Index = it.id;

			// PanelCheckFilterDrop must return TRUE when the item is ALLOWED by the player filter
			if (!pUser[playerID].PanelCheckFilterDrop(&tmp))
				continue;
		}

		pool.push_back(&it);
	}

	if (pool.empty())
		return false;

	out = *pool[randInt(0, (int)pool.size() - 1)];
	return true;
}

// =====================
// 6) AREAKEY (AGORA IMPLEMENTADO COM ControleExpAreas.txt)
// =====================
// Usa o MESMO r.area do seu ControleExpAreas.txt.
// Se bater no retângulo + range de level => retorna "Armia_01", etc.
static std::string GetAreaKeyForPlayer(int playerID)
{
	if (playerID <= 0 || playerID >= MAX_MOB) return "";

	const int px = pMob[playerID].Target.X;
	const int py = pMob[playerID].Target.Y;
	const long long level = pMob[playerID].Mobs.Player.Status.Level;

	for (const auto& r : g_expAreaRules)
	{
		if (!InRect(px, py, r.x1, r.y1, r.x2, r.y2))
			continue;

		if (!InLevelRange(level, r.levelMin, r.levelMax))
			continue;

		return r.area; // <<< ESSA STRING TEM QUE BATER COM DropSpecial_Areas.txt
	}

	return "";
}




static bool GiveDropToPlayer_GroupIfPossible(int playerID, STRUCT_ITEM& droppedItem)
{
	int fada = pMob[playerID].Mobs.Player.Equip[13].Index;

	// Fada 3915: tentar agrupar (ex: quest 4117~4121)
	if (fada == 3915)
	{
		int slotDrop = GetFirstSlot(playerID, droppedItem.Index);

		if (slotDrop != -1)
		{
			if (AgroupItemFada(playerID, &droppedItem, &pMob[playerID].Mobs.Player.Inventory[slotDrop]))
			{
				SendItem(playerID, SlotType::Inv, slotDrop, &pMob[playerID].Mobs.Player.Inventory[slotDrop]);
				return true;
			}
		}

		// não agrupou -> tenta colocar normal
		return PutItem(playerID, &droppedItem) != 0;
	}

	// Sem fada 3915: comportamento padrão
	return PutItem(playerID, &droppedItem) != 0;
}

// =====================
// 7) DROP SPECIAL + NORMAL
// =====================
static bool tryDropSpecial(int playerID, const std::string& mobName, const std::string& areaKey)
{
	std::string nmob = normalizeMobName(mobName);
	const std::vector<SpecialEntry>* candidates = nullptr;

	if (!areaKey.empty())
	{
		auto itA = g_specialByArea.find(areaKey);
		if (itA != g_specialByArea.end() && !itA->second.empty())
			candidates = &itA->second;
	}

	if (!candidates)
	{
		auto itM = g_specialByMob.find(nmob);
		if (itM != g_specialByMob.end() && !itM->second.empty())
			candidates = &itM->second;
	}

	if (!candidates)
		return false; // regra: sem area e sem mob => nada

	for (const auto& e : *candidates)
	{
		if (e.chance <= 0.0) continue;

		if (rand01() <= e.chance)
		{
			STRUCT_ITEM droppedItem = { 0 };
			droppedItem.Index = e.itemId;

			if (pMob[playerID].Mobs.g_kFilterDrop.IsEnabled)
			{
				if (!pUser[playerID].PanelCheckFilterDrop(&droppedItem))
				{
					// Não aborta a função toda; apenas tenta outro item especial
					continue;
				}
			}

			GiveDropToPlayer_GroupIfPossible(playerID, droppedItem);

			std::cout << "[DropSpecial] player=" << playerID
				<< " mob=" << nmob
				<< " area=" << areaKey
				<< " item=" << e.itemId << "\n";

			return true;
		}
	}
	return false;
}

static bool tryDropNormal_WithPity(int playerID)
{
	auto& st = g_pityByPlayer[playerID];

	// ===== Bonus de fada e DropBonus (aumenta chance) =====
	int fada = pMob[playerID].Mobs.Player.Equip[13].Index;

	double bonusPct = 0.0;

	if (fada == 3901 || fada == 3904 || fada == 3905 || fada == 3907 || fada == 3908 || fada == 3914)
		bonusPct += 32.0;
	else if (fada == 3915)
		bonusPct += 40.0;
	else if (fada == 3902)
		bonusPct += 16.0;

	// DropBonus do player (0..99)
	if (pMob[playerID].DropBonus > 0 && pMob[playerID].DropBonus < 100)
		bonusPct += (double)pMob[playerID].DropBonus;

	// Aplicar no multiplicador de chance
	double chanceMult = 1.0 + (bonusPct / 100.0);
	// ================================================


	double chance = (g_cfg.baseChance + (st.noDropKills * g_cfg.pityAdd)) * chanceMult;

	if (chance > g_cfg.maxChance) chance = g_cfg.maxChance;

	if (rand01() > chance)
	{
		st.noDropKills++;
		return false;
	}


	ItemRow item;
	if (!pickRandomDroppableItemForPlayer(playerID, item)) return false;

	STRUCT_ITEM droppedItem = { 0 };
	droppedItem.Index = item.id;

	for (int i = 0; i < 3; i++)
	{
		droppedItem.Effect[i].Index = 0;
		droppedItem.Effect[i].Value = 0;
	}

	int affCount = rollAffixCount();
	std::unordered_set<int> used;

	for (int i = 0; i < affCount && i < 3; i++)
	{
		AffixDef a;
		if (!weightedPickAffix(a, used, item.itemType)) break;

		used.insert(a.effectIndex);

		droppedItem.Effect[i].Index = a.effectIndex;
		droppedItem.Effect[i].Value = rollAffixValue(a);
	}
	// ===== Filtro do painel =====
	if (pMob[playerID].Mobs.g_kFilterDrop.IsEnabled)
	{
		if (!pUser[playerID].PanelCheckFilterDrop(&droppedItem))
		{
			// blocked by filter: do not reset pity
			st.noDropKills++;
			return false;
		}
	}
	// ============================

	GiveDropToPlayer_GroupIfPossible(playerID, droppedItem);


	std::cout << "[DropNormal] player=" << playerID
		<< " item=" << item.id
		<< " affCount=" << affCount
		<< "\n";

	st.noDropKills = 0;
	return true;
}

// =====================
// 8) FUNÇÃO PRA CHAMAR
// =====================
void HandleMobDrop_New(int playerID, const std::string& mobName)
{
	ReloadDropFiles_IfNeeded();

	// 1) valida area+level via ControleExpAreas (g_expAreaRules)
	std::string areaKey = GetAreaKeyForPlayer(playerID);

	// Se você quer que SEM área válida não exista drop nenhum (nem normal nem special)
	if (areaKey.empty())
		return;

	// 2) tenta special (se existir regra) — MAS não dá return aqui
	const bool hasSpecial = HasSpecialRule(mobName, areaKey);
	if (hasSpecial)
		tryDropSpecial(playerID, mobName, areaKey);

	// 3) tenta normal (mesmo se special dropou: pode sair os 2)
	// Normal já aplica: bonus de fada + DropBonus + filtro painel (código 9)
	tryDropNormal_WithPity(playerID);
}




#pragma endregion


//// Função para carregar dados de drop de mobs
//std::vector<MobDropData> loadMobDropData(const std::string& filename) {
//	std::vector<MobDropData> mobDrops;
//	std::ifstream file(filename);
//
//	if (!file.is_open()) {
//		return mobDrops;
//	}
//
//	std::string line;
//	while (std::getline(file, line)) {
//		if (line.empty())
//			continue;
//
//		if (line.find("MobName:") == 0) {
//			MobDropData mobDrop;
//			mobDrop.mobName = line.substr(strlen("MobName:"));
//
//			while (std::getline(file, line)) {
//				if (line == "END")
//					break;
//				if (line.empty())
//					continue;
//
//				if (line.find("MaxDrops:") == 0) {
//					mobDrop.maxDrops = std::stoi(line.substr(strlen("MaxDrops:")));
//					continue;
//				}
//
//				if (line.find("GoldDrop:") == 0) {
//					mobDrop.goldDrop = std::stoi(line.substr(strlen("GoldDrop:")));
//					continue;
//				}
//
//				ItemData itemData;
//				std::istringstream iss(line);
//				iss >> itemData.requiredKills >> itemData.index >> itemData.effectIndex >> itemData.effectValue;
//				mobDrop.dropItems.push_back(itemData);
//			}
//			mobDrops.push_back(mobDrop);
//		}
//	}
//
//	file.close();
//	return mobDrops;
//}



std::vector<MobDropData> loadMobDropData(const std::string& filename) {
	/*/std::vector<MobDropData> mobDrops;
	std::ifstream file(filename);

	if (!file.is_open()) {
		//std::cout << "Erro: Não foi possível abrir o arquivo: " << filename << std::endl;
		return mobDrops;
	}
	//std::cout << "Arquivo aberto com sucesso: " << filename << std::endl;

	std::string line;
	while (std::getline(file, line)) {
		if (line.empty()) {
			//std::cout << "Linha vazia encontrada, pulando..." << std::endl;
			continue;
		}

		if (line.find("MobName:") == 0) {
			MobDropData mobDrop;
			mobDrop.mobName = line.substr(strlen("MobName:"));
			std::cout << "MobName encontrado: " << mobDrop.mobName << std::endl;

			while (std::getline(file, line)) {
				if (line == "END") {
					std::cout << "Fim do bloco de drops para: " << mobDrop.mobName << std::endl;
					break;
				}
				if (line.empty()) {
					std::cout << "Linha vazia encontrada dentro do bloco de drops, pulando..." << std::endl;
					continue;
				}

				if (line.find("MaxDrops:") == 0) {
					mobDrop.maxDrops = std::stoi(line.substr(strlen("MaxDrops:")));
					std::cout << "MaxDrops definido para: " << mobDrop.maxDrops << std::endl;
					continue;
				}

				if (line.find("GoldDrop:") == 0) {
					mobDrop.goldDrop = std::stoi(line.substr(strlen("GoldDrop:")));
					std::cout << "GoldDrop definido para: " << mobDrop.goldDrop << std::endl;
					continue;
				}

				ItemData itemData;
				std::istringstream iss(line);
				iss >> itemData.requiredKills >> itemData.index >> itemData.effectIndex >> itemData.effectValue;
				mobDrop.dropItems.push_back(itemData);
				std::cout << "Item drop adicionado: requiredKills=" << itemData.requiredKills
				<< ", index=" << itemData.index
					<< ", effectIndex=" << itemData.effectIndex
					<< ", effectValue=" << itemData.effectValue << std::endl;
			}
			mobDrops.push_back(mobDrop);
			// grava por nome exato
			// g_dropByExact[mobDrop.mobName] = mobDrops.back();

			// cria/atualiza o ponteiro normalizado (fallback)
			// std::string keyNorm = NormalizeMobName(mobDrop.mobName);
			// g_dropByNormalized[keyNorm] = &g_dropByExact[mobDrop.mobName];

		}
	}

	file.close();
	std::cout << "Leitura do arquivo concluída." << std::endl;
	return mobDrops;*/
	std::vector<MobDropData> mobDrops;
	return {};
}

/*
// Função para obter os dados de drop de um mob específico
MobDropData* getMobDropData(const std::string& mobName) {
	for (auto& mobDrop : mobDrops) {
		if (mobDrop.mobName == mobName)
			return &mobDrop;
	}
	return nullptr;
}

MobDropData* getMobDropData(const std::string& mobName)
{
	// 1) tenta EXATO (respeita Krill vs Krill_)
	auto itExact = g_dropByExact.find(mobName);
	if (itExact != g_dropByExact.end())
		return &itExact->second;

	// 2) tenta NORMALIZADO (fallback)
	std::string norm = NormalizeMobName(mobName);
	auto itNorm = g_dropByNormalized.find(norm);
	if (itNorm != g_dropByNormalized.end() && itNorm->second)
		return itNorm->second;

	return nullptr;
}
*/

void HandleMobDrop(int playerID, const std::string& mobName) {

	HandleMobDrop_New(playerID, mobName);

	/*
		static bool dropLoaded = false;
		if (!dropLoaded)
		{
			//mobDrops = loadMobDropData(".\\controle drop\\Controle.txt"); // seu caminho real
			dropLoaded = true;
		}

		// Verificar se o playerID está dentro dos limites válidos
		if (playerID < 0 || playerID >= 1000) {
			std::cout << "[Log] ID do jogador inválido: " << playerID << std::endl;
			return;
		}
		std::cout << "[Log] Iniciando o processo de drop para o jogador ID: " << playerID << " e o mob: " << mobName << std::endl;

		//	pMob[playerID].DropBonus = 10; para testar
		// Verificar se o mob possui dados de drop
		MobDropData* mobDrop = getMobDropData(mobName);
		if (!mobDrop) {
			std::cout << "[Log] Nenhum dado encontrado para o mob: " << mobName << std::endl;
			return;
		}

		if (mobDrop->dropItems.empty()) {
			std::cout << "[Log] O mob " << mobName << " não possui itens para dropar." << std::endl;
			return;
		}


		// Adicionar gold ao jogador, se houver
		if (mobDrop->goldDrop > 0) {
			pMob[playerID].Mobs.Player.Gold += mobDrop->goldDrop;
			std::cout << "[Log] Gold dropado para o jogador ID: " << playerID << ": " << mobDrop->goldDrop << std::endl;
			SendEtc(playerID);
			SendScore(playerID);
		}

		// Incrementar o contador de mobs mortos
		totalMobKills[playerID][mobName]++;
		int mobKillsTotal = totalMobKills[playerID][mobName];
		std::cout << "[Log] Total de kills de mob " << mobName << " pelo jogador ID " << playerID << ": " << mobKillsTotal << std::endl;

		int itemsDropped = 0;  // Contador de itens dropados
		int maxDrops = mobDrop->maxDrops;  // Máximo de itens a dropar

		// Verificar limites de drop
		if (maxDrops <= 0) {
			std::cout << "[Log] Número máximo de drops inválido para o mob " << mobName << ": " << maxDrops << std::endl;
			return;
		}

		for (const ItemData& item : mobDrop->dropItems) {
			// Criar uma chave única combinando os três valores (index, effectIndex e effectValue)
			int itemKey = item.index * 1000000 + item.effectIndex * 1000 + item.effectValue;
			std::cout << "[Log] Processando item com chave: " << itemKey << " para o mob " << mobName << std::endl;

			// Verificar se o contador já existe, se não, inicializar
			if (playerMobKills[playerID][mobName].find(itemKey) == playerMobKills[playerID][mobName].end()) {
				playerMobKills[playerID][mobName][itemKey] = 0;
				std::cout << "[Log] Processando item com chave: " << itemKey << " para o mob " << mobName << std::endl;
			}

			// Incrementar o contador de mortes para o item específico
			playerMobKills[playerID][mobName][itemKey]++;
			std::cout << "[Log] Contador de kills para o item " << item.index << " do mob " << mobName << ": " << playerMobKills[playerID][mobName][itemKey] << std::endl;

			// Criar o item para ser dropado
			STRUCT_ITEM droppedItem = { 0 };
			droppedItem.Index = item.index;
			droppedItem.Effect[0].Index = item.effectIndex;
			droppedItem.Effect[0].Value = item.effectValue;

			// Calcular o rateBase inicial (quantidade de kills necessárias)
			INT32 rateBase = item.requiredKills;
			std::cout << "[Log] Rate base inicial para o item " << item.index << ": " << rateBase << "%" << std::endl;

			// Calcular o bônus de drop baseado no item
			int bonusDrop = 0;
			for (int i = 0; i < 3; i++) {
				if (droppedItem.Index == EF_DROPBONUS) {
					bonusDrop = droppedItem.Effect[i].Value;
					break;
				}
			}

			// Aplicar o bônus do item ao rateBase
			if (bonusDrop > 0 && bonusDrop < 100) {
				rateBase -= (rateBase * bonusDrop / 100);
				std::cout << "[Log] Bônus de drop aplicado ao item " << item.index << ": " << bonusDrop << "% - Novo rateBase: " << rateBase << "%" << std::endl;
			}

			// Aplicar o bônus das fadas equipadas (reduzir rateBase)
			INT32 fada = pMob[playerID].Mobs.Player.Equip[13].Index;
			if (fada == 3901 || fada == 3904 || fada == 3905 || fada == 3907 || fada == 3908 || fada == 3914) {
				// Se o bônus da fada for 32%, reduzir a quantidade de mobs necessários (aumentando a chance de drop)
				rateBase -= (rateBase * 32 / 100); // Reduz a quantidade necessária de kills
				std::cout << "[Log] Bônus de 32% fada aplicada: Novo rateBase: " << rateBase << "%" << std::endl;
			}
			else if (fada == 3915) {
				rateBase -= (rateBase * 40 / 100); // Reduz a quantidade necessária de kills
				std::cout << "[Log] Bônus de 40% fada aplicada: Novo rateBase: " << rateBase << "%" << std::endl;
			}
			else if (fada == 3902) {
				rateBase -= (rateBase * 16 / 100); // Reduz a quantidade necessária de kills
				std::cout << "[Log] Bônus de 16% fada aplicada: Novo rateBase: " << rateBase << "%" << std::endl;
			}

			// Aplicar o bônus de DropBonus do jogador
			if (pMob[playerID].DropBonus > 0 && pMob[playerID].DropBonus < 100) {
				rateBase -= (rateBase * pMob[playerID].DropBonus / 100);
				std::cout << "[Log] Bônus de " << pMob[playerID].DropBonus << "% DropBonus aplicado :" << " Novo rateBase : " << rateBase << "%" << std::endl;
			}

			// Certificar-se de que o rateBase não seja menor que 1
			if (!rateBase)
			{
				rateBase = 1;
			}

			std::cout << "[Log] Verificando se o jogador matou mobs suficientes para dropar o item " << item.index << " com rateBase: " << rateBase << "%" << std::endl;


			// Verificar se o jogador matou mobs suficientes para dropar o item
			if (playerMobKills[playerID][mobName][itemKey] >= rateBase) {

				// Resetar o contador de kills para o item após o drop
				playerMobKills[playerID][mobName][itemKey] = 0;
				std::cout << "[Log] Contador de kills resetado para o item " << item.index << " do mob " << mobName << std::endl;

				itemsDropped++;
				if (itemsDropped > maxDrops) {

					std::cout << "[Log] O itemsDropped " << itemsDropped << " está >= maxDrops " << maxDrops << std::endl;
					continue;
				}

				// Verificar se o item pode ser dropado com base no filtro do painel do jogador
				if (pMob[playerID].Mobs.g_kFilterDrop.IsEnabled && !pUser[playerID].PanelCheckFilterDrop(&droppedItem)) {
					std::cout << "[Log] O item " << item.index << " está não filtrado e será dropado." << std::endl;
					continue;
				}

				// Verificar se o item pode ser agrupado no inventário

				if (pMob[playerID].Mobs.Player.Equip[13].Index == 3915)
				{
					bool grouped = false;


					if (droppedItem.Index)
					{
						int slotDrop = -1;

						slotDrop = GetFirstSlot(playerID, droppedItem.Index);

						if (slotDrop == -1)
						{
							if (PutItem(playerID, &droppedItem))
							{
								std::cout << "[Log] Item dropado e nao agrupado do jogador ID: " << playerID << std::endl;
								continue;
							}
							else
							{
								std::cout << "[Log] Item não dropado por falta de espaço do jogador ID: " << playerID << std::endl;
								continue;

							}
						}
						else
						{
							if (AgroupItemFada(playerID, &droppedItem, &pMob[playerID].Mobs.Player.Inventory[slotDrop])) {
								SendItem(playerID, SlotType::Inv, slotDrop, &pMob[playerID].Mobs.Player.Inventory[slotDrop]);
								grouped = true;
								std::cout << "[Log] Item agrupado no inventário do jogador ID: " << playerID << ", slot: " << slotDrop << std::endl;
								continue;
							}
						}
					}
					if (!grouped) {
						PutItem(playerID, &droppedItem);
						std::cout << "[Log] Item não agrupado, colocado no inventário do jogador ID: " << playerID << std::endl;
						continue;
					}
				}
				else {

					bool grouped = false;


					if (droppedItem.Index > 40)
					{
						int slotDrop = -1;

						slotDrop = GetFirstSlot(playerID, droppedItem.Index);

						if (slotDrop == -1)
						{
							if (PutItem(playerID, &droppedItem))
							{
								std::cout << "[Log] Item dropado e nao agrupado do jogador ID: " << playerID << std::endl;
								continue;
							}
							else
							{
								std::cout << "[Log] Item não dropado por falta de espaço do jogador ID: " << playerID << std::endl;
								continue;

							}
						}
						else
						{
							if (droppedItem.Index >= 4117 && droppedItem.Index <= 4121)
							{
								if (AgroupItemFada(playerID, &droppedItem, &pMob[playerID].Mobs.Player.Inventory[slotDrop])) {
									SendItem(playerID, SlotType::Inv, slotDrop, &pMob[playerID].Mobs.Player.Inventory[slotDrop]);
									grouped = true;
									std::cout << "[Log] Item agrupado no inventário do jogador ID: " << playerID << ", slot: " << slotDrop << std::endl;
									continue;
								}
							}
							else
							{
								if (PutItem(playerID, &droppedItem))
								{
									std::cout << "[Log] Item dropado e não agrupado por que não tem fada e não e item da quest : jogador ID: " << playerID << std::endl;
									continue;
								}
								else
								{
									std::cout << "[Log] Item não dropado e não agrupado por que não tem fada e não tem espaço : jogador ID: " << playerID << std::endl;
									continue;

								}
							}
						}
						if (!grouped) {
							PutItem(playerID, &droppedItem);
							std::cout << "[Log] Item não agrupado, colocado no inventário do jogador ID: " << playerID << std::endl;
							continue;
						}
					}
				}

			}



		}*/
}







#pragma endregion FIM





void LoadExpAreasFromTXT()
{
	g_expAreaRules.clear();

	const char* filePath = ".\\Controlador EXP\\ControleExpAreas.txt";
	std::ifstream file(filePath);
	if (!file.is_open())
		return;

	std::string line;
	while (std::getline(file, line))
	{
		// trim simples
		line.erase(0, line.find_first_not_of(" \t\r\n"));
		if (line.empty() || line[0] == '#')
			continue;

		ExpAreaRule r{};
		std::istringstream iss(line);

		// TSV/space friendly (se tiver espaços no nome da area, use Armia_1 etc)
		iss >> r.area >> r.x1 >> r.y1 >> r.x2 >> r.y2 >> r.levelMin >> r.levelMax >> r.fatorXP;

		if (!iss.fail())
			g_expAreaRules.push_back(r);
	}
}






void LoadBonusDesertoFromTXT()
{
	const char* filePath = ".\\Controlador EXP\\ControleExp.txt";

	std::ifstream file(filePath);

	if (file.is_open())
	{
		std::string line;
		while (std::getline(file, line)) // Lê o arquivo linha por linha
		{
			// Remove espaços extras ao redor da linha
			line.erase(0, line.find_first_not_of(" \t"));
			line.erase(line.find_last_not_of(" \t") + 1);

			// Ignora linhas vazias ou comentários
			if (line.empty() || line[0] == '#')
				continue;

			// Verifica se a linha contém a chave "Deserto Mortal"
			if (line.find("Deserto Mortal =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusMortal = bonusValue; // Atualiza o valor de BonusMortal
						//std::cout << "Bonus exp para Deserto Mortal carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto Mortal: valor inválido." << std::endl;
					}
				}
			}
			// Verifica se a linha contém a chave "Deserto Arch"
			else if (line.find("Deserto Arch =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusArch = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para Deserto Arch carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto Arch: valor inválido." << std::endl;
					}
				}
			}
			else if (line.find("Deserto Cele =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusCele = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para Deserto Cele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto Cele: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Deserto SubcCele =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusSubcele = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para Deserto  SubCele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto SubCele: valor inválido." << std::endl;
					}
				}
			}

		}
		file.close();
	}
	else
	{
		//std::cout << "Erro ao abrir o arquivo bonusmortal.txt no caminho especificado." << std::endl;
	}
}

void LoadBonusPergaFromTXT()
{
	const char* filePath = ".\\Controlador EXP\\bonusmortal.txt";

	std::ifstream file(filePath);

	if (file.is_open())
	{
		std::string line;
		while (std::getline(file, line)) // Lê o arquivo linha por linha
		{
			// Remove espaços extras ao redor da linha
			line.erase(0, line.find_first_not_of(" \t"));
			line.erase(line.find_last_not_of(" \t") + 1);

			// Ignora linhas vazias ou comentários
			if (line.empty() || line[0] == '#')
				continue;

			// Verifica se a linha contém a chave "Deserto Mortal"
			if (line.find("Agua Mortal =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusAguaMortal = bonusValue; // Atualiza o valor de BonusMortal
						//std::cout << "Bonus exp para Agua Mortal carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto Mortal: valor inválido." << std::endl;
					}
				}
			}
			// Verifica se a linha contém a chave "Deserto Arch"
			else if (line.find("Agua Arch =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusAguaArch = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para Agua Arch carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Deserto Arch: valor inválido." << std::endl;
					}
				}
			}
			else if (line.find("Agua Cele =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusAguaCelestial = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para Agua Cele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de Agua Cele: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Pesa A =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusPesadeloA = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para PESA A Cele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de PESA A Cele: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Pesa A Mortal =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusPesadeloAMortal = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para PESA A mortal carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de PESA A mortal: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Pesa A Arch =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusPesadeloAArch = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para PESA A arch carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de PESA A arch: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Pesa A Sub =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusPesadeloASUB = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para PESA A subcele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de PESA A subcele: valor inválido." << std::endl;
					}
				}
			}

			else if (line.find("Agua Sub =") == 0)
			{
				size_t pos = line.find('=');
				if (pos != std::string::npos)
				{
					std::string valueStr = line.substr(pos + 1);
					try
					{
						int bonusValue = std::stoi(valueStr); // Converte o valor para int
						sServer.BonusAguaSubcelestial = bonusValue; // Atualiza o valor de BonusArch
						//std::cout << "Bonus exp para AGUA A subcele carregado do arquivo: " << bonusValue << std::endl;
					}
					catch (const std::invalid_argument& e)
					{
						std::cerr << "Erro ao converter o valor de AGUA A subcele: valor inválido." << std::endl;
					}
				}
			}

		}
		file.close();
	}
	else
	{
		//std::cout << "Erro ao abrir o arquivo bonusmortal.txt no caminho especificado." << std::endl;
	}
}



long long GetExpApply_2(long long exp, int receiver, int attackerId, bool useBoxExp)
{
	static bool loaded = false;
	if (!loaded)
	{
		LoadExpAreasFromTXT();
		loaded = true;
	}

	if (exp == 0)
		return 0;

	long long level = pMob[receiver].Mobs.Player.Status.Level;
	eClass classMaster = pMob[receiver].Mobs.Player.GetEvolution();

	auto checkIsBlocked = [](int receiver) -> bool {
		long long level = pMob[receiver].Mobs.Player.Status.Level;
		eClass classMaster = pMob[receiver].Mobs.Player.GetEvolution();

		if (pMob[receiver].Mobs.Info.LvBlocked)
			return (classMaster >= eClass::Celestial && (level == 39 || level == 89 || level == 199 || level == 209));

		if (pMob[receiver].Mobs.Info.LvBlockedARCH)
			return (classMaster >= eClass::Arch && (level == 354 || level == 369));

		return false;
		};

	if (checkIsBlocked(attackerId))
		return 0;

	bool isBlocked = checkIsBlocked(receiver);
	if (classMaster >= eClass::Celestial && level >= MAX_LEVEL_CELESTIAL)
		return 0;

	if (classMaster >= eClass::Arch && level >= MAX_LEVEL)
		return 0;

	if (isBlocked)
		return 0;

#pragma region CONTROLE DE EXP DESERTO E AGUA N mortal

	//controle exp agua N mortal
	if ((pMob[receiver].Target.X / 128) == 8 && (pMob[receiver].Target.Y / 128) == 27)
	{
		if (classMaster == Mortal)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusAguaMortal / 50LL;
		}
	}

	///agua M para mortal
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 28)
	{
		if (classMaster == Mortal)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusAguaMortal / 50LL;
		}
	}

	//peselo A PARA MORTAL
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 1)
	{
		if (classMaster == Mortal)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusPesadeloAMortal / 100LL;
		}

	}


	// Área especial - Deserto inicial
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Mortal)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusMortal / 100LL;
		}
	}
	//Área especial - Deserto final
	/*
	else if ((pMob[receiver].Target.X / 128) == 12 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Mortal)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusMortal / 100LL;
		}
	}
	else
	{
		if (classMaster == Mortal)
		{
			if (level < 199)
				exp = 1000LL;
			else if (level < 299)
				exp = 1000LL;
			else if (level < 399)
				exp = 1000LL;
			else
				exp = 1000LL;
		}
	}
		// Armia 01 (Mortal) - fator 1.2
	if (classMaster == Mortal)
	{
		const int px = pMob[receiver].Target.X;
		const int py = pMob[receiver].Target.Y;

		if (InRect(px, py, 2185, 2156, 2376, 2064) && InLevelRange(level, 1, 30))
		{
			// fator 1.2 => +20%
			exp = (exp * 120LL) / 100LL;
		}
		if (InRect(px, py, 2185, 2156, 2376, 2064) && InLevelRange(level, 300, 400))
		{
			// fator 1.2 => +20%
			exp = 5000LL;
		}
	}
	*/

	// Armia 01 (Mortal) - fator 1.2
	if (classMaster == Mortal)
	{


		const int px = pMob[receiver].Target.X;
		const int py = pMob[receiver].Target.Y;

		for (const auto& r : g_expAreaRules)
		{
			if (!InRect(px, py, r.x1, r.y1, r.x2, r.y2))
				continue;

			if (!InLevelRange(level, r.levelMin, r.levelMax))
				continue;

			// aplica fator
			// ex: fator 1.20 => +20%
			exp = (long long)(exp * r.fatorXP);

			// geralmente: primeira regra que bater ganha (pra não empilhar)
			break;
		}

	}



	// Fora das áreas definidas

#pragma region FIM


#pragma region CONTROLE DE EXP DESERTO E AGUA N PARA ARCHS
	//AGUA N PARA ARCH
	if ((pMob[receiver].Target.X / 128) == 8 && (pMob[receiver].Target.Y / 128) == 27)
	{
		if (classMaster == Arch)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusAguaArch / 50LL;
		}
	}

	//agua M
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 28)
	{
		if (classMaster == Arch)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusAguaArch / 50LL;
		}
	}

	//pesadelo A ARCH
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 1)
	{
		if (classMaster == Arch)
		{
			long long previousExp = exp;
			exp += exp * sServer.BonusPesadeloAArch / 100LL;
		}

	}


	// DESERTO PARA ARCHS
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Arch)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusArch / 100LL;
		}
	}
	// Deserto final -	// DESERTO PARA ARCHS
	else if ((pMob[receiver].Target.X / 128) == 12 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Arch)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusArch / 100LL;
		}
	}
	// OUTROS LOCAIS
	else
	{
		if (classMaster == Arch)
		{
			if (level < 199)
				exp = 20LL;
			else if (level < 299)
				exp = 20LL;
			else if (level < 399)
				exp = 20LL;
			else
				exp = 20LL;
		}
	}

#pragma region FIM

	// AGUA A CELESTIAL
	if ((pMob[receiver].Target.X / 128) == 10 && (pMob[receiver].Target.Y / 128) == 27)
	{
		if (classMaster == Celestial)
		{
			// Verifica se o nível do jogador é maior que 181
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 181
				exp -= exp * 0.2; // Exemplo de redução de 30%, ajuste conforme necessárioa
			}
			else
			{
				// Calcula o bônus normalmente se o nível for 181 ou menor
				long long previousExp = exp;
				exp += exp * sServer.BonusAguaCelestial / 50LL;
			}
		}
	}

	//pesadelo A CELESTIAL
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 1)
	{
		if (classMaster == Celestial)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusPesadeloA / 100LL;
		}

	}


	///cele DESERTO
	else  if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Celestial)
		{
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 180
				exp -= exp * 0.75; // Exemplo de redução de 20%, ajuste conforme necessário
			}
			else

				long long previousExp = exp;
			exp -= exp * sServer.BonusCele / 150LL;
		}
	}
	// Deserto final 
	else if ((pMob[receiver].Target.X / 128) == 12 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == Celestial)
		{
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 180
				exp -= exp * 0.96; // Redução de 96%, ajuste conforme necessário
			}
			else
			{
				// Calcular a redução com base em BonusCeleFimReino de forma mais clara
				long long reduction = (exp * sServer.BonusCele) / 150LL;
				exp -= reduction;
			}
		}
	}

	// Fora das áreas definidas
	else
	{
		if (classMaster == Celestial)
		{
			if (level < 199)
				exp = 20LL;
			else if (level < 299)
				exp = 20LL;
			else if (level < 399)
				exp = 20LL;
			else
				exp = 20LL;
		}
	}

	//agua SubCelestial
	if ((pMob[receiver].Target.X / 128) == 10 && (pMob[receiver].Target.Y / 128) == 27)
	{
		if (classMaster == SubCelestial)
		{
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 180
				exp -= exp * 0.2; // Exemplo de redução de 20%, ajuste conforme necessário
			}
			else
			{
				long long previousExp = exp;
				exp += exp * sServer.BonusAguaSubcelestial / 50LL;
			}
		}
	}

	//pesadelo A SubCelestial
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 1)
	{
		if (classMaster == SubCelestial)
		{
			long long previousExp = exp;
			exp -= exp * sServer.BonusPesadeloASUB / 100LL;
		}

	}

	//deserto sub cele
	else if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == SubCelestial)
		{
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 180
				exp -= exp * 0.75; // Exemplo de redução de 20%, ajuste conforme necessário
			}
			else

				long long previousExp = exp;
			exp -= exp * sServer.BonusSubcele / 150LL;
		}
	}
	// Deserto final 
	else if ((pMob[receiver].Target.X / 128) == 12 && (pMob[receiver].Target.Y / 128) == 13)
	{
		if (classMaster == SubCelestial)
		{
			if (pMob[receiver].Mobs.Player.bStatus.Level > 180)
			{
				// Reduz a XP se o nível for maior que 180
				exp -= exp * 0.22; // Exemplo de redução de 20%, ajuste conforme necessário
			}
			else
				long long previousExp = exp;

			exp -= exp * sServer.BonusSubcele / 150LL;
		}
	}
	// Fora das áreas definidas
	else
	{
		if (classMaster == SubCelestial)
		{
			if (level < 199)
				exp = 20LL;
			else if (level < 299)
				exp = 20LL;
			else if (level < 399)
				exp = 20LL;
			else
				exp = 20LL;
		}
	}
#pragma endregion FIM







	if ((pMob[receiver].Target.X / 128) == 8 && (pMob[receiver].Target.Y / 128) == 27)
	{
		if (classMaster >= CELESTIAL)
		{
			if (level > 99)
				exp = 0;
		}
	}

	//bloqueia cele 181 + receber xp pesa
	if ((pMob[receiver].Target.X / 128) == 9 && (pMob[receiver].Target.Y / 128) == 1) {
		if (classMaster >= CELESTIAL) {
			if (level > 180) {
				exp = 0; // Bloqueia o ganho de XP se o nível for maior que 180
			}
		}
	}

	if ((pMob[receiver].Target.X / 128) == 29 && (pMob[receiver].Target.Y / 128) == 28) {
		if (classMaster == MORTAL) {

			exp = 0; // Bloqueia o ganho de XP se o nível for maior que 180
		}
	}

	////bloqueia cele 181 - receber xp agua
	//if ((pMob[receiver].Target.X / 128) == 10 && (pMob[receiver].Target.Y / 128) == 27) {
	//	if (classMaster >= CELESTIAL) {
	//		if (level < 180) {
	//			exp = 0; // Bloqueia o ganho de XP se o nível for maior que 180
	//		}
	//	}
	//}



	if (useBoxExp)
	{
		for (INT32 i = 0; i < 32; i++)
		{
			if (pMob[attackerId].Mobs.Affects[i].Index == 39) // baú de experiência
			{
				exp *= 2LL;
				break;
			}
		}
	}

	exp += GetFairyExpBonus(exp, pMob[attackerId].Mobs.Player.Equip[13].Index);

	return exp;
}


unsigned long long GetFairyExpBonus(unsigned long long exp, INT32 fadaId)
{
	if (fadaId == 3900 || fadaId == 3906 || fadaId == 3914)
		exp = (exp * 16 / 100);
	else if (fadaId == 3915)
		exp = exp * 18 / 100;
	else if (fadaId == 3902 || fadaId == 3908)
		exp = (exp * 32 / 100);
	else
		exp = 0;

	return exp;
}

INT32 GetManaSpent(INT32 skillId, INT32 saveMana, INT32 mastery)
{
	INT32 manaSpent = SkillData[skillId].Mana; // -4

	manaSpent = (((mastery >> 1) + 100) * manaSpent) / 100;
	manaSpent = ((100 - saveMana) * manaSpent) / 100;

	return manaSpent;
}

INT32 GetDoubleCritical(CMob* arg1, short* arg2, short* arg3, unsigned char* arg4)
{
	*arg4 = 0;

	if (arg3 == 0)
		return 0;

	if (*arg3 >= 1024)
		*arg3 = *arg3 & 0x800003FF;

	if (arg2 != 0 && *arg2 >= 1024)
		*arg2 = *arg2 & 0x800003FF;

	INT32 LOCAL_1 = 1;
	INT32 LOCAL_3[2] = { (((arg1->AttackSpeed >> 4) - 5) * 100), arg1->Mobs.Player.Critical };
	INT32 LOCAL_4;
	if (arg2 != 0 && arg3 != 0 && *arg3 != *arg2)
	{
		*arg2 = *arg3;
		LOCAL_4 = *arg3;

		if (LOCAL_4 < *arg2)
			LOCAL_4 += 256;

		if (LOCAL_4 < *arg2 && LOCAL_4 < *arg2 + 5)
			LOCAL_1 = 1;
	}

	INT32 LOCAL_5 = g_pHitRate[*arg3];
	for (INT32 LOCAL_6 = 0; LOCAL_6 < 2; LOCAL_6++)
	{
		INT32 LOCAL_7 = 0;
		if (LOCAL_6 == 0 && LOCAL_5 < LOCAL_3[LOCAL_6])
			LOCAL_7 = 1;

		if (LOCAL_6 == 1)
		{
			if ((Rand() % 250) < LOCAL_3[LOCAL_6])
				LOCAL_7 = 1;
		}

		*arg4 = *arg4 | (LOCAL_7 << LOCAL_6);
	}

	if (arg2 != 0)
		*arg2 = *arg2 + 1;

	*arg3 = *arg3 + 1;

	return LOCAL_1;
}
INT32 GetItemAmount(STRUCT_ITEM* item)
{
	INT32 amount = 1;

	for (INT8 i = 0; i < 3; i++)
	{
		if (item->Effect[i].Index == EF_AMOUNT)
		{
			amount = item->Effect[i].Value;
			if (amount == 0)
				amount = 1;

			break;
		}
	}

	return amount;
}

int GetUserInArea(unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2, char* first)
{ //401348
	INT32 LOCAL_1 = 0,
		LOCAL_2 = 1;

	for (; LOCAL_2 < MAX_PLAYER; LOCAL_2++)
	{
		if (pUser[LOCAL_2].Status != USER_PLAY)
			continue;

		if (pMob[LOCAL_2].Mode == 0)
			continue;

		if (pMob[LOCAL_2].Target.X < x1 || pMob[LOCAL_2].Target.X > x2 || pMob[LOCAL_2].Target.Y < y1 || pMob[LOCAL_2].Target.Y > y2)
			continue;

		if (LOCAL_1 == 0)
			strncpy_s(first, 16, pMob[LOCAL_2].Mobs.Player.Name, 12);

		LOCAL_1++;
	}

	return LOCAL_1;
}

INT32 GetInventoryAmount(int clientId, int itemId)
{
	STRUCT_ITEM* item = pMob[clientId].Mobs.Player.Inventory;

	INT32 total = 0;
	for (INT32 i = 0; i < 30; i++)
	{
		if (item[i].Index == itemId)
			total += GetItemAmount(&item[i]);
	}

	double bolsa1 = TimeRemaining(item[60].EFV1, item[60].EFV2, item[60].EFV3 + 1900);
	double bolsa2 = TimeRemaining(item[61].EFV1, item[61].EFV2, item[61].EFV3 + 1900);

	if (bolsa1 > 0.0f)
	{
		for (INT32 i = 30; i < 45; i++)
		{
			if (item[i].Index == itemId)
				total += GetItemAmount(&item[i]);
		}
	}

	if (bolsa2 > 0.0f)
	{
		for (INT32 i = 45; i < 60; i++)
		{
			if (item[i].Index == itemId)
				total += GetItemAmount(&item[i]);
		}
	}

	return total;
}

void GetGuild(int clientId)
{
	STRUCT_ITEM* LOCAL_1 = &pMob[clientId].Mobs.Player.Equip[12];

	/*	if(pMob[clientId].Mobs.MedalId == 509)
			pMob[clientId].Mobs.Player.GuildMemberType = 9;
		else if(pMob[clientId].Mobs.MedalId >= 526 && pMob[clientId].Mobs.MedalId <= 531)
			pMob[clientId].Mobs.Player.GuildMemberType = (3 + pMob[clientId].Mobs.MedalId - 526);
		else if(pMob[clientId].Mobs.MedalId == 508)
			pMob[clientId].Mobs.Player.GuildMemberType = 1;
		else
			pMob[clientId].Mobs.Player.GuildMemberType = 0;*/
}

unsigned int GetWeekNumber()
{
	time_t now;
	time(&now);

	unsigned int week = 86400;

	__int64 ret = static_cast<unsigned int>(now) / week - 3;

	return static_cast<unsigned int>(ret);
}

UINT8 DayOfWeek()
{
	// 0 = segunda .... 6 = domingo
	static const int szTable[12] = { -1, 2, 2, 5, 0, 3, 5, 1, 4, -1, 2, 4 };
	time_t rawnow = time(NULL);
	struct tm now; localtime_s(&now, &rawnow);
	int cDay = now.tm_mday;
	int cMon = now.tm_mon;
	int cYear = now.tm_year;

	return (cYear + ((cYear / 4) + szTable[cMon] + (cDay - 1))) % 7;
}

INT32 GetInHalf(INT32 clientId, INT32 mobId)
{ // 401159
	if (pMob[mobId].Target.X - HALFGRIDX > pMob[clientId].Target.X)
		return false;

	if (pMob[mobId].Target.X + HALFGRIDX < pMob[clientId].Target.X)
		return false;

	if (pMob[mobId].Target.Y - HALFGRIDY > pMob[clientId].Target.Y)
		return false;

	if (pMob[mobId].Target.Y + HALFGRIDY < pMob[clientId].Target.Y)
		return false;

	return true;
}

INT32 GetBonusSet(STRUCT_MOB* player, INT32 defense)
{
	INT32 start = -1;
	STRUCT_ITEM* item;
	if (player->Equip[0].EFV2 >= 2)
	{
		start = 3;
		item = (&player->Equip[2]);
	}
	else
	{
		start = 2;
		item = &player->Equip[1];
	}

	// O primeiro item ja n o existe, logo, n o ha porque aplicar o b nus
	if (item->Index <= 0 || item->Index >= MAX_ITEMLIST)
		return 0;

	INT32 mobType = GetEffectValueByIndex(item->Index, EF_MOBTYPE),
		_class = GetEffectValueByIndex(item->Index, EF_CLASS),
		letter = GetEffectValueByIndex(item->Index, EF_UNKNOW1);

	INT32 i;
	for (i = start; i < 6; i++)
	{
		STRUCT_ITEM* tmpItem = &player->Equip[i];
		if (tmpItem->Index <= 0 || tmpItem->Index >= 6500)
			break;

		if (mobType != GetEffectValueByIndex(tmpItem->Index, EF_MOBTYPE) ||
			_class != GetEffectValueByIndex(tmpItem->Index, EF_CLASS) ||
			letter != GetEffectValueByIndex(tmpItem->Index, EF_UNKNOW1))
			break;
	}

	if (i == 6)
		return (defense * 5 / 100);

	return 0;
}

int GetStaticItemAbility(STRUCT_ITEM* item, unsigned char Type)
{
	int value = 0;
	int idx = item->Index;

	if (idx <= 0 || idx > MAX_ITEMLIST)
		return value;

	int nPos = ItemList[idx].Pos;

	if (Type == EF_LEVEL && idx >= 2330 && idx < 2360)
		value = item->Effect[1].Index - 1;
	else if (Type == EF_LEVEL)
		value += ItemList[idx].Level;

	if (Type == EF_REQ_STR)
		value += ItemList[idx].Str;

	if (Type == EF_REQ_INT)
		value += ItemList[idx].Int;

	if (Type == EF_REQ_DEX)
		value += ItemList[idx].Dex;

	if (Type == EF_REQ_CON)
		value += ItemList[idx].Con;

	if (Type == EF_POS)
		value += ItemList[idx].Pos;

	if (Type != EF_INCUBATE)
	{
		for (int i = 0; i < 12; i++)
		{
			if (ItemList[idx].Effect[i].Index != Type)
				continue;

			int tvalue = ItemList[idx].Effect[i].Value;

			if (Type == EF_ATTSPEED && tvalue == 1)
				tvalue = 10;

			value += tvalue;
		}
	}

	if (Type == EF_RESIST1 || Type == EF_RESIST2 || Type == EF_RESIST3 || Type == EF_RESIST4)
	{
		for (int i = 0; i < 12; i++)
		{
			if (ItemList[idx].Effect[i].Index == EF_RESISTALL)
				value += ItemList[idx].Effect[i].Value;
		}

		for (int i = 0; i < 3; i++)
		{
			if (item->Effect[i].Index == EF_RESISTALL)
				value += item->Effect[i].Value;
		}
	}

	if (idx >= 2330 && idx < 2390)
	{
		if (Type == EF_MOUNTHP)
			return item->Effect[0].Value;

		else if (Type == EF_MOUNTSANC)
			return item->Effect[1].Index;

		else if (Type == EF_MOUNTLIFE)
			return item->Effect[1].Value;

		else if (Type == EF_MOUNTFEED)
			return item->Effect[2].Index;

		else if (Type == EF_MOUNTKILL)
			return item->Effect[2].Value;

		if (idx < 2362 || idx >= 2390 || item->Effect[0].Value <= 0)
			return value;

		int lv = item->Effect[1].Index;
		int cd = item->Index - 2360;

		if (Type == EF_DAMAGE)
			return (lv + 20) * mMont[cd].atkFisico / 100; //Retorna o DN da montaria no level atual

		else if (Type == EF_MAGIC)
			return (lv + 15) * mMont[cd].atkMagico / 100;

		else if (Type == EF_PARRY)
			return mMont[cd].Evasion;

		else if (Type == EF_RESIST1 || Type == EF_RESIST2 || Type == EF_RESIST3 || Type == EF_RESIST4)
			return mMont[cd].Resist;
		else
			return value;
	}

	int sanc = GetItemSanc(item);

	if (sanc == 9 && (nPos & 0xF00) != 0)
		sanc = 10;

	if (Type != EF_GRID && Type != EF_CLASS && Type != EF_POS && Type != EF_WTYPE && Type != EF_RANGE && Type != EF_LEVEL &&
		Type != EF_REQ_STR && Type != EF_REQ_INT && Type != EF_REQ_DEX && Type != EF_REQ_CON && Type != EF_INCUBATE && Type != EF_INCUDELAY)
	{
		value *= sanc + 10;
		value /= 10;
	}

	if (Type == EF_RUNSPEED)
	{
		if (value >= 3)
			value = 2;

		if (value > 0 && sanc == 9)
			value++;
	}

	if (Type == EF_HWORDGUILD || Type == EF_LWORDGUILD)
	{
		unsigned char v = value;

		value = v;
	}

	return value;
}

INT32 GetCompounderDeal(INT32 clientId)
{
	INT32 slotId = GetFirstSlot(clientId, 4529);
	if (slotId == -1)
		return 0;

	AmountMinus(&pMob[clientId].Mobs.Player.Inventory[slotId]);
	SendItem(clientId, SlotType::Inv, slotId, &pMob[clientId].Mobs.Player.Inventory[slotId]);

	INT32 value = ((Rand() % 5) + 15);
	Log(clientId, LOG_INGAME, "Utilizado o item Escritura de Composição - %d", value);
	return value;
}

INT32 getWeek(INT32 day, INT32 month, INT32 year)
{
	time_t rawnow = time(NULL);
	struct tm now;
	localtime_s(&now, &rawnow);

	char buffer[16];
	strftime(buffer, 4, "%W", &now);   // '%W' = week number of the year, eg 1/1/09 == 1

	return (atoi(buffer));
}

std::tuple<int, int> GetPriceAndImpost(STRUCT_ITEMLIST* item, int city)
{
	int itemPrice = item->Price;
	int perc_impost = g_pCityZone[city].perc_impost;
	int impost = 0;
	if (perc_impost != 0)
		impost = (itemPrice * perc_impost / 100);

	return std::make_tuple(itemPrice, impost);
}



int GetDamageByJewel(int clientId, int damage)
{
	if (clientId < MAX_PLAYER)
		return damage;

	INT32 itemId = pMob[clientId].Mobs.Player.Equip[13].Index;
	if (itemId == 786 || itemId == 1936 || itemId == 1937)
	{
		INT32 sanc = GetItemSanc(&pMob[clientId].Mobs.Player.Equip[13]); // local209
		if (sanc < 2)
			sanc = 2;

		INT32 multHP = 1;
		switch (itemId)
		{
		case 1936:
			multHP = 10;
			break;

		case 1937:
			multHP = 1000;
			break;
		}

		multHP *= sanc;
		damage /= multHP;
	}

	return damage;
}

int ReturnChance(STRUCT_ITEM* item)
{
	constexpr std::array refs{ 2, 3, 4, 5, 6, 7 , 8, 10, 12, 15 };
	if (item->EF1 == 43)
		return refs[item->EFV1];
	else if (item->EF2 == 43)
		return refs[item->EFV2];
	else if (item->EF3 == 43)
		return refs[item->EFV3];

	return 2;
}


bool FileExist(const char* Name)
{
	if (FILE* file = fopen(Name, "r"))
	{
		fclose(file);
		return true;
	}
	return false;
}


void AutoDonate(int conn)
{
	if (conn <= NULL || conn >= MAX_PLAYER)
		return;

	STRUCT_ITEM Item1, Item2;
	memset(&Item1, 0, sizeof(STRUCT_ITEM));
	memset(&Item2, 0, sizeof(STRUCT_ITEM));
	char innerMsg[100] = { 0, }, dir[256];
	unsigned int Cash = 0;
	FILE* fp;

	int len = strlen(pUser[conn].User.Username);

	if (len > 0)
	{
		// Construct the directory path
		sprintf_s(dir, "./AutoDonate/%s.txt", pUser[conn].User.Username);

		if (FileExist(dir))
		{
			fopen_s(&fp, dir, "rt");

			if (fp)
			{
				fscanf_s(fp, "%d", &Cash);
				fclose(fp);
				remove(dir);

				pUser[conn].User.Cash += Cash;

				char tmg[256];
				sprintf_s(tmg, sizeof(tmg), "Foram creditados [%d.000] de Cash. [Total: %d.000].", Cash, pUser[conn].User.Cash);
				SendClientMessage(conn, tmg);
				SendScore(conn);
				SendEtc(conn);
				SaveUser(conn, 0);

				sprintf_s(tmg, sizeof(tmg), "Foram creditados [%d] de Cash. [Total: %d].", Cash, pUser[conn].User.Cash);
				SendClientMessage(conn, tmg);
				return;
			}
			else
			{
				SendClientMessage(conn, "Um erro ocorreu durante a ativação, contate a administração.");
				return;
			}
		}
	}
	else
	{
		/*printf("\n\n conta nulla - mac:%s", pUser[conn].AccountInfo.MacAddress);*/
		return;
	}
}

int FileExist1(const char* filename)
{
	FILE* file = fopen(filename, "r");
	if (file)
	{
		fclose(file);
		return 1;
	}
	return 0;
}











int GetMaxAmountItem(const STRUCT_ITEM* item)
{

	switch (item->Index)
	{
	case 475:
	case 476:
	case 480:
	case 482:
	case 483:
	case 484:

	case 412:
	case 413:
	case 3200:
	case 3201:
	case 3202:
	case 3203:
	case 3204:
	case 3314:
	case 3205:
	case 3206:
	case 3207:
	case 3208:
	case 3214:
	case 3209:
	case 2390:
	case 2391:
	case 2392:
	case 2393:
	case 2394:
	case 2395:
	case 2396:
	case 2397:
	case 2398:
	case 2399:
	case 2400:
	case 2401:
	case 2402:
	case 2403:
	case 2404:
	case 2405:
	case 2406:
	case 2407:
	case 2408:
	case 2409:
	case 3027:
	case 3028:
	case 3029:
	case 3030:
	case 2410:
	case 2411:
	case 2412:
	case 2413:
	case 4117:
	case 4118:
	case 4119:
	case 4120:
	case 4121:
	case 2414:
	case 2415:
	case 2416:
	case 2417:
	case 2418:
	case 2419:
	case 415:
	case 419:
	case 420:
	case 4599:
	case 4601:
	case 4603:
	case 4547:
	case 4528:
	case 1739:
	case 4641:
	case 4719:
		return 255;

	case 4140:
	case 4548:
	case 4549:
	case 4016:
	case 4017:
	case 4018:
	case 4019:
	case 2441:
	case 2442:
	case 2443:
	case 2444:
	case 3140:
	case 4132:
	case 4133:
	case 3288:
	case 3289:
	case 3290:
	case 4134:
	case 4135:
	case 4136:
	case 4137:
	case 4026:
	case 4027:
	case 4028:
	case 4029:
	case 4010:
	case 4011:
	case 1774:
	case 4020:
	case 777:
	case 3173:
	case 3182:
	case 3252:
	case 3253:
	case 5110:
	case 5111:
	case 5112:
	case 5113:
	case 5114:
	case 5115:
	case 5116:
	case 5117:
	case 5118:
	case 5119:
	case 5120:
	case 5121:
	case 5122:
	case 5123:
	case 5124:
	case 5125:
	case 5126:
	case 5127:
	case 600:
	case 5128:
	case 5129:
	case 5130:
	case 5131:
	case 5132:
	case 5133:
		return 255;

		//este item so vai agrupar se estiver de fada
	case 489:


		return 255;
	}

	return 0;
}



int GetMaxAmountItem1(const STRUCT_ITEM* item)
{

	switch (item->Index)
	{

		//este item so vai agrupar se estiver de fada

	case 475:
	case 476:
	case 480:
	case 482:
	case 483:
	case 484:

	case 4019:
	case 4020:
	case 4021:
	case 2400:
	case 2399:
	case 2404:
	case 3314:
	case 4140:

	case 3250:
	case 413:
	case 412:
	case 4134:
	case 3182:
	case 4133:
	case 4132:
	case 3027:
	case 3028:
	case 3029:
	case 3030:
	case 1774:
	case 2441:
	case 2442:
	case 2443:
	case 2444:
	case 3140:
	case 4026:
	case 4027:
	case 4028:
	case 4029:
	case 4010:
	case 4011:
	case 2300:
	case 2405:
	case 2406:
	case 2407:
	case 2408:
	case 2409:
	case 2410:
	case 2411:
	case 2412:
	case 2413:
	case 2414:
	case 2415:
	case 2416:
	case 2417:
	case 2418:
	case 2419:
	case 3288:
	case 3289:
	case 3290:
	case 600:



		return 255;
	}



	return 0;
}

bool IsWarTime()
{
	return (sServer.TowerWar.Status || sServer.WeekMode == 3 || sServer.ForceWeekDay == 3 || sServer.CastleState != 0);

}

int GetSpiritHPMPBonus(int sanc)
{
	if (sanc == 0)
		sanc = 1;

	if (sanc > 9)
		sanc = 9;

	return 10 * sanc;
}



bool SaveBlackList()
{
	std::string File = "BlackList.txt";

	// Abra o arquivo no modo de saída (std::ios::out | std::ios::trunc para sobrescrever o arquivo)
	std::ofstream file(File, std::ios::out | std::ios::trunc);

	if (!file.is_open())
	{
		return false;
	}


	std::vector<std::string> lines = std::vector<std::string>();

	for (auto& p : h_kBan)
	{
		lines.push_back(std::format("{},{}", p.MacAddress, p.Tipo));
	}

	for (const auto& i : lines)
	{
		file << i << std::endl;
	}

	file.close();

	return true;
}

bool ReadBanList()
{
	std::string File = "BlackList.txt";

	std::fstream infile(File);

	if (!infile.is_open())
		return false;

	std::string line;

	while (std::getline(infile, line))
	{
		line = Split(line, ',', '.', ' ');
		std::stringstream   linestream(line);

		std::string  MacAddress;
		int Tipo;


		linestream >> MacAddress >> Tipo;

		STC_BAN Ban{};

		strcpy(Ban.MacAddress, MacAddress.c_str());
		Ban.Tipo = Tipo;


		h_kBan.push_back(Ban);
	}

	infile.close();

	return true;
}


int GetSpiritRessBonus(int sanc)
{
	if (sanc == 0)
		sanc = 1;

	if (sanc > 9)
		sanc = 9;

	int total = 10 * sanc;
	if (total > 60)
		total = 60;

	return total;
}

bool IsCostume(const STRUCT_ITEM* item)
{
	return (item->Index >= 4210 && item->Index <= 4229) || (item->Index >= 4230 && item->Index <= 4247) || (item->Index >= 4301 && item->Index <= 4411);
}

std::vector<CUser*> GetSameMACUsers(const CUser& thisUser, std::function<bool(CUser& user)> function)
{
	std::vector<CUser*> users;
	for (auto& user : pUser)
	{
		if (&thisUser == &user || user.Status != USER_PLAY || memcmp(user.MacAddress, thisUser.MacAddress, 8) != 0 || (function != nullptr && !function(user)))
			continue;

		users.push_back(&user);
	}

	return users;
}

eValley GetValleyWithMinimum()
{
	std::array<int, 2> total{ 0, 0 };

	for (const auto& user : pUser)
	{
		if (user.Status != USER_PLAY)
			continue;

		auto& mob = pMob[user.clientId];
		if (mob.Target.X >= 2176 && mob.Target.X <= 2304 && mob.Target.Y >= 3585 && mob.Target.Y <= 3711)
			total[0]++;
		else if (mob.Target.X >= 2176 && mob.Target.X <= 2304 && mob.Target.Y >= 3712 && mob.Target.Y <= 3839)
			total[1]++;
	}

	return total[0] > total[1] ? eValley::First : eValley::Second;
}

std::string GetEvolutionName(eClass evolution)
{
	constexpr std::array evolutionName = { "Unknown", "M", "Arch", "Celestial", "Subcelestial" };

	if (evolution > eClass::SubCelestial || evolution < eClass::Mortal)
		return evolutionName[0];

	return evolutionName[evolution];
}
