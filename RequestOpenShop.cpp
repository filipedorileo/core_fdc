#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"

void SendMarketHonror(int clientId)
{
	if (clientId <= 0 || clientId >= MAX_PLAYER)
		return;

	if (pUser[clientId].Status != USER_PLAY)
		return;

	typedef struct
	{
		PacketHeader Header;
		int Unknow;
		STRUCT_ITEM Item[27];
		int Taxes;
	}p17CF;

	p17CF packet;
	packet.Header.ClientId = 0x7530;
	packet.Header.PacketId = 0x17CF;
	packet.Header.Size = sizeof p17CF;

	for (INT32 i = 1000; i < MAX_MOB; i++)
	{ 
		STRUCT_MOB* spw = &pMob[i].Mobs.Player;
		int merch = spw->bStatus.Merchant.Merchant;

		INT32 cityZone = GetVillage(pMob[i].Target.X, pMob[i].Target.Y);

		if (cityZone == 5)
			cityZone = 4;

		if (merch != 1 && merch != 3 && merch != 19)
			continue;

		if (!strcmp(pMob[i].Mobs.Player.Name, "Honra"))
		{ 
			packet.Taxes = g_pCityZone[cityZone].perc_impost;
			packet.Unknow = i;

			for (int i = 0; i < 27; i++)
				memcpy(&packet.Item[i], &spw->Inventory[(i % 9) + ((i / 9) * 27)], sizeof STRUCT_ITEM);

			packet.Taxes = 0;
			break;
		} 
	}
	pUser[clientId].AddMessage((BYTE*)&packet, sizeof p17CF);
}
bool CUser::RequestOpenShop(PacketHeader *Header)
{
	p27B *p = (p27B*)Header;
	 

	if (!strcmp(p->FindName, "Honra"))
	{
		pMob[clientId].MarketHonra = true;
		SendSignalParm(clientId, clientId, 0xAAF1, (int)pMob[clientId].MarketHonra);
		SendMarketHonror(p->Header.ClientId);
		return true;
	}


	if(p->npcID < 1000 || p->npcID >= MAX_MOB)
		return false;

	STRUCT_MOB *spw = &pMob[p->npcID].Mobs.Player;
	int merch = spw->bStatus.Merchant.Merchant;
	if(merch != 1 && merch != 3 && merch != 19)
		return false;

	if (pMob[p->npcID].GenerateID == 384 || pMob[p->npcID].GenerateID == 385)
	{
		p17E packet{};
		packet.Header.PacketId = 0x17E;
		for (size_t i = 0; i < sServer.RvR.Items.size(); ++i)
		{
			memcpy(&packet.Item[i], &sServer.RvR.Items[i].Item, sizeof STRUCT_ITEM);
			packet.Price[i] = sServer.RvR.Items[i].Price;
		}

		AddMessage(reinterpret_cast<BYTE*>(&packet), sizeof packet);
		return true;
	}

	p17C packet;
	packet.Header.ClientId = 0x7530;
	packet.Header.PacketId = 0x17C;
	packet.Header.Size = sizeof p17C;

	INT32 cityZone = GetVillage(pMob[p->npcID].Target.X, pMob[p->npcID].Target.Y);
	if(cityZone == 5)
		cityZone = 4;

	packet.Taxes = g_pCityZone[cityZone].perc_impost;
	packet.Unknow = merch;

	for(int i = 0;i<27;i++)
		memcpy(&packet.Item[i], &spw->Inventory[(i % 9) + ((i / 9) * 27)], sizeof STRUCT_ITEM);

	if(pMob[p->npcID].Mobs.Player.bStatus.INT == 4001)
		packet.Taxes = 0;
	else
		packet.Taxes = g_pCityZone[cityZone].perc_impost;

	AddMessage((BYTE*)&packet, sizeof p17C);
	return true;
}