#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"

/*Funções Sistema leilao*/ 
std::vector<LeilaoStoreAux>	 pAllItemsLeilao;

void LimparInfoLeilao(int clientId)
{
	if (clientId <= MOB_EMPTY || clientId >= MAX_PLAYER || pUser[clientId].Status != USER_PLAY)
		return;
	 
	memset(&pMob[clientId].AutoTrade, 0, sizeof(pMob[clientId].AutoTrade));
	RemoveMobLeilaoStore(clientId);
	pUser[clientId].delayLeilaoBusca = 0;  
	SendSignalParm(clientId, clientId, 0x3F1, 0);
	// Filho do SexyCode PRO
}

void AtualizarSaldoLeilao(int conn)
{
	if (conn <= 0 || conn >= MAX_PLAYER)
		return;

	if (pUser[conn].Status != USER_PLAY)
		return;

	if (pUser[conn].Socket.Socket == 0)
		return;


	struct	st_SaldoLeilao
	{
		PacketHeader Header;
		int Donate;
		int Gold;
		int Bis;

	};

	st_SaldoLeilao sm_ucc = {};
	// Verificar fundos de biss
	int biss = 0;
	bool bag1 = TimeRemaining(pMob[conn].Mobs.Player.Inventory[60].EFV1, pMob[conn].Mobs.Player.Inventory[60].EFV2, pMob[conn].Mobs.Player.Inventory[60].EFV3 + 1900) > 0.0f;
	bool bag2 = TimeRemaining(pMob[conn].Mobs.Player.Inventory[61].EFV1, pMob[conn].Mobs.Player.Inventory[61].EFV2, pMob[conn].Mobs.Player.Inventory[61].EFV3 + 1900) > 0.0f;

	for (int i = 0; i < 60; i++)
	{
		if (i >= 30 && !bag1 && !bag2)
			break;

		if (i >= 30 && i <= 44 && !bag1)
			continue;

		if (i >= 45 && i <= 59 && !bag2)
			continue;

		if (pMob[conn].Mobs.Player.Inventory[i].Index == 4011)
		{
			int itemAmount = GetItemAmount(&pMob[conn].Mobs.Player.Inventory[i]);
			biss += itemAmount; // Soma a quantidade ao total de biss
		}
	}

	if (biss == 0)
	{
		// Caso nenhum item 4011 seja encontrado
		biss = 0;
	}

	 
	int Donate = pUser[conn].User.Cash;
	 

	sm_ucc.Header.PacketId = 0xBF1;
	sm_ucc.Header.Size = sizeof(st_SaldoLeilao);
	sm_ucc.Header.ClientId = conn;

	sm_ucc.Donate = (int)Donate;
	sm_ucc.Gold = (int)pMob[conn].Mobs.Player.Gold;
	sm_ucc.Bis = (int)biss;

	pUser[conn].AddMessage((BYTE*)&sm_ucc, sizeof(st_SaldoLeilao));
	// Filho do SexyCode PRO
}

void RemoveMobLeilaoStore(int clientId)
{
	bool isPlayer = (clientId > 0 && clientId < 1000);

	if (!isPlayer) 
		return; 

	if (pUser[clientId].Status != USER_PLAY)
		return;

	INT32 lenName = strlen(pMob[clientId].Mobs.Player.Name);

	for (INT32 i = 1000; i < MAX_MOB; i++)
	{
		if (pMob[i].Mode == 0)
			continue;

		if (!pMob[i].AutoTrade.IsAutoTrading)
			continue;

		if (!strncmp(pMob[i].Mobs.Player.Name, pMob[clientId].Mobs.Player.Name, lenName))
		{
			memset(&pMob[i].AutoTrade, 0, sizeof(pMob[0].AutoTrade)); 
			DeleteMob(i, 3);
			break;
		}
	}
	// Filho do SexyCode PRO
}

INT32 CriarMobLojinhaLeilaoStore(int posX, int posY, int seller)
{
	INT32 LOCAL_1 = mGener.GetEmptyNPCMob();
	if (LOCAL_1 == 0)
		return -1;

	pMob[LOCAL_1] = CMob{};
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

	/*strncpy_s(pMob[LOCAL_1].Tab, "WithYourDestiny", 16);*/

	pMob[LOCAL_1].Mobs.Player.Equip[0].Index = 230;
	pMob[LOCAL_1].Mobs.Player.Equip[6].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Equip[7].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Equip[14].Index = 0;
	pMob[LOCAL_1].Mobs.Player.Status.CON = 600;

	pMob[LOCAL_1].GenerateID = -1;
	pMob[LOCAL_1].Formation = 0;
	pMob[LOCAL_1].RouteType = 0;
	pMob[LOCAL_1].Mode = 4; // Modo específico para NPC de comércio
	pMob[LOCAL_1].Segment.Progress = 0;
	pMob[LOCAL_1].Leader = 0;
	pMob[LOCAL_1].WaitSec = 10;


	pMob[LOCAL_1].GetCurrentScore(MAX_PLAYER);

	pMob[LOCAL_1].Mobs.Player.Status.curHP = pMob[LOCAL_1].Mobs.Player.Status.maxHP;
	pMob[LOCAL_1].Segment.Direction = 0;

	memset(&pMob[LOCAL_1].EnemyList, 0, 8);

	unsigned int LOCAL_5 = pMob[LOCAL_1].Segment.ListX[0];
	unsigned int LOCAL_6 = pMob[LOCAL_1].Segment.ListY[0];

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

	INT32 LOCAL_17 = pMob[LOCAL_1].Mobs.Player.Status.maxHP;
	if (LOCAL_17 != 0)
	{
		SetAffect(LOCAL_1, LOCAL_17, 30000, 200);
		SetTick(LOCAL_1, LOCAL_17, 30000, 200);
	}

	g_pMobGrid[LOCAL_6][LOCAL_5] = LOCAL_1;	 
	SendGridMob(seller);
	SendGridMob(LOCAL_1); 
	pMob[LOCAL_1].Mode = 1; // trava o mob  na posição!
	return LOCAL_1;
	// Criado pelo SexyCode PRO
}
    
void FuncaoParaRemoverQuantidades(STRUCT_ITEM* item, int qtd)
{
	int index = 0;
	int amount = 0;
	for (int i = 0; i < 3; i++)
	{
		if (item->Effect[i].Index == EF_AMOUNT)
		{
			index = i;
			amount = item->Effect[i].Value;

			break;
		}
	}

	if (amount <= 1)
		memset(item, 0, sizeof STRUCT_ITEM);
	else
	{
		if (item->Effect[index].Value == qtd)
			memset(item, 0, sizeof STRUCT_ITEM);
		else
		{
			if (item->Effect[index].Value && item->Effect[index].Value < 120)
			{
				item->Effect[index].Value = item->Effect[index].Value - qtd;
			}
		}
	}
	// Criado pelo SexyCode PRO
}

void SendLeilaoStoreInfos(int clientId, int targetItemType) {

	if (clientId <= MOB_EMPTY || clientId >= MAX_PLAYER)
		return;

	if (pUser[clientId].Status != USER_PLAY)
		return;

	MSG_LeilaoStore auctionPage;
	memset(&auctionPage, 0, sizeof(auctionPage));
	auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
	auctionPage.Header.ClientId = clientId;
	auctionPage.Header.PacketId = 0x397B;

	int itemCount = 0;
	int pageIndex = 0;

	for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; ++i) {
		// Verifica se o slot tem um item válido
		if (pMob[clientId].AutoTrade.List[i].Item.Index <= 0)
		{
			continue;
		}

		// Filtra itens por tipo, se necessário
		if (targetItemType != 0 && pMob[clientId].AutoTrade.List[i].Categoria != targetItemType)
			continue;

		// Cópia dos dados para a estrutura de envio
		memcpy(&auctionPage.List[itemCount], &pMob[clientId].AutoTrade.List[i], sizeof(LeilaoStoreAux));
		itemCount++;

		// Verifica se é necessário enviar uma nova página
		if (itemCount >= MAX_SLOT_LEILAO_AUTOTRADE) {
			auctionPage.TotalPages = ++pageIndex;
			auctionPage.CurrentPage = pageIndex;

			pUser[clientId].AddMessage((BYTE*)&auctionPage, sizeof(MSG_LeilaoStore));
			/*if (!pUser[clientId].cSock.AddMessage((char*)&auctionPage, sizeof(MSG_LeilaoStore)))
				CloseUser(clientId);*/

			memset(&auctionPage, 0, sizeof(auctionPage));
			auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
			auctionPage.Header.ClientId = clientId;
			auctionPage.Header.PacketId = 0x397B;
			itemCount = 0;
		}
	}

	// Enviar a última página, se houver itens
	if (itemCount > 0) {
		auctionPage.TotalPages = ++pageIndex;
		auctionPage.CurrentPage = pageIndex;


		pUser[clientId].AddMessage((BYTE*)&auctionPage, sizeof(MSG_LeilaoStore));
		 
	}
	// Criado pelo SexyCode PRO
}

void SendLeilaoStoreMyInfos(int clientId)
{
	if (clientId <= MOB_EMPTY || clientId >= MAX_PLAYER)
		return;

	if (pUser[clientId].Status != USER_PLAY)
		return;

	int itemCount = 0;
	MSG_LeilaoStore auctionPage;
	memset(&auctionPage, 0, sizeof(auctionPage));
	auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
	auctionPage.Header.PacketId = 0x397B;
	auctionPage.Header.ClientId = clientId;
	auctionPage.TotalPages = 1;
	auctionPage.CurrentPage = 1;


	for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
	{
		if (itemCount >= MAX_SLOT_LEILAO_AUTOTRADE)
			break;
		 
		auctionPage.List[itemCount].OwnerId = clientId;
		strncpy_s(auctionPage.List[itemCount].Name, pMob[clientId].AutoTrade.List[i].Name, sizeof(auctionPage.List[itemCount].Name) - 1);
		auctionPage.List[itemCount].TaxRate = pMob[clientId].AutoTrade.List[i].TaxRate;
		auctionPage.List[itemCount].Item = pMob[clientId].AutoTrade.List[i].Item;
		auctionPage.List[itemCount].Price = pMob[clientId].AutoTrade.List[i].Price;
		auctionPage.List[itemCount].SlotBank = pMob[clientId].AutoTrade.List[i].SlotBank;
		auctionPage.List[itemCount].Categoria = pMob[clientId].AutoTrade.List[i].Categoria;

		itemCount++;
	}

	auctionPage.Header.Size = sizeof(MSG_LeilaoStore) + itemCount * sizeof(LeilaoStoreAux);
	 

	pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size); 
	// Criado pelo SexyCode PRO
}

void SendLeilaoStoreAlvoInfos(int clientId, int Dono) {

	if (clientId <= MOB_EMPTY || clientId >= MAX_PLAYER)
		return;

	if (pUser[clientId].Status != USER_PLAY)
		return;

	int itemCount = 0;
	MSG_LeilaoStore auctionPage;
	memset(&auctionPage, 0, sizeof(auctionPage));
	auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
	auctionPage.Header.PacketId = 0x397B;
	auctionPage.Header.ClientId = clientId;
	auctionPage.TotalPages = 1;
	auctionPage.CurrentPage = 1;


	for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
	{
		if (itemCount >= MAX_SLOT_LEILAO_AUTOTRADE)
			break;

		auctionPage.List[itemCount].OwnerId = Dono;
		strncpy_s(auctionPage.List[itemCount].Name, pMob[Dono].AutoTrade.List[i].Name, sizeof(auctionPage.List[itemCount].Name) - 1);
		auctionPage.List[itemCount].TaxRate = pMob[Dono].AutoTrade.List[i].TaxRate;
		auctionPage.List[itemCount].Item = pMob[Dono].AutoTrade.List[i].Item;
		auctionPage.List[itemCount].Price = pMob[Dono].AutoTrade.List[i].Price;
		auctionPage.List[itemCount].SlotBank = pMob[Dono].AutoTrade.List[i].SlotBank;
		auctionPage.List[itemCount].Categoria = pMob[Dono].AutoTrade.List[i].Categoria;

		itemCount++;
	}

	auctionPage.Header.Size = sizeof(MSG_LeilaoStore) + itemCount * sizeof(LeilaoStoreAux);
	 
	pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size);
	 
	// Criado pelo SexyCode PRO 
}
 
void SendLeilaoStoreAllInfos(int clientId, int type, int requestedPage)
{
	if (clientId <= MOB_EMPTY || clientId >= MAX_PLAYER || pUser[clientId].Status != USER_PLAY)
		return;

	std::vector<LeilaoStoreAux> allItems;

	// Coletando os itens de todos os jogadores que estão em AutoTrade
	for (int player = 0; player < MAX_PLAYER; ++player)
	{
		if (pUser[player].Status != USER_PLAY)
			continue;


		for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
		{
			/*	
			* 
				pMob[player].AutoTrade.List[i].Item.Index = 2300 + Rand() % 9 + 1;
				pMob[player].AutoTrade.List[i].TaxRate = 1;
				pMob[player].AutoTrade.List[i].Price = 1 + Rand() % 90 + 1;
				pMob[player].AutoTrade.List[i].Categoria = Rand() % 3 + 1;
				
				
				*/ 

			if (!pMob[player].AutoTrade.IsAutoTrading)
				continue;



			if (pMob[player].AutoTrade.List[i].Item.Index == 0)
				continue;

			if (type != 0 && type != pMob[player].AutoTrade.List[i].Categoria)
				continue;

			if (pMob[player].AutoTrade.List[i].OwnerId == clientId && pMob[clientId].AutoTrade.HideMyAutotrade)
				continue;

			LeilaoStoreAux itemInfo;
			itemInfo.OwnerId = player;

			// Copia as informações do item sem alterar sua posição original
			strncpy_s(itemInfo.Name, pMob[player].AutoTrade.List[i].Name, sizeof(itemInfo.Name) - 1);
			itemInfo.TaxRate = pMob[player].AutoTrade.List[i].TaxRate;
			itemInfo.Item = pMob[player].AutoTrade.List[i].Item;
			itemInfo.Price = pMob[player].AutoTrade.List[i].Price;
			itemInfo.SlotBank = pMob[player].AutoTrade.List[i].SlotBank;
			itemInfo.Categoria = pMob[player].AutoTrade.List[i].Categoria;

			allItems.push_back(itemInfo);
		}
	}

	// Calculando o total de itens e páginas
	int totalItems = allItems.size();
	int itemsPerPage = MAX_SLOT_LEILAO_AUTOTRADE;  // Quantidade de itens por página
	int totalPages = (totalItems + itemsPerPage - 1) / itemsPerPage;

	// Verificando se a página solicitada é válida
	if (requestedPage < 1 || requestedPage > totalPages)
		requestedPage = 1;  // Caso a página solicitada seja inválida, voltamos para a página 1

	// Preparando o pacote para a página solicitada
	MSG_LeilaoStore auctionPage;
	memset(&auctionPage, 0, sizeof(auctionPage));
	auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
	auctionPage.Header.PacketId = 0x397B;
	auctionPage.Header.ClientId = clientId;
	auctionPage.TotalPages = totalPages;
	auctionPage.CurrentPage = requestedPage;

	int startIdx = (requestedPage - 1) * itemsPerPage;
	int endIdx = min(startIdx + itemsPerPage, totalItems);
	int itemCount = 0;

	for (int i = startIdx; i < endIdx; ++i)
	{

		auctionPage.List[itemCount++] = allItems[i];
	}

	auctionPage.Header.Size = sizeof(MSG_LeilaoStore) + itemCount * sizeof(LeilaoStoreAux);

	pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size);

	/*if (!pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size))
	{
		CloseUser(clientId);
		return;
	}*/

	return;
}

/*Pacotes*/
bool CUser::RequestLeilaoStore(PacketHeader* Header)
{ 

	MSG_GetLeilaoStores* p = (MSG_GetLeilaoStores*)Header;

	if (p->Header.Size > sizeof(MSG_GetLeilaoStores))
	{
		printf("Pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
		return false;
	}

	if (clientId <= 0 || clientId >= MAX_PLAYER)
	{
		AddCrackError(clientId, 10, 803);
		return false;
	}

	if (Status != USER_PLAY)
	{
		AddCrackError(clientId, 10, 804);
		return false;
	}

	// Verifica se o tempo de atraso permite a nova busca
	if (delayLeilaoBusca != 0)
	{
		int isTime = GetTickCount64() - delayLeilaoBusca; // ATRASO PACOTE DE LOGIN

		if (isTime < 500)
		{
			return false;
		}
	}

	// Atualiza o tempo de atraso para evitar spam
	delayLeilaoBusca = GetTickCount64();

	if (pMob[clientId].Mobs.Player.Status.curHP == 0)
	{
		AddCrackError(clientId, 10, 805);
		return false;
	}

	// Define o tipo de item com base no comando
	int tipo = p->itemType;

	if (tipo == -1)//somente minhas informações
	{
		if (!pMob[clientId].AutoTrade.IsAutoTrading)
		{
			SendClientMessage(clientId, "Sua loja esta fechada!");
			return false;
		}
		SendLeilaoStoreMyInfos(clientId);
	}
	else
	{
		SendLeilaoStoreAllInfos(clientId, tipo, p->currentpage);
	}

	AtualizarSaldoLeilao(clientId); 
	return true;
}

/*Cria Mob e da permissao para anunciar itens*/
bool CUser::RequestCreateMobLeilao(PacketHeader* Header) 
{
	//std::cout << "Informações dos itens da loja\n";
	MSG_LeilaoStore* p = (MSG_LeilaoStore*)(Header);

	if (p->Header.Size > sizeof(MSG_LeilaoStore))
	{
		printf("Pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
		return false;
	} 

	// Verificar se o usuário já tem uma loja ativa
	for (int i = 1; i < MAX_PLAYER; i++)
	{
		auto& user = pUser[i];
		if (user.Status != USER_PLAY || !pMob[i].AutoTrade.IsAutoTrading)
			continue;

		// Comparar endereços MACCheckLojaTime
		if (memcmp(pUser[clientId].MacAddress, user.MacAddress, 6) == 0)
		{
			//memcpy(&pMob[i].AutoTrade, &pMob[clientId].AutoTrade, sizeof pMob[clientId].AutoTrade);
			pMob[i].AutoTrade.IsAutoTrading = true;// Este personagem recebeu autorização para anunciar itens!
			// Se já tiver uma loja ativa com o mesmo endereço MAC, retornar falso
			SendClientMessage(clientId, "Você tem loja ativa.");
			return false;
		}
	} 

	if (!pMob[clientId].Mobs.Player.Status.curHP)
	{
		AddCrackError(clientId, 10, 800);
		return false;
	}
	if (Status != USER_PLAY)
	{
		SendHpMode(clientId);
		AddCrackError(clientId, 10, 801);
		RemoveTrade(clientId);
		return false;
	}

	if (Trade.ClientId)
	{
		RemoveTrade(clientId);
		return false;
	}

	LimparInfoLeilao(clientId);
	RemoveTrade(clientId); 

	INT32 posX = pMob[clientId].Target.X;
	INT32 posY = pMob[clientId].Target.Y;
	INT32 villageId =  GetVillage(posX, posY);  

	if (villageId < 0 || villageId >= 5)
	{
		SendClientMessage(clientId, g_pLanguageString[_NN_OnlyVillage]);
		return false;
	}

	if (clientId <= 0 || clientId >= MAX_PLAYER)
		return false;
	  

	int mobid = CriarMobLojinhaLeilaoStore(posX, posY, clientId);
	if (mobid <= 0)
	{
		SendClientMessage(clientId, "Não foi possivel abrir a loja.");
		return false;
	}

	const char* tiposDeVenda[] = { "Desconhecido", "Donate", "Gold", "Bis" };
	 
	for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
	{
		p->List[i].Name[23] = '\0';
		p->List[i].Name[22] = '\0';

		int tipoIndex = (pMob[clientId].AutoTrade.List[i].Categoria >= 1 && pMob[clientId].AutoTrade.List[i].Categoria <= 3) ? pMob[clientId].AutoTrade.List[i].Categoria : 0;
		int itemIndice = pMob[clientId].AutoTrade.List[i].Item.Index;

		memcpy(&pMob[clientId].AutoTrade.List[i].Name, &p->List[i].Name, 24);
		pMob[clientId].AutoTrade.IsAutoTrading = true; 
		pMob[clientId].AutoTrade.List[i].OwnerId = clientId;

		/*std::cout << "Informações dos itens da loja\n";
		std::cout << "OwnerId da loja: " << pMob[clientId].AutoTrade.List[i].OwnerId << "\n";
		std::cout << "Nome da loja: " << pMob[clientId].AutoTrade.List[i].Name << "\n";
		std::cout << "Posição criada: " << pMob[clientId].Target.X << "x " << pMob[clientId].Target.Y << "\n";
		std::cout << "[ITENS]" << "\n";
		std::cout << "SlotBank do Item da Loja: " << (int)pMob[clientId].AutoTrade.List[i].SlotBank << "\n";
		std::cout << "Tipo de Venda: " << tiposDeVenda[tipoIndex] << "\n";
		std::cout << "Slot [" << std::to_string(pMob[clientId].AutoTrade.List[i].Categoria) << "] - " << ItemList[itemIndice].Name << " " << ". Preço de " << pMob[clientId].AutoTrade.List[i].Price << "\n";*/
	}

	//copio para o meu mob em autotrade
	memcpy(&pMob[mobid].AutoTrade, &pMob[clientId].AutoTrade, sizeof pMob[clientId].AutoTrade);
	  
	pMob[clientId].AutoTrade.AutotradeTimer = 1; 
	SendSignalParm(clientId, clientId, 0x3F1, TEMPO_LOJINHA);

	p363 sm{};
	GetCreateMobTrade(mobid, (BYTE*)&sm); 
	GridMulticast_2(posX, posY, (BYTE*)&sm, 0); 
	SendSignalParm(clientId, 0x7530, pLeilaoStatus, 1);
	SendLeilaoStoreMyInfos(clientId);
	SendClientMessage(clientId, "Sua lojinha foi criada com sucesso."); 
	return true;

}
 
/*Abre Mob e envia informações itens*/
bool CUser::RequestOpenMobLeilao(PacketHeader* Header)
{
	pMsgSignal* p = (pMsgSignal*)(Header);

	INT32 idx = p->Value;
	INT32 Dono = 0;

	if (pMob[clientId].Mobs.Player.Status.curHP == 0 || Status != USER_PLAY)
	{
		AddCrackError(clientId, 10, 804);
		return false;
	}

	if (pMob[idx].Mobs.Player.Status.curHP == 0)
	{
		AddCrackError(clientId, 10, 805);
		return false;
	}

	if (!pMob[idx].AutoTrade.IsAutoTrading)
		return false;

	Dono = pMob[idx].AutoTrade.List->OwnerId;


	if (Dono <= 0 || Dono >= MAX_PLAYER)
	{
		AddCrackError(clientId, 10, 803);
		return false;
	}

	if (pUser[Dono].Status != USER_PLAY)
	{
		AddCrackError(clientId, 10, 804);
		return false;
	}

	SendLeilaoStoreAlvoInfos(clientId, Dono);
	return true;

}

/*Cria anuncio de itens no Sistema de leilão*/ 
bool CUser::RequestAddItemLeilaoStore(PacketHeader* Header)
{
	pAddItemLeilaoStore* p = (pAddItemLeilaoStore*)(Header);

	if (p->Header.Size > sizeof(pAddItemLeilaoStore))
	{
		printf("Pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
		return false;
	}

	int itemType = p->itemType;
	int SlotBank = p->SlotBank;
	int itemPrice = p->itemPrice;
	STRUCT_ITEM newItem = p->item;

	bool itemAdded = false;

	// Log inicial: recepção do pacote
	// printf("\n Recebido pacote 0x397C - Tentativa de adicionar item ao AutoTrade. Tipo: %d, SlotBank: %d, Preço: %d", itemType, SlotBank, itemPrice);
	INT32 itemId = p->item.Index;
	INT32 i = 0;
	char strSexy[128]{};

	int sTepPacket = 0;

	if (itemId == 0)
		return false;

	if (itemPrice < 0 || itemPrice > 1999999999)
		return false;


	if (itemType == 3 && itemPrice > 100)//BIs
	{
		SendClientMessage(clientId, "Limite de 100 bi para cada 1 item!");
		SendLeilaoStoreInfos(clientId, 0);
		return false;
	}

	if (SlotBank < 0 || SlotBank >= 168)
		return false;

	if (itemId == 508 || itemId == 509 || itemId == 522 || (itemId >= 526 && itemId <= 531) || itemId == 446
		|| itemId == 3993 || itemId == 3994)
	{
		SendItem(clientId, SlotType::Storage, SlotBank, &pUser[clientId].User.Storage.Item[SlotBank]);
		return false;
	}

	if (GetItemAbility(&p->item, EF_NOTRADE))
	{
		SendClientMessage(clientId, "Este item não é negociavel.");
		SendLeilaoStoreInfos(clientId, 0);

		SendItem(clientId, SlotType::Storage, SlotBank, &pUser[clientId].User.Storage.Item[SlotBank]);
		return false;
	}

	if (!pMob[clientId].AutoTrade.IsAutoTrading)
	{
		SendClientMessage(clientId, "Você precisa criar uma lojinha para anunciar itens!");
		SendLeilaoStoreInfos(clientId, 0);

		SendItem(clientId, SlotType::Storage, SlotBank, &pUser[clientId].User.Storage.Item[SlotBank]);
		return false;
	}


	INT32 verify = memcmp(&pUser[clientId].User.Storage.Item[SlotBank], &p->item, 8);

	if (verify != 0)
	{
		return false;
	}

	if (!itemType)
	{
		snprintf(strSexy, sizeof strSexy, "%s esta sem definição de valor. Processo reiniciado!", ItemList[itemId].Name);
		SendClientMessage(clientId, strSexy);
		SendLeilaoStoreInfos(clientId, 0);

		SendItem(clientId, SlotType::Storage, SlotBank, &pUser[clientId].User.Storage.Item[SlotBank]);
		return false;
	}


	p->Name[23] = '\0';
	p->Name[22] = '\0';

	INT32 posX = pMob[clientId].Target.X;
	INT32 posY = pMob[clientId].Target.Y;
	INT32 villageId = GetVillage(posX, posY);

	if (villageId < 0 || villageId >= 5)
	{
		SendClientMessage(clientId, g_pLanguageString[_NN_OnlyVillage]);
		SendLeilaoStoreInfos(clientId, 0);

		SendItem(clientId, SlotType::Storage, SlotBank, &pUser[clientId].User.Storage.Item[SlotBank]);
		return false;
	}

	int CityTax = g_pCityZone[villageId].perc_impost;

	for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
	{
		if (pMob[clientId].AutoTrade.List[i].Item.Index == 0)
		{
			// Vaga disponível encontrada, adicionar o item
			strncpy_s(pMob[clientId].AutoTrade.List[i].Name, pMob[clientId].AutoTrade.List[i].Name, sizeof(pMob[clientId].AutoTrade.List[i].Name) - 1);
			pMob[clientId].AutoTrade.List[i].OwnerId = clientId;
			pMob[clientId].AutoTrade.List[i].TaxRate = CityTax;
			pMob[clientId].AutoTrade.List[i].Item = newItem;
			pMob[clientId].AutoTrade.List[i].Categoria = itemType;
			pMob[clientId].AutoTrade.List[i].SlotBank = SlotBank;
			pMob[clientId].AutoTrade.List[i].Price = itemPrice;
			itemAdded = true;

			// Log de sucesso: item adicionado
			printf("\nItem adicionado ao AutoTrade. Tipo: %d, SlotBank: %d, Preço: %d, Posição no AutoTrade: %d", itemType, SlotBank, itemPrice, i);
			break;
		}
	}

	if (itemAdded)
	{

		// Declara uma variável para armazenar o tipo de item como string
		const char* itemTypeName = "";

		// Verifica o tipo de item e define a variável itemTypeName apropriada
		switch (itemType)
		{
		case 1: // donate
			itemTypeName = "donate";
			break;
		case 2: // gold
			itemTypeName = "gold";
			break;
		case 3: // barras de 1b
			itemTypeName = "barras de 1b";
			break;
		default:
			itemTypeName = "NA";
			break;
		}

		snprintf(strSexy, sizeof(strSexy), "Item '%s' anunciado por %d em %s.", ItemList[itemId].Name, itemPrice, itemTypeName);


		// Envia a mensagem para o cliente e atualiza a loja de leilão
		SendClientMessage(clientId, strSexy);
		SendLeilaoStoreInfos(clientId, 0);// por que estou add para mim mesmo obviamente 
	}
	else
	{
		// Log de falha: não há vagas disponíveis
		printf("\nFalha ao adicionar item ao AutoTrade: Não há vagas disponíveis. Tipo: %d, SlotBank: %d, Preço: %d", itemType, SlotBank, itemPrice);

		// Enviar uma mensagem ao cliente indicando que não há vagas disponíveis
		SendClientMessage(clientId, "Não há vagas disponíveis no AutoTrade.");
	}
	return true;
}

bool CUser::RequestBuyItemLeilaoStore(PacketHeader* Header)
{
	pStartNegotiation* p = (pStartNegotiation*)(Header);

	if (p->Header.Size > sizeof(pStartNegotiation))
	{
		printf(" Maior Pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
		return false;
	}

	STRUCT_MOB* player = (STRUCT_MOB*)(&pMob[clientId].Mobs.Player);


	int itemType = p->itemType;
	int slotBank = p->SlotBank;
	int itemSlot = p->itemSlot;
	int itemPrice = p->itemPrice;
	int itemTax = p->itemTax;
	int mobId = p->targetPlayerId;
	STRUCT_ITEM newItem = p->item;

	INT32 DonoLoja = mobId;


	if (!player->Status.curHP || Status != USER_PLAY)
		return false;


	if (DonoLoja <= 0 || DonoLoja >= MAX_PLAYER)
	{
		SendClientMessage(clientId, "indice do lider fora do indice");
		return false;
	}

	/*if (DonoLoja == pMob[DonoLoja].AutoTrade.List->OwnerId)
	{
		SendClientMessage(clientId, "Ação não permitida");
		return false;
	}*/

	if (!pMob[DonoLoja].Mobs.Player.Status.curHP || pUser[DonoLoja].Status != USER_PLAY)
		return false;


	if (pUser[clientId].Trade.ClientId != 0)
	{
		RemoveTrade(clientId);

		AddCrackError(clientId, 1, 810);
		return false;
	}


	/*

	// bloqueio distancia

	if (pMob[clientId].Target.X < pMob[mobId].Target.X - VIEWGRIDX || pMob[clientId].Target.X > pMob[mobId].Target.X + VIEWGRIDX || pMob[clientId].Target.Y < pMob[mobId].Target.Y - VIEWGRIDY || pMob[clientId].Target.Y > pMob[mobId].Target.Y + VIEWGRIDY)
   {
	   SendClientMessage(clientId, g_pLanguageString[_NN_SoFar_BuyShop]);
	   return;
   }

   */


	if (itemSlot < 0 || itemSlot >= MAX_SLOT_LEILAO_AUTOTRADE)
	{
		return false;
	}



	INT32 SellTipy = 0;

	SellTipy = pMob[DonoLoja].AutoTrade.List[itemSlot].Categoria;
	int MyCash = User.Cash;
	int MyGold = player->Gold;
	int MyBis = 0;
	 
	INT8 MyBisSlot = GetFirstSlotAmount(clientId, 4011, itemPrice);

	if (MyBisSlot != -1)
	{
		MyBis = GetItemAmount(&pMob[clientId].Mobs.Player.Inventory[MyBisSlot]);
	}

	if (slotBank < 0 || slotBank >= 128)
	{

		return false;
	}
	if (MyBis > 100)
	{

		SendClientMessage(clientId, "Adicione um Pack de até 100 unidades no primeiro slot.");
		return false;
	}
	 

	if (itemTax != pMob[DonoLoja].AutoTrade.List[itemSlot].TaxRate)
	{
		return false;
	}

	printf(" fluxo Pacote:   %d %d \n", itemPrice, pMob[DonoLoja].AutoTrade.List[itemSlot].Price);

	if (itemPrice != pMob[DonoLoja].AutoTrade.List[itemSlot].Price)
	{
		return false;
	}

	if (pMob[DonoLoja].AutoTrade.List[itemSlot].Item.Index == 0)
	{
		return false;
	}

	INT32 itemCheck = memcmp(&p->item, &pMob[DonoLoja].AutoTrade.List[itemSlot].Item, 8);


	if (itemCheck != 0)
	{
		return false;
	}

	itemCheck = memcmp(&pUser[DonoLoja].User.Storage.Item[slotBank], &pMob[DonoLoja].AutoTrade.List[itemSlot].Item, 8);

	if (itemCheck != 0)
	{
		return false;
	}

	if (SellTipy == 1) // o preço do item é em donate
	{

		if (MyCash < itemPrice)
		{
			SendClientMessage(clientId, "Não possui a quantia de cash!");
			return false;
		}
	}
	else if (SellTipy == 2) // o preço do item é em gold
	{
		if (MyGold < itemPrice)
		{
			SendClientMessage(clientId, "Não possui a quantia de gold!");
			return false;
		}
	}
	else if (SellTipy == 3) // o preço do item é em biss
	{
		if (MyBis < itemPrice)
		{
			SendClientMessage(clientId, "Não possui a quantia de Bis(pack)!");
			return false;
		}
	}
	else
	{
		if (player->Gold < itemPrice)
		{
			SendClientMessage(clientId, "Não possui a quantia de gold!");
			return false;
		}
	}
	 

	if (itemPrice <= 1000 && SellTipy == 2)// o preço do item é em gold
	{
		SendClientMessage(clientId, "Este item esta em modo demonstração");

		return false;
	}

	STRUCT_ITEM* item = (STRUCT_ITEM*)&p->item;

	INT32 nullSlot = GetFirstSlot(clientId, 0);
	if (nullSlot < 0 || nullSlot >= MAX_INVEN)
	{
		SendClientMessage(clientId, g_pLanguageString[_NN_You_Have_No_Space_To_Trade]);
		return false;
	}

	INT32 impost = 0;
	INT32 totalPrice = itemPrice; // local1190

	INT32 mobTargetX = pMob[mobId].Target.X; // local1178
	INT32 mobTargetY = pMob[mobId].Target.Y; // local1179
	INT32 villageId = GetVillage(mobTargetX, mobTargetY); // local1180

	if (villageId < 0 || villageId >= 5)
	{ // Permitido somente dentro da cidade
		SendClientMessage(clientId, g_pLanguageString[_NN_OnlyVillage]);
		return false;
	}

	INT32 tax = g_pCityZone[villageId].perc_impost;

	if (SellTipy == 2 && itemPrice >= 100000)
	{
		impost = itemPrice / 100 * tax;

		totalPrice = itemPrice - impost;
	}

	UINT64 total = pUser[DonoLoja].User.Storage.Coin + totalPrice;
	if (total > 2000000000)
	{
		SendClientMessage(clientId, g_pLanguageString[_NN_Cant_get_more_than_2G]);

		return false;
	}

	/*entrego para o comprador*/
	memcpy(&player->Inventory[nullSlot], item, 8);
	SendItem(clientId, SlotType::Inv, nullSlot, &player->Inventory[nullSlot]);
	 

	/*retiro do vendedor*/
	memset(&pUser[DonoLoja].User.Storage.Item[slotBank], 0, 8); 
	SendItem(DonoLoja, SlotType::Storage, slotBank, &pUser[DonoLoja].User.Storage.Item[slotBank]);
	 


	LeilaoStoreAux& itemToRemove = pMob[DonoLoja].AutoTrade.List[itemSlot];

	// Verifica se o item no slot corresponde ao tipo e se realmente existe
	if (itemToRemove.Item.Index > 0 && itemToRemove.Categoria == itemType)
	{
		// Remove o item definindo o slot como vazio
		memset(&itemToRemove, 0, sizeof(LeilaoStoreAux));

		// Reorganiza os itens para preencher os espaços vazios
		for (int i = itemSlot; i < MAX_SLOT_LEILAO_AUTOTRADE - 1; i++)
		{
			pMob[DonoLoja].AutoTrade.List[i] = pMob[DonoLoja].AutoTrade.List[i + 1];
		}

		// Limpa o último slot, que agora está duplicado
		memset(&pMob[DonoLoja].AutoTrade.List[MAX_SLOT_LEILAO_AUTOTRADE - 1], 0, sizeof(LeilaoStoreAux));

		SendItem(DonoLoja, SlotType::Storage, slotBank, &pUser[DonoLoja].User.Storage.Item[slotBank]);
	}
















	if (SellTipy == 1) // o preço do item é em donate
	{  
		pUser[clientId].User.Cash = pUser[clientId].User.Cash - itemPrice; 
		SaveUser(clientId, 0);
		SendClientPacket(clientId);

		pUser[DonoLoja].User.Cash = pUser[DonoLoja].User.Cash + itemPrice; 
		SaveUser(DonoLoja, 0);
		SendClientPacket(DonoLoja); 
	}
	else if (SellTipy == 2) // o preço do item é em gold
	{
		player->Gold = player->Gold - itemPrice;
		SendCarry(clientId);

		if (pUser[DonoLoja].User.Storage.Coin < 2000000000)
		{
			pUser[DonoLoja].User.Storage.Coin += totalPrice;
			SendCargoCoin(DonoLoja);
		}

	}
	else if (SellTipy == 3) // o preço do item é em biss
	{
		if (MyBisSlot == -1)//não tem bis
		{
			return false;
		}

		FuncaoParaRemoverQuantidades(&pMob[clientId].Mobs.Player.Inventory[MyBisSlot], itemPrice);
		SendItem(clientId, SlotType::Inv, MyBisSlot, &pMob[clientId].Mobs.Player.Inventory[MyBisSlot]);

		for (int i = 0; i < MAX_CARGO; i++)
		{
			if (pUser[DonoLoja].User.Storage.Item[i].Index != 0)
				continue;

			pUser[DonoLoja].User.Storage.Item[i].Index = 4011;
			pUser[DonoLoja].User.Storage.Item[i].Effect[0].Index = 61;
			pUser[DonoLoja].User.Storage.Item[i].Effect[0].Value = itemPrice;
			SendItem(DonoLoja, SlotType::Storage, i, &pUser[DonoLoja].User.Storage.Item[i]);
			break;
		}

	}
	else
	{
		SendClientMessage(clientId, "Invalido!");
		return false;
	}


	struct p39B
	{
		PacketHeader Header;
		INT32 MobID;
		INT32 SlotID;
	};

	char strtemp[128]{};
	snprintf(strtemp, 128, "O personagem [%s] comprou o item %s por %d", player->Name, ItemList[p->item.Index].Name, p->itemPrice);

	SendClientMessage(p->targetPlayerId, strtemp);

	printf("\nComprou o item %s [%d] [%d %d %d %d %d %d] de %s (%s) por %d. Gold sobrando: %d - Impostos pago: %d", ItemList[item->Index].Name, item->Index, item->Effect[0].Index,
		item->Effect[0].Value, item->Effect[1].Index, item->Effect[1].Value, item->Effect[2].Index, item->Effect[2].Value, pMob[DonoLoja].Mobs.Player.Name, pUser[DonoLoja].User.Username, p->itemPrice,
		player->Gold, impost);

	printf("\nVendeu o item %s [%d] [%d %d %d %d %d %d] para %s (%s) por %d. Gold banco: %d - Impostos: %d", ItemList[item->Index].Name, item->Index, item->Effect[0].Index,
		item->Effect[0].Value, item->Effect[1].Index, item->Effect[1].Value, item->Effect[2].Index, item->Effect[2].Value, player->Name, pUser[clientId].User.Username, p->itemPrice, pUser[DonoLoja].User.Storage.Coin,
		impost);

	printf("\nComprou o item %s da loja de %s por %d", ItemList[item->Index].Name, pMob[p->targetPlayerId].Mobs.Player.Name, p->itemPrice);
	printf("\nVendeu o item %s de sua loja para %s por %d. %d foram pagos de impostos", ItemList[item->Index].Name, pMob[clientId].Mobs.Player.Name, p->itemPrice, impost);


	snprintf(strtemp, 128, "Comprou o item %s de %s por %d", ItemList[item->Index].Name, pMob[DonoLoja].Mobs.Player.Name, p->itemPrice);
	SendClientMessage(clientId, strtemp);

	snprintf(strtemp, 128, "Vendeu o item %s de %s por %d. %d de impostos", ItemList[item->Index].Name, pMob[clientId].Mobs.Player.Name, p->itemPrice, impost);
	SendClientMessage(DonoLoja, strtemp);


	if (impost > 50000000)
	{
		printf("\nPagos um total de %d de impostos... Valor maior que 50 milhões.", impost);
		printf("\n[%s] Vendeu o item %s [%d] [%d %d %d %d %d %d] para %s (%s) por %d. Gold banco: %d - Impostos: %d", pUser[p->targetPlayerId].User.Username, ItemList[item->Index].Name, item->Index, item->Effect[0].Index,
			item->Effect[0].Value, item->Effect[1].Index, item->Effect[1].Value, item->Effect[2].Index, item->Effect[2].Value, player->Name, pUser[clientId].User.Username, p->itemPrice, pUser[DonoLoja].User.Storage.Coin,
			impost);
	}


	AtualizarSaldoLeilao(mobId);
	AtualizarSaldoLeilao(clientId);

	snprintf(strtemp, 128, "Comprou %s de %s($:%d)", ItemList[p->item.Index].Name, pMob[mobId].Mobs.Player.Name, p->itemPrice);
	SendClientMessage(clientId, strtemp);

	snprintf(strtemp, 128, "Vendeu %s de %s($:%d) %d de impostos", ItemList[p->item.Index].Name, pMob[clientId].Mobs.Player.Name, p->itemPrice, itemTax);
	SendClientMessage(mobId, strtemp);
	SaveUser(clientId, 0);
	SaveUser(mobId, 0);
	SendLeilaoStoreAlvoInfos(clientId, mobId);
	SendLeilaoStoreMyInfos(mobId);

	return true;

}


/*Quando pesquisa*/    

bool CUser::RequestSearchLeilaoStore(PacketHeader* Header)
{
	STRUCT_BUSCA* p = (STRUCT_BUSCA*)Header;

	if (p->Header.Size > sizeof(STRUCT_BUSCA))
	{
		printf("Pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
		return false;
	}

	if (clientId <= 0 || clientId >= MAX_PLAYER)
	{
		AddCrackError(clientId, 10, 803);
		return false;
	}

	if (Status != USER_PLAY)
	{
		AddCrackError(clientId, 10, 804);
		return false;
	}


	if (pMob[clientId].Mobs.Player.Status.curHP == 0)
	{
		AddCrackError(clientId, 10, 805);
		return false;
	}

	int tipo = p->itemType;

	std::string searchString = p->Name;
	std::transform(searchString.begin(), searchString.end(), searchString.begin(), ::tolower); // Converter para minúsculas

	if (tipo == -1) // Somente minhas informações
	{
		int itemCount = 0;
		MSG_LeilaoStore auctionPage;
		memset(&auctionPage, 0, sizeof(auctionPage));
		auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
		auctionPage.Header.PacketId = 0x397B;
		auctionPage.Header.ClientId = clientId;
		auctionPage.TotalPages = 1;
		auctionPage.CurrentPage = 1;

		for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
		{
			if (itemCount >= MAX_SLOT_LEILAO_AUTOTRADE)
				break;

			int indiceItem = pMob[clientId].AutoTrade.List[i].Item.Index;
			if (indiceItem <= 0)
				continue;

			std::string itemName = ItemList[indiceItem].Name;
			std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower); // Converter para minúsculas

			// Verifica se o nome do item contém a string de pesquisa em qualquer parte
			if (itemName.find(searchString) != std::string::npos)
			{
				auctionPage.List[itemCount].OwnerId = clientId;
				strncpy_s(auctionPage.List[itemCount].Name, itemName.c_str(), sizeof(auctionPage.List[itemCount].Name) - 1);
				auctionPage.List[itemCount].TaxRate = pMob[clientId].AutoTrade.List[i].TaxRate;
				auctionPage.List[itemCount].Item = pMob[clientId].AutoTrade.List[i].Item;
				auctionPage.List[itemCount].Price = pMob[clientId].AutoTrade.List[i].Price;
				auctionPage.List[itemCount].SlotBank = pMob[clientId].AutoTrade.List[i].SlotBank;
				auctionPage.List[itemCount].Categoria = pMob[clientId].AutoTrade.List[i].Categoria;

				itemCount++;
			}
		}

		auctionPage.Header.Size = sizeof(MSG_LeilaoStore) + itemCount * sizeof(LeilaoStoreAux);
		//std::cout << "Itens encontrados: " << itemCount << std::endl;
		pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size);
	}
	else
	{
		std::vector<LeilaoStoreAux> allItems;

		for (int player = 0; player < MAX_PLAYER; ++player)
		{
			if (pUser[player].Status != USER_PLAY)
				continue;

			if (!pMob[player].AutoTrade.IsAutoTrading)
				continue;

			for (int i = 0; i < MAX_SLOT_LEILAO_AUTOTRADE; i++)
			{
				if (pMob[player].AutoTrade.List[i].Item.Index == 0)
					continue;

				if (p->itemType != 0 && p->itemType != pMob[player].AutoTrade.List[i].Categoria)
					continue;

				int indiceItem = pMob[player].AutoTrade.List[i].Item.Index;
				if (indiceItem <= 0)
					continue;

				std::string itemName = ItemList[indiceItem].Name;
				std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower); // Converter para minúsculas 

				// Verifica se a string de pesquisa está vazia ou se o nome do item contém a string de pesquisa
				if (itemName.find(searchString) != std::string::npos)
				{
					LeilaoStoreAux itemInfo;
					itemInfo.OwnerId = player;

					strncpy_s(itemInfo.Name, itemName.c_str(), sizeof(itemInfo.Name) - 1);
					itemInfo.TaxRate = pMob[player].AutoTrade.List[i].TaxRate;
					itemInfo.Item = pMob[player].AutoTrade.List[i].Item;
					itemInfo.Price = pMob[player].AutoTrade.List[i].Price;
					itemInfo.SlotBank = pMob[player].AutoTrade.List[i].SlotBank;
					itemInfo.Categoria = pMob[player].AutoTrade.List[i].Categoria;

					allItems.push_back(itemInfo);
				}

			}
		}

		int totalItems = allItems.size();
		int itemsPerPage = MAX_SLOT_LEILAO_AUTOTRADE;
		int totalPages = (totalItems + itemsPerPage - 1) / itemsPerPage;

		if (p->currentpage < 1 || p->currentpage > totalPages)
			p->currentpage = 1;

		MSG_LeilaoStore auctionPage;
		memset(&auctionPage, 0, sizeof(auctionPage));
		auctionPage.Header.Size = sizeof(MSG_LeilaoStore);
		auctionPage.Header.PacketId = 0x397B;
		auctionPage.Header.ClientId = clientId;
		auctionPage.TotalPages = totalPages;
		auctionPage.CurrentPage = p->currentpage;

		int startIdx = (p->currentpage - 1) * itemsPerPage;
		int endIdx = min(startIdx + itemsPerPage, totalItems);
		int itemCount = 0;

		for (int i = startIdx; i < endIdx; ++i)
		{
			auctionPage.List[itemCount++] = allItems[i];
		}

		auctionPage.Header.Size = sizeof(MSG_LeilaoStore) + itemCount * sizeof(LeilaoStoreAux);
		//std::cout << "Itens encontrados: " << itemCount << std::endl;
		pUser[clientId].AddMessage((BYTE*)&auctionPage, auctionPage.Header.Size);
	}

	return true;
}

