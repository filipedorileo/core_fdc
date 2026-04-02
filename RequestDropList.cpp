#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include <set>


void SendDropList(int conn, int indice1, int indice2)
{
	if (conn <= 0 || conn >= MAX_PLAYER)
		return;


	auto player = &pMob[conn];

	if (player == NULL)
		return;

	p2568 Packet;
	memset(&Packet, 0, sizeof(Packet));

	auto Mobs = std::vector<int>();

	int posX = 0;
	int posY = 0;


	for (int i = 1000; i < 25000; i++)
	{
		auto wMob = &pMob[i];

		// Verifica se o mob está em um dos modos desejados
		if (wMob->Mode == 4 || wMob->Mode == 5)
		{
			for (int a = 0; a < 64; a++)
			{ 
				if (wMob->Mobs.Player.Inventory[a].Index <= 40)
				{
					continue;
				}
			}

			if (!strcmp(wMob->Mobs.Player.Name, "Baleia"))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "Town Watcher"))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "Town Watcher "))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "K's GuardChief"))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "Wizard"))
			{
				continue;
			}
			
			if (!strcmp(wMob->Mobs.Player.Name, "Compounder"))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "Gate Keeper"))
			{
				continue;
			}
			if (!strcmp(wMob->Mobs.Player.Name, "Guard"))
			{
				continue;
			}
			if (indice1 == 1)//armia
			{ 
				if (wMob->Target.X / 128 >= 16 && wMob->Target.X / 128 <= 18 && wMob->Target.Y / 128 == 16)
				{
					Mobs.push_back(i);
				} 
			}
			else if (indice1 == 2) // Azran
			{
				if ((wMob->Target.X / 128 == 19 &&  wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 18 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 16 && wMob->Target.Y / 128 == 12)
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 13) 
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 12)
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 11)
					|| (wMob->Target.X / 128 == 15 && wMob->Target.Y / 128 == 12)
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 10)
					|| (wMob->Target.X / 128 == 14 && wMob->Target.Y / 128 == 13))
				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 3) // erion
			{
				if ((wMob->Target.X / 128 == 19 && wMob->Target.Y / 128 == 14)
					|| (wMob->Target.X / 128 == 19 && wMob->Target.Y / 128 == 15)
					|| (wMob->Target.X / 128 == 20 && wMob->Target.Y / 128 == 15)
					|| (wMob->Target.X / 128 == 20 && wMob->Target.Y / 128 == 16)
					|| (wMob->Target.X / 128 == 19 && wMob->Target.Y / 128 == 16)
					)
				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 4) // karden
			{
				if ((wMob->Target.X / 128 == 28 && wMob->Target.Y / 128 == 23)
					|| (wMob->Target.X / 128 == 28 && wMob->Target.Y / 128 == 22)
					|| (wMob->Target.X / 128 == 28 && wMob->Target.Y / 128 == 21)
					|| (wMob->Target.X / 128 == 29 && wMob->Target.Y / 128 == 22)
					|| (wMob->Target.X / 128 == 29 && wMob->Target.Y / 128 == 23)
					|| (wMob->Target.X / 128 == 27 && wMob->Target.Y / 128 == 23)
					|| (wMob->Target.X / 128 == 27 && wMob->Target.Y / 128 == 22)
					|| (wMob->Target.X / 128 == 27 && wMob->Target.Y / 128 == 21))
				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 5) // deserto
			{
				if ((wMob->Target.X / 128 == 12 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 11 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 10 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 9 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 8 && wMob->Target.Y / 128 == 13)
					|| (wMob->Target.X / 128 == 10 && wMob->Target.Y / 128 == 14))
					 
				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 6) // submundo
			{
				if ((wMob->Target.X / 128 == 9 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 10 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 11 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 10 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 11 && wMob->Target.Y / 128 == 29))

				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 7) // dungeon
			{
				if ((wMob->Target.X / 128 == 1 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 2 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 3 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 4 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 5 && wMob->Target.Y / 128 == 29)
					|| (wMob->Target.X / 128 == 7 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 6 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 5 && wMob->Target.Y / 128 == 31))

				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 8) // kefra
			{
				if ((wMob->Target.X / 128 == 18 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 31)
					|| (wMob->Target.X / 128 == 17 && wMob->Target.Y / 128 == 30)
					|| (wMob->Target.X / 128 == 18 && wMob->Target.Y / 128 == 30)
					|| (wMob->Target.X / 128 == 19 && wMob->Target.Y / 128 == 30)
					|| (wMob->Target.X / 128 == 19 && wMob->Target.Y / 128 == 31))

				{
					Mobs.push_back(i);
				}
			}
			else if (indice1 == 9) // lan house
			{ 
				if ((wMob->Target.X / 128 == 29 && wMob->Target.Y / 128 == 27)
					|| (wMob->Target.X / 128 == 28 && wMob->Target.Y / 128 == 28)
					|| (wMob->Target.X / 128 == 30 && wMob->Target.Y / 128 == 28))

				{
					Mobs.push_back(i);
				}
			}
		}
	}
	 
	 
	if (Mobs.size() > 0)
	{
		for (auto& i : Mobs)
		{


			if (pMob[i].Mobs.Player.Status.Merchant.Merchant != 0)
				continue;

			if (Packet.amount == 50)
				break;

			auto exists = false;

			for (int x = 0; x < Packet.amount; x++)
			{
				if (!strcmp(Packet.Drop[x].name, pMob[i].Mobs.Player.Name))
				{
					exists = true;
					break;
				}
			}
			if (exists)
				continue;

			strcpy(Packet.Drop[Packet.amount].name, pMob[i].Mobs.Player.Name);

			Packet.Drop[Packet.amount].X = pMob[i].Target.X;
			Packet.Drop[Packet.amount].Y = pMob[i].Target.Y;

			Packet.Drop[Packet.amount].exp = (int)pMob[i].Mobs.Player.Exp;
			Packet.Drop[Packet.amount].gold = pMob[i].Mobs.Player.Gold;

			for (int a = 0; a < 64; a++)
			{ 
				if(pMob[i].Mobs.Player.Inventory[a].Index > 40)
				{
					memcpy(&Packet.Drop[Packet.amount].carry[a], &pMob[i].Mobs.Player.Inventory[a], sizeof(STRUCT_ITEM));
				}
			}

			Packet.amount++;
		}
	}

	if (indice1 == 10) // carta duelo
	{
		for (int b = 0; b <= 37; b++)
		{
			if (mGener.pList[46 + b].Leader.Status.Merchant.Merchant != 0)
				continue;

			if (Packet.amount == 50)
				break;

			auto exists = false;

			for (int x = 0; x < Packet.amount; x++)
			{
				if (!strcmp(Packet.Drop[x].name, mGener.pList[46 + b].Leader.Name))
				{
					exists = true;
					break;
				}
			}
			if (exists)
				continue;

			strcpy(Packet.Drop[Packet.amount].name, mGener.pList[46 + b].Leader.Name);

			Packet.Drop[Packet.amount].X = 0;
			Packet.Drop[Packet.amount].Y = 0;
			Packet.Drop[Packet.amount].exp = static_cast<int>(mGener.pList[46 + b].Leader.Exp);
			Packet.Drop[Packet.amount].gold = mGener.pList[46 + b].Leader.Gold;

			for (int a = 0; a < 64; a++)
			{
				if (mGener.pList[46 + b].Leader.Inventory[a].Index > 40)
				{
					memcpy(&Packet.Drop[Packet.amount].carry[a], &mGener.pList[46 + b].Leader.Inventory[a], sizeof(STRUCT_ITEM));
				}
			}

			Packet.amount++;
		}
	}

	Packet.Header.Size = sizeof(p2568);
	Packet.Header.PacketId = 2568;
	Packet.Header.ClientId = conn;

	pUser[conn].AddMessage((BYTE*)&Packet, sizeof p2568);
	pUser[conn].SendMessageA();
}
bool CUser::RequestSearchDropList(PacketHeader* Header)
{
	pMsgSignalChar* p = (pMsgSignalChar*)Header;

	// Log do pacote recebido
	printf("Recebido pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);

	if (p->Header.Size > sizeof(pMsgSignalChar))
	{
		printf("Erro: Tamanho do pacote maior que o esperado\n");
		return false;
	}

	if (clientId <= 0 || clientId >= MAX_PLAYER)
	{
		printf("Erro: ClientId inválido (%d)\n", clientId);
		AddCrackError(clientId, 10, 803);
		return false;
	}

	if (Status != USER_PLAY)
	{
		printf("Erro: Status do usuário inválido\n");
		AddCrackError(clientId, 10, 804);
		return false;
	} 

	delayLeilaoBusca = GetTickCount64();

	std::string searchString = p->Nick; // Nome do item que o cliente está pesquisando
	std::transform(searchString.begin(), searchString.end(), searchString.begin(), ::tolower); // Converter para minúsculas

	p2568 Packet;
	memset(&Packet, 0, sizeof(Packet));

	auto Mobs = std::vector<int>();
	CMob* wMob = {};

	for (int i = 1000; i < 25000; i++)
	{
		wMob = &pMob[i];

		// Verifica se o mob está em um dos modos desejados
		if (wMob->Mode == 4 || wMob->Mode == 5)
		{
			Mobs.push_back(i);
		}
	}

	for (auto mobIndex : Mobs)
	{
		wMob = &pMob[mobIndex];

		std::string itemName = {};
		bool itemFound = false;
		for (size_t j = 0; j < 64; j++)
		{
			if (wMob->Mobs.Player.Inventory[j].Index <= 0)
				continue;

			// Pega o nome do item a partir do índice no inventário
			itemName = ItemList[wMob->Mobs.Player.Inventory[j].Index].Name;
			std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower); // Converter para minúsculas

			// Verifica se o item pesquisado está no inventário do mob
			if (itemName.find(searchString) != std::string::npos)
			{
				itemFound = true;
				break; // Item encontrado, pode sair do loop
			}
		}

		if (itemFound)
		{
			if (wMob->Mobs.Player.Status.Merchant.Merchant != 0)
				continue;

			if (Packet.amount == 30)//limite de quantos mobs vou enviar para o usuario. limite maximo e de 50.
				break;

			auto exists = false;

			for (int x = 0; x < Packet.amount; x++)
			{
				if (!strcmp(Packet.Drop[x].name, wMob->Mobs.Player.Name))
				{
					exists = true;
					break;
				}
			}
			if (exists)
				continue;

			strcpy(Packet.Drop[Packet.amount].name, wMob->Mobs.Player.Name);

			Packet.Drop[Packet.amount].X = wMob->Target.X;
			Packet.Drop[Packet.amount].Y = wMob->Target.Y;

			Packet.Drop[Packet.amount].exp = (int)wMob->Mobs.Player.Exp;
			Packet.Drop[Packet.amount].gold = wMob->Mobs.Player.Gold;

			for (int a = 0; a < 64; a++)
				memcpy(&Packet.Drop[Packet.amount].carry[a], &wMob->Mobs.Player.Inventory[a], sizeof(STRUCT_ITEM));

			Packet.amount++;
		}
	}

	Packet.Header.Size = sizeof(p2568);
	Packet.Header.PacketId = 2568;
	Packet.Header.ClientId = clientId;

	pUser[clientId].AddMessage((BYTE*)&Packet, sizeof p2568);
	pUser[clientId].SendMessageA();

	return true;
}
  

//
//bool CUser::RequestSearchDropList(PacketHeader* Header)
//{
//	pMsgSignalChar* p = (pMsgSignalChar*)Header;
//
//	// Log do pacote recebido
//	printf("Recebido pacote: 0x%X - Tamanho: %d - Index: %d\n", p->Header.PacketId, p->Header.Size, p->Header.ClientId);
//
//	if (p->Header.Size > sizeof(pMsgSignalChar))
//	{
//		printf("Erro: Tamanho do pacote maior que o esperado\n");
//		return false;
//	}
//
//	if (clientId <= 0 || clientId >= MAX_PLAYER)
//	{
//		printf("Erro: ClientId inválido (%d)\n", clientId);
//		AddCrackError(clientId, 10, 803);
//		return false;
//	}
//
//	if (Status != USER_PLAY)
//	{
//		printf("Erro: Status do usuário inválido\n");
//		AddCrackError(clientId, 10, 804);
//		return false;
//	}
//
//	if (delayLeilaoBusca != 0)
//	{
//		int isTime = GetTickCount64() - delayLeilaoBusca;
//
//		if (isTime < 500)
//		{ 
//			return false;
//		}
//	}
//
//	delayLeilaoBusca = GetTickCount64();
//
//	std::string searchString = p->Nick; // Aqui p->Nick é o nome do item que o cliente está pesquisando.
//	std::transform(searchString.begin(), searchString.end(), searchString.begin(), ::tolower); // Converter para minúsculas
//	 
//
//	p2568 Packet;
//	memset(&Packet, 0, sizeof(Packet));
//
//	auto Mobs = std::vector<int>();
//
//	int posX = 0;
//	int posY = 0;
//
//	for (int i = 1000; i < 25000; i++)
//	{
//		auto wMob = &pMob[i];
//
//		// Verifica se o mob está em um dos modos desejados
//		if (wMob->Mode == 4 || wMob->Mode == 5)
//		{
//			std::string itemName = {};
//			bool itemFound = false;
//			for (size_t j = 0; j < 64; j++)
//			{
//				if (wMob->Mobs.Player.Inventory[j].Index <= 0)
//					continue;
//
//				// Pega o nome do item a partir do índice no inventário
//				itemName = ItemList[wMob->Mobs.Player.Inventory[j].Index].Name;
//				std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower); // Converter para minúsculas
//
//				// Verifica se o item pesquisado está no inventário do mob
//				if (itemName.find(searchString) != std::string::npos)
//				{
//					itemFound = true;
//					break; // Saia do loop assim que encontrar o item
//				}
//			}
//
//
//			if (itemFound)
//			{
//				Mobs.push_back(i);
//			}
//		}
//	}
//
//
//	if (Mobs.size() > 0)
//	{
//		for (auto& i : Mobs)
//		{
//
//			if (pMob[i].Mobs.Player.Status.Merchant.Merchant != 0)
//				continue;
//
//			if (Packet.amount == 30)
//				break;
//
//			auto exists = false;
//
//			for (int x = 0; x < Packet.amount; x++)
//			{
//				if (!strcmp(Packet.Drop[x].name, pMob[i].Mobs.Player.Name))
//				{
//					exists = true;
//					break;
//				}
//			}
//			if (exists)
//				continue;
//
//			strcpy(Packet.Drop[Packet.amount].name, pMob[i].Mobs.Player.Name);
//
//			Packet.Drop[Packet.amount].X = pMob[i].Target.X;
//			Packet.Drop[Packet.amount].Y = pMob[i].Target.Y;
//
//			Packet.Drop[Packet.amount].exp = (int)pMob[i].Mobs.Player.Exp;
//			Packet.Drop[Packet.amount].gold = pMob[i].Mobs.Player.Gold;
//
//			for (int a = 0; a < 64; a++)
//				memcpy(&Packet.Drop[Packet.amount].carry[a], &pMob[i].Mobs.Player.Inventory[a], sizeof(STRUCT_ITEM));
//
//			Packet.amount++;
//		}
//	}
//
//	Packet.Header.Size = sizeof(p2568);
//	Packet.Header.PacketId = 2568;
//	Packet.Header.ClientId = clientId;
//
//	pUser[clientId].AddMessage((BYTE*)&Packet, sizeof p2568);
//	pUser[clientId].SendMessageA();
//
//	return true;
//}

