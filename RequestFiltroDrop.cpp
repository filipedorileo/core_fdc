#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include "CNPCGener.h"
#include <filesystem>

int FairyIndexLv3 = 0;//3915
    
void CUser::Msg_FilterDrop(MSG_pFilterDrop* packet)
{
	if (pMob[clientId].Mobs.Player.Status.curHP <= 0) return;


	MSG_pFilterDrop p{};
	p.Header.PacketId = packet->Header.PacketId;
	p.Header.Size = sizeof p;

	p.Code = 10; // Retira a tela de DropList e exibe a tela do Filtro

	/*
		limpa todos os itens do filtro.
	*/
	if (packet->Code == 0)
	{
		memset(pMob[clientId].Mobs.g_kFilterDrop.Items, 0, sizeof STRUCT_ITEM * 24);
		memcpy(p.Items, pMob[clientId].Mobs.g_kFilterDrop.Items, sizeof STRUCT_ITEM * 24);

		AddMessage((BYTE*)&p, p.Header.Size);

		SendClientMessage(clientId, "O seu filtro de drop foi limpo.");

		pMob[clientId].Mobs.g_kFilterDrop.IsEnabled = 0;
		return;
	}

	/*auto Fairy = pMob[clientId].Mobs.Player.Equip[13];

	if (Fairy.Index != FairyIndexLv3)
	{
		SendClientMessage(clientId, "Para ativar, é necessário ter equipado a fada");
	 	return;
	}*/



	// envia um item para o filtro de drop

	if (packet->Code == 1)
	{
		int Count = pCheckFilterFairyCount();

		auto ItemObject = packet->Items[0]; if (ItemObject.Index == 0) return;

		if (pMob[clientId].Mobs.g_kFilterDrop.Check(ItemObject.Index))
		{
			SendClientMessage(clientId, "Este item já existe no filtro.");
			return;
		}

		int Slot = pMob[clientId].Mobs.g_kFilterDrop.First();

		if (Slot == -1)
		{
			SendClientMessage(clientId, "Não há mais espaço para por no filtro.");
			return;
		}

		if (Slot >= Count)
		{
			SendClientMessage(clientId, "Não é possível adicionar mais no filtro.");
			return;
		}

		memcpy(&pMob[clientId].Mobs.g_kFilterDrop.Items[Slot], &ItemObject, sizeof STRUCT_ITEM);

		memcpy(p.Items, pMob[clientId].Mobs.g_kFilterDrop.Items, sizeof STRUCT_ITEM * 24);


		if (!pMob[clientId].Mobs.g_kFilterDrop.IsEnabled)
		{

			pMob[clientId].Mobs.g_kFilterDrop.IsEnabled = 1;
			SendClientMessage(clientId, "O item foi adicionado no filtro. Filtro ativado!");
		}
		else
		{

			SendClientMessage(clientId, "O item foi adicionado no filtro.");
		}


		AddMessage((BYTE*)&p, p.Header.Size);
	}

	// não está funcionando

	if (packet->Code == 2)
	{
		if (packet->IsEnabled)
		{
			SendClientMessage(clientId, "Habilitado.");
		}
		else
		{
			SendClientMessage(clientId, "Desabilitado.");
		}

		pMob[clientId].Mobs.g_kFilterDrop.IsEnabled = packet->IsEnabled;
	}

	// atualiza a lista de itens quando o personagem entra no mundo

	if (packet->Code == 5)
	{
		p.Code = 0;

		memcpy(p.Items, pMob[clientId].Mobs.g_kFilterDrop.Items, sizeof STRUCT_ITEM * 24);

		AddMessage((BYTE*)&p, p.Header.Size);
	}

	/*
		limpa somente 1 item do filtro e organiza a lista
	*/

	if (packet->Code == 7)
	{
		int ItemIndex = packet->Items[0].Index;

		pMob[clientId].Mobs.g_kFilterDrop.Remove(ItemIndex);

		for (int i = 0; i < 24; i++)
		{
			auto Drop = pMob[clientId].Mobs.g_kFilterDrop.Items[i];

			if (Drop.Index == 0) continue;

			for (int y = 0; y < 24; y++)
			{
				if (p.Items[y].Index == 0)
				{
					memcpy(&p.Items[y], &Drop, sizeof STRUCT_ITEM);
					break;
				}
			}
		}

		memcpy(pMob[clientId].Mobs.g_kFilterDrop.Items, p.Items, sizeof STRUCT_ITEM * 24);

		AddMessage((BYTE*)&p, p.Header.Size);

		SendClientMessage(clientId, "Item removido com sucesso.");
	}

	if (packet->Code == 9)
	{
		pMob[clientId].Mobs.g_kFilterDrop.Type = packet->Type;

	}
}
 
void CUser::SaveFilterDrop(MSG_pFilterDrop& p, int clientId) {
    // Obtém o nome do usuário baseado no clientId (ajuste conforme necessário)
    std::string userName = pMob[clientId].Mobs.Player.Name;
    printf("\n Salvando filtro para o usuário: %s.\n", userName.c_str());

    // Cria o caminho para a pasta do usuário
    std::string userFolder = "filtro/" + userName;
    std::filesystem::create_directories(userFolder);
    printf("\n Pasta do usuário criada: %s.\n", userFolder.c_str());

    // Define o nome do arquivo baseado no tipo de filtro (ou outro identificador)
    std::string fileName = userFolder + "/filter_items_" + std::to_string(p.Type) + ".txt";
    printf("\n Arquivo de filtro: %s.\n", fileName.c_str());

    // Abre o arquivo para escrita
    std::ofstream outFile(fileName);
    if (!outFile.is_open()) {
        SendClientMessage(clientId, "Erro ao salvar os itens do filtro de drop.");
        printf("Erro ao abrir o arquivo para escrita: %s.\n", fileName.c_str());
        return;
    }

    // Escreve os itens no arquivo
    for (int i = 0; i < 64; i++) {
        outFile << "Item " << i << ": " << p.Items[i].Index << std::endl;
        if(p.Items[i].Index)
        printf("\n Item %d salvo com index %d.\n", i, p.Items[i].Index);
    }

    outFile.close();
    SendClientMessage(clientId, "Os itens do seu filtro de drop foram salvos.");
    printf("Filtro salvo com sucesso para o cliente %d.\n", clientId);
}

void CUser::LoadFilterDrop(MSG_pFilterDrop& p, int clientId) {
    // Obtém o nome do usuário baseado no clientId (ajuste conforme necessário)
    std::string userName = pMob[clientId].Mobs.Player.Name;
    printf("Carregando filtro para o usuário: %s.\n", userName.c_str());

    // Cria o caminho para a pasta do usuário
    std::string userFolder = "filtro/" + userName;
    printf("Pasta do usuário: %s.\n", userFolder.c_str());

    // Define o nome do arquivo baseado no tipo de filtro (ou outro identificador)
    std::string fileName = userFolder + "/filter_items_" + std::to_string(p.Type) + ".txt";
    printf("Arquivo de filtro: %s.\n", fileName.c_str());

    // Abre o arquivo para leitura
    std::ifstream inFile(fileName);
    if (!inFile.is_open()) {
        SendClientMessage(clientId, "Erro ao carregar os itens do filtro de drop.");
        printf("Erro ao abrir o arquivo para leitura: %s.\n", fileName.c_str());
        return;
    }

    // Lê os itens do arquivo e os atribui ao array Items
    std::string line;
    while (std::getline(inFile, line)) {
        if (line.find("Item") != std::string::npos) {
            int index = std::stoi(line.substr(5, line.find(":") - 5));
            p.Items[index].Index = std::stoi(line.substr(line.find(":") + 1));
            printf("Item %d carregado com index %d.\n", index, p.Items[index].Index);
        }
    }

    inFile.close();
    SendClientMessage(clientId, "Os itens do seu filtro de drop foram carregados.");
    printf("Filtro carregado com sucesso para o cliente %d.\n", clientId);
}
  
int CUser::pCheckFilterFairyCount()
{

	//auto Fairy = pMob[clientId].Mobs.Player.Equip[13];

	////if (Fairy.Index == FairyIndexLv3)
	//if (Fairy.Index > 0)
	//{
	//	return 24;
	//}

	return 24;
}
  

int CUser::PanelCheckFilterDrop(STRUCT_ITEM* ItemDrop)
{
	if (pMob[clientId].Mobs.Player.Status.curHP <= 0)
		return false;

	int  len = pCheckFilterFairyCount();

	for (int i = 0; i < len; i++)
	{
		auto Filter = pMob[clientId].Mobs.g_kFilterDrop.Items[i];

		if (Filter.Index == 0)
			continue;

		if (Filter.Index == ItemDrop->Index)
			return 1;
	}

	return false;
}