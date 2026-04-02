#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include "Water.h"

CWaterScroll WaterScroll;


void CWaterScroll::Process()
{
	static const int waterId[3] = { 3174, 778, 3183 };

	for (int i = 0; i < 3; i++)
	{
		stWater* water = sServer.pWater[i];
		for (int x = 0; x < 9; x++)
		{
			int timer = water[x].Time;
			if (timer == -1)
				continue;

			int initial = PERGA_A;
			if (i == 0)
				initial = PERGA_N;
			else if (i == 1)
				initial = PERGA_M;

			// O tempo da água acabou
			if (timer <= 0 && water[x].Mode != 2)
			{
				for (int t = 1000; t < 30000; t++)
				{
					if (pMob[t].Target.X >= waterMaxMin[i][x][0] && pMob[t].Target.X <= waterMaxMin[i][x][2] && pMob[t].Target.Y >= waterMaxMin[i][x][1] && pMob[t].Target.Y <= waterMaxMin[i][x][3])
						MobKilled(t, t, 0, 0);
				}

				// Reseta a área e teleporta todos para fora da Zona Elemental da água...
				ClearAreaTeleport(waterMaxMin[i][x][0], waterMaxMin[i][x][1], waterMaxMin[i][x][2], waterMaxMin[i][x][3], 1965, 1770, "Pergaminho Da Água");

				int leader = water[x].Leader;

				if (x != 8 && leader != 0 && leader > 0 && leader < MAX_PLAYER && pUser[leader].Status == USER_PLAY)
				{
					//int slotId = pUser[leader]->GetFirstSlot(0);
					//if (slotId != -1)
					//{
					//	memset(&pMob[leader]->Mobs.Player.Inventory[slotId], 0, sizeof st_Item);

					//	pMob[leader]->Mobs.Player.Inventory[slotId].Index = waterId[i] + x;
					//	pUser[leader]->SendItem(SlotType::Inv, slotId, &pMob[leader]->Mobs.Player.Inventory[slotId]);
					//}

					if (leader && leader < 1000)
					{
					//	pUser[leader].OnMacro.onQuest = false;
					}
				}

				if (x == 8)
				{
					mGener.pList[initial + 8].MobCount = 0;
					mGener.pList[initial + 9].MobCount = 0;
					mGener.pList[initial + 10].MobCount = 0;
					mGener.pList[initial + 11].MobCount = 0;
				}
				else
					mGener.pList[initial + x].MobCount = 0;

				water[x].Time = -1;
				water[x].Mode = 0;



				continue;
			}

			if (timer <= 0 && water[x].Mode == 2)
			{
				// Reseta a área e teleporta todos para fora da Zona Elemental da água...
				ClearAreaTeleport(waterMaxMin[i][x][0], waterMaxMin[i][x][1], waterMaxMin[i][x][2], waterMaxMin[i][x][3], 1965, 1770, "Pergaminho da Água");
				int lastLeader = water[x].Leader;

				if (lastLeader && lastLeader < 1000)
				{
					//pUser[lastLeader].OnMacro.onQuest = false;
				}

				water[x].Mode = 0;
				water[x].Leader = 0;
				water[x].Time = -1;


			}

			// Checa agora se o matou todos os mobs
			int mobCount = mGener.pList[initial + x].MobCount;
			if (x == 8)
				mobCount = mGener.pList[initial + 8].MobCount + mGener.pList[initial + 9].MobCount + mGener.pList[initial + 10].MobCount + mGener.pList[initial + 11].MobCount;

			if (mobCount <= 1 && water[x].Mode == 1)
			{
				water[x].Mode = 2;
				water[x].Time = 15;
				timer = 18;

				int leader = water[x].Leader;
				if (leader > 0 && leader < MAX_PLAYER && pUser[leader].Status == 22)
				{
					for (int p = 0; p < 12; p++)
					{
						int party = pMob[leader].PartyList[p];
						if (party <= 0 || party >= MAX_PLAYER)
							continue;

						SendSignalParm(party, SERVER_SIDE, 0x3A1, 15);
					}

					int slotId = GetFirstSlot(leader, 0);
					if (slotId != -1 && x != 8)
					{
						memset(&pMob[leader].Mobs.Player.Inventory[slotId], 0, sizeof STRUCT_ITEM);

						pMob[leader].Mobs.Player.Inventory[slotId].Index = waterId[i] + x;
						SendItem(leader, SlotType::Inv, slotId, &pMob[leader].Mobs.Player.Inventory[slotId]);

					}

					SendSignalParm(leader, SERVER_SIDE, 0x3A1, 15);

					/*pUser[leader].OnMacro.onQuest = false;
					pUser[leader].WaterProcess(4);*/
				}
			}
			else
			{
				int leader = water[x].Leader;
				if (leader > 0 && leader < MAX_PLAYER && pUser[leader].Status == 22)
				{
					for (int p = 0; p < 12; p++)
					{
						int party = pMob[leader].PartyList[p];
						if (party <= 0 || party >= MAX_PLAYER)
							continue;

						SendSignalParm(party, SERVER_SIDE, 0x3B0, mobCount);
					}

					if (pUser[leader].Status == 22)
						SendSignalParm(leader, SERVER_SIDE, 0x3B0, mobCount);
					else
						water[x].Leader = 0;
				}
			}

			if (water[x].Time != -1)
				water[x].Time = timer - 3;
		}
	}
}

void CWaterScroll::MacroDagua(int clientId, int sala, int once)
{
	return;

	struct MSG_0x755
	{
		PacketHeader Header;

		int Parm;
		int PosX;
		int PosY;
		int Once;
	};

	MSG_0x755 Water{};

	Water.Header.PacketId = 0x755;
	Water.Header.ClientId = clientId;
	Water.Header.Size = sizeof(MSG_0x755);

	Water.Parm = sala;
	Water.PosX = pMob[clientId].Target.X;
	Water.PosY = pMob[clientId].Target.Y;
	Water.Once = once;

	pUser[clientId].AddMessage((BYTE*)&Water, Water.Header.Size);
}


bool CWaterScroll::Use_Item(int clientId, int _volatile, int SrcSlot, STRUCT_ITEM* srcItem, bool macro)
{
	if ((_volatile >= 21 && _volatile <= 30) || (_volatile >= 131 && _volatile <= 140) || (_volatile >= 161 && _volatile <= 170))
	{

		char tmp[1024];

		INT32 minus = 3182;
		INT32 type = 2;
		if (_volatile >= 21 && _volatile <= 30)
		{
			minus = 777;
			type = 1;

		}
		else if (_volatile >= 131 && _volatile <= 140)
		{
			minus = 3173;
			type = 0;
		}//esqueci de tirar kk
		
		
		
		if (_volatile == 21)
			pMob[clientId].WaterCount[0]++; //M
		if (_volatile == 131)
			pMob[clientId].WaterCount[1]++; //N
		if (_volatile == 161)
			pMob[clientId].WaterCount[2]++; //A
			
			
			int Index = srcItem->Index - minus;

		if (sServer.pWater[type][Index].Time != -1)
		{
			if (!macro)
			{
				sprintf_s(tmp, "Sala ocupada por %s e seu grupo. Tempo restante: %d seg.", pMob[sServer.pWater[type][Index].Leader].Mobs.Player.Name, sServer.pWater[type][Index].Time);
				SendClientMessage(clientId, tmp);
			}
			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
			return true;
		}

		if (pMob[clientId].Leader != 0 && pMob[clientId].Leader != -1)
		{
			if (!macro)
				SendClientMessage(clientId, "Apenas o líder do grupo pode utilizar!");

			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
			return TRUE;
		}


		if (type == 0 && pMob[clientId].Mobs.Player.Equip[0].EFV2 > ARCH)
		{
			if (!macro)
			SendClientMessage(clientId, "Somente personagem MORTAL/ARCH pode entrar nesta Quest.");

			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
			return TRUE;
		}

		if (type == 0 && pMob[clientId].Mobs.Player.Equip[0].EFV2 == ARCH && pMob[clientId].Mobs.Player.Status.Level > 350)
		{
			SendClientMessage(clientId, "Nível não permitido para Arch.");

			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
			return TRUE;
		}

		//if (user->User.Water.Total >= pServer.MaxWaterEntrance)
		//{
		//	user->SendClientMessage("Você atingiu o limite de entradas diária!");

		//	user->SendItem(SlotType::Inv, SrcSlot, srcItem);
		//	return TRUE;
		//}

		INT32 t = 0;
		for (; t < 9; t++)
		{
			if (pMob[clientId].Target.X >= waterMaxMin[type][t][0] && pMob[clientId].Target.X <= waterMaxMin[type][t][2] && pMob[clientId].Target.Y >= waterMaxMin[type][t][1] && pMob[clientId].Target.Y <= waterMaxMin[type][t][3])
				break;
		}

		INT32 initial = PERGA_A;
		if (_volatile >= 21 && _volatile <= 30)
			initial = PERGA_M;
		else if (_volatile >= 131 && _volatile <= 140)
			initial = PERGA_N;

		if (macro || (pMob[clientId].Target.X > 1961 && pMob[clientId].Target.X < 1970 && pMob[clientId].Target.Y > 1770 && pMob[clientId].Target.Y < 1778) || (t != 9 && sServer.pWater[type][t].Mode == 2))
		{
			if (t == Index)
			{
				SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
				return true;
			}

			if (t != 9 && sServer.pWater[type][t].Mode == 2)
			{
				for (INT32 u = 1000; u < 30000; u++)
				{
					if (pMob[u].Target.X >= waterMaxMin[type][t][0] && pMob[u].Target.X <= waterMaxMin[type][t][2] && pMob[u].Target.Y >= waterMaxMin[type][t][1] && pMob[u].Target.Y <= waterMaxMin[type][t][3])
					{
						if (pMob[t].Summoner == 0)
							MobKilled(u, u, 0, 0);
					}
				}

				if (t == 8)
				{
					mGener.pList[initial + 8].MobCount = 0;
					mGener.pList[initial + 9].MobCount = 0;
					mGener.pList[initial + 10].MobCount = 0;
					mGener.pList[initial + 11].MobCount = 0;
				}
				else
					mGener.pList[initial + t].MobCount = 0;

				sServer.pWater[type][t].Time = -1;
				sServer.pWater[type][t].Mode = 0;
			}

			sServer.pWater[type][Index].Time = 120;

			int Generated = initial + Index;

			if (Index == 8)
			{
				int chance = Rand() % 100;
				if (chance >= 75)
					Generated = initial + 8;
				else if (chance >= 50)
					Generated = initial + 9;
				else if (chance >= 25)
					Generated = initial + 10;
				else
					Generated = initial + 11;
			}

			for (int i = 1000; i < 30000; i++)
			{
				if (pMob[i].GenerateID == Generated)
					MobKilled(i,i, 0, 0);
			}

			GenerateMob(Generated, 0, 0);

			Teleportar(clientId, waterPlace[type][Index][0], waterPlace[type][Index][1]);
			SendSignalParm(clientId,0x7530, 0x3A1, 120);
			SendSignalParm(clientId, clientId,  0x3B0, Generated);

			//Log(clientId, LOG_INGAME, "Água %d - Grupo teleportado para a área. Entradas restantes: %d", srcItem->Index, pServer.MaxWaterEntrance - User.Water.Total);

			for (INT32 i = 0; i < 12; i++)
			{
				INT32 mobId = pMob[clientId].PartyList[i];

				if (mobId <= 0 || mobId >= MAX_PLAYER)
					continue;


				if (pUser[mobId].Status != 22)
					continue;

				if (type == 0 && pMob[clientId].Mobs.Player.Equip[0].EFV2 > ARCH)
					continue;

				if (type == 0 && pMob[clientId].Mobs.Player.Equip[0].EFV2 == ARCH && pMob[clientId].Mobs.Player.Status.Level > 350)
					continue;

				Teleportar(mobId, waterPlace[type][Index][0], waterPlace[type][Index][1]);


				SendSignalParm(mobId, mobId, 0x3B0, Generated);
				SendSignalParm(mobId, 0x7530, 0x3A1, 120);

				//Users[mobId].User.Water.Total++;
			}

			sServer.pWater[type][Index].Leader = clientId;
			sServer.pWater[type][Index].Mode = 1;
			sServer.pWater[type][Index].Time = 120;


			/*if (pMob[clientId].Mobs.Player.Equip[13].Index == 3910)
			{
				pUser[clientId].OnMacro.enable(type);
				pUser[clientId].OnMacro.onQuest = true;
			}
			else
			{
				pUser[clientId].OnMacro.disable();
				pUser[clientId].OnMacro.onQuest = false;
			}*/

			//User.Water.Total++;

			AmountMinus(srcItem);

			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
		}
		else
		{
			SendClientMessage(clientId, "Use na Zona Elemental da Água!");

			SendItem(clientId, SlotType::Inv, SrcSlot, srcItem);
			return true;
		}
	}

	return false;
}

void CWaterScroll::KilledAt(int clientId, int targetId, int generateIndex)
{

}
