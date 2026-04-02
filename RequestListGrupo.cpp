#include <unordered_set>
#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h" 
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <pugixml.hpp>  

//
//// Função que configura a lista de grupos
//void SetListGrupoSexy(int usr) {
//    std::string name = pMob[usr].Mobs.Player.Name; // Supondo que essa informação já está disponível
//
//    if (name.empty()) return;
//
//    if (pMob[usr].Leader > 0) return; // Se já é líder, não deve criar um novo grupo
//
//    int groupCount = 0;
//    for (INT8 i = 0; i < 12; i++) {
//        if (pMob[usr].PartyList[i] < MAX_PLAYER && pUser[pMob[usr].PartyList[i]].Status == USER_PLAY && pMob[usr].PartyList[i] != usr) {
//            groupCount++;
//        }
//    }
//
//    if (groupCount <= 0) { 
//        return;
//    }
//
//    // Verifica se já existe um grupo
//    auto HasGuild = std::find_if(ListGrupoSexy.begin(), ListGrupoSexy.end(),
//        [&name](SListGrupoTable const& C) {
//            return std::string(C.Info.Lider) == name;
//        });
//
//    // Se não existir, cria um novo grupo
//    if (HasGuild == ListGrupoSexy.end()) {
//        SListGrupoTable Table{};
//        strcpy(Table.Info.Lider, name.c_str());
//        Table.Info.Membros = TenhoQuantosMembros(usr);
//        Table.Info.Clone = 1;
//        Table.Info.Evocation = 1;
//        Table.Info.Status = 1;
//        ListGrupoSexy.push_back(Table);
//        //std::cout << "[SetListGrupoSexy] Novo grupo criado pelo líder " << name << " com " << groupCount << " membros." << std::endl;
//    }
//    else {
//        // Se já existir, atualiza o grupo
//        HasGuild->Info.Membros = TenhoQuantosMembros(usr);
//        //std::cout << "[SetListGrupoSexy] Grupo do líder " << name << " atualizado com " << groupCount << " membros." << std::endl;
//    }
//}
// 
// 

////  SIMULAÇÃO
void SetListGrupoSexySIMULA(int usr) {
    std::string name = pMob[usr].Mobs.Player.Name;

    if (name.empty()) return;

    // Limpa a lista de grupos antes de adicionar novos líderes
    ListGrupoSexy.clear();

    // Simulação de 20 líderes com informações extras
    for (int i = 0; i < 20; ++i) {
        SListGrupoTable Table{};
        snprintf(Table.Info.Lider, sizeof(Table.Info.Lider), "TESTE %d", i + 1);
        Table.Info.Member = rand() % 10 + 1;
        Table.Info.Clone = rand() % 2; // Estado do clone aleatório (0 ou 1)
        Table.Info.Evocation = rand() % 2; // Estado de evocação aleatório (0 ou 1)
        Table.Info.Status = rand() % 5; // Status aleatório (0 a 4)

        ListGrupoSexy.push_back(Table);
    }
}
 
void SetListGrupoSexy(int usr) {
    if (usr > MAX_PLAYER) return;


    if (pMob[usr].Leader)
    {
        std::string name = pMob[pMob[usr].Leader].Mobs.Player.Name;  // Nome do jogador
        
        if (name.empty()) return;  // Verifica se o nome é válido

        // Se o jogador já for líder, não cria novo grupo
        if (strlen(pUser[usr].PartyPassword) < 2) return;

        // Conta o número de membros no grupo
        int groupCount = 0;
        for (INT8 i = 0; i < 12; i++) {
            if (pMob[usr].PartyList[i] < MAX_PLAYER &&
                pUser[pMob[usr].PartyList[i]].Status == USER_PLAY &&
                pMob[usr].PartyList[i]) {
                groupCount++;
            }
        }

        // Se o grupo não tiver membros, não faz sentido criar ou atualizar
        if (groupCount <= 0) return;

        // Verifica se já existe um grupo com o líder
        auto Has = std::find_if(ListGrupoSexy.begin(), ListGrupoSexy.end(),
            [&name](SListGrupoTable const& C) {
                return std::string(C.Info.Lider) == name;
            });

        // Se não existir, cria um novo grupo
        if (Has == ListGrupoSexy.end()) {






            SListGrupoTable Table{};
            strcpy(Table.Info.Lider, name.c_str());
            Table.Info.Member = groupCount;
            ListGrupoSexy.push_back(Table);
            //std::cout << "[SetListGrupoSexy] Novo grupo criado pelo líder " << name << " com " << groupCount << " membros." << std::endl;
        }
        // Se já existir, atualiza o grupo
        else {
            Has->Info.Member = groupCount;
            //std::cout << "[SetListGrupoSexy] Grupo do líder " << name << " atualizado com " << groupCount << " membros." << std::endl;
        }
    }
    else
    {
        std::string name = pMob[usr].Mobs.Player.Name;  // Nome do jogador
        
        if (name.empty()) return;  // Verifica se o nome é válido

        // Se o jogador já for líder, não cria novo grupo
        if (strlen(pUser[usr].PartyPassword) < 2) return;

        // Conta o número de membros no grupo
        int groupCount = 0;
        for (INT8 i = 0; i < 12; i++) {
            if (pMob[usr].PartyList[i] < MAX_PLAYER &&
                pUser[pMob[usr].PartyList[i]].Status == USER_PLAY &&
                pMob[usr].PartyList[i] != usr) {
                groupCount++;
            }
        }

        // Se o grupo não tiver membros, não faz sentido criar ou atualizar
        if (groupCount <= 0) return;

        // Verifica se já existe um grupo com o líder
        auto Has = std::find_if(ListGrupoSexy.begin(), ListGrupoSexy.end(),
            [&name](SListGrupoTable const& C) {
                return std::string(C.Info.Lider) == name;
            });

        // Se não existir, cria um novo grupo
        if (Has == ListGrupoSexy.end()) {






            SListGrupoTable Table{};
            strcpy(Table.Info.Lider, name.c_str());
            Table.Info.Member = groupCount;
            ListGrupoSexy.push_back(Table);
            //std::cout << "[SetListGrupoSexy] Novo grupo criado pelo líder " << name << " com " << groupCount << " membros." << std::endl;
        }
        // Se já existir, atualiza o grupo
        else {
            Has->Info.Member = groupCount;
            //std::cout << "[SetListGrupoSexy] Grupo do líder " << name << " atualizado com " << groupCount << " membros." << std::endl;
        }
    }
}


void CUser::Msg_ListaGrupo(pMsgSignal* req) {
    // Coletar até 1000 líderes e definir os grupos
    for (INT32 i = 1; i < 1000; i++) {
        SetListGrupoSexy(i);  // Preenche a lista de grupos com base nos usuários
    }
    //SIMULAÇÃO
    //// Limpa a lista de grupos antes de adicionar novos líderes
    //ListGrupoSexy.clear();
    //// Simulação de 100 líderes com nomes de RPG comuns
    //const char* nomesRPG[] = {
    //    "Aragorn", "Legolas", "Gandalf", "Frodo", "Thorin", "Eldor", "Seraphine", "Dralen", "Valkor", "Lirael",
    //    "Erevan", "Cassiel", "Faelar", "Kaladin", "Thalia", "Elowen", "Ragnar", "Balinor", "Silas", "Alaric",
    //    "Astrid", "Fenrir", "Nyx", "Galen", "Isolde", "Thranduil", "Morwen", "Varian", "Rowan", "Kaine",
    //    "Lorien", "Tyr", "Sylvia", "Kael", "Vesper", "Draven", "Orin", "Selene", "Leif", "Zara",
    //    "Aldric", "Sigrid", "Theron", "Kiera", "Zephyr", "Lucan", "Ylva", "Quinn", "Elysia", "Bjorn",
    //    "Iskander", "Caius", "Freya", "Lucius", "Xanthe", "Zarek", "Astra", "Eryndor", "Magnus", "Lyra",
    //    "Torin", "Elara", "Brynjar", "Elric", "Celes", "Fenris", "Seren", "Dorian", "Eira", "Garrett",
    //    "Maelis", "Vanya", "Nolan", "Lirien", "Aelin", "Druin", "Tamsin", "Corwin", "Giselle", "Korrin",
    //    "Althea", "Noctis", "Rylan", "Ithil", "Daria", "Valen", "Kara", "Jorund", "Elowyn", "Odessa",
    //    "Selwyn", "Leandra", "Kestrel", "Orion", "Niamh", "Soren", "Mira", "Galen", "Rhett", "Talia"
    //};
    //for (int i = 0; i < 100; ++i) {
    //    SListGrupoTable Table{};
    //    // Atribui nomes de RPG ao líder
    //    snprintf(Table.Info.Lider, sizeof(Table.Info.Lider), "%s", nomesRPG[i % (sizeof(nomesRPG) / sizeof(nomesRPG[0]))]);
    //    // Gera a quantidade de membros aleatória entre 1 e 10
    //    Table.Info.Member = rand() % 10 + 1;
    //    // Define estado de clone aleatório (0 ou 1)
    //    Table.Info.Clone = rand() % 2;
    //    // Define estado de evocação aleatório (0 ou 1)
    //    Table.Info.Evocation = rand() % 2;
    //    // Define status aleatório (0 a 4)
    //    Table.Info.Status = rand() % 5;
    //    ListGrupoSexy.push_back(Table);
    //}

    // Número de líderes por página
    int leadersPerPage = 10;

    // Total de líderes disponíveis na lista
    int totalLeaders = ListGrupoSexy.size();

    // Calcula o total de páginas necessárias
    int totalPages = (totalLeaders + leadersPerPage - 1) / leadersPerPage;

    // Página solicitada pelo cliente
    int Page = req->Value;

    //std::cout << "[Msg_ListaGrupo] Página solicitada: " << Page << std::endl;

    // Ajusta a página solicitada se for inválida
    if (Page > totalPages) Page = totalPages;
    if (Page < 1) Page = 1;

    // Cálculo dos índices de início e fim dos líderes para a página solicitada
    int startIndex = (Page - 1) * leadersPerPage;
    int endIndex = min(startIndex + leadersPerPage, totalLeaders);

    // Criar pacote de resposta
    MSG_ListaGrupo Pack{};
    Pack.Header.ClientId = clientId;
    Pack.Header.Size = sizeof(Pack);
    Pack.Header.PacketId = 0xCDB1;
    Pack.Update = true;

    // Preenche o pacote com os líderes da página solicitada
    int leaderIndex = 0;
    for (int i = startIndex; i < endIndex && leaderIndex < leadersPerPage; i++) {
        strcpy(Pack.Leaders[leaderIndex].Lider, ListGrupoSexy[i].Info.Lider);

        if(ListGrupoSexy[i].Info.Status)
        {
            strcpy(Pack.Leaders[leaderIndex].Pass, ListGrupoSexy[i].Info.Pass);
        }
        else
        {
            strcpy(Pack.Leaders[leaderIndex].Pass, "");//privado!
        }
        Pack.Leaders[leaderIndex].Clone = ListGrupoSexy[i].Info.Clone;
        Pack.Leaders[leaderIndex].Evocation = ListGrupoSexy[i].Info.Evocation;
        Pack.Leaders[leaderIndex].Status = ListGrupoSexy[i].Info.Status;
        Pack.Leaders[leaderIndex].Member = ListGrupoSexy[i].Info.Member;
        leaderIndex++;
    }

    // Informar o cliente sobre a página atual e o número total de líderes retornados
    Pack.SceneIndex = totalPages;
    Pack.LeaderCount = leaderIndex;

    // Enviar o pacote para o cliente
    AddMessage((BYTE*)&Pack, Pack.Header.Size);
}


void RemoveLeaderListGroup(const std::string& leaderName) {
    // Verifica se a lista de grupos não está vazia
    if (ListGrupoSexy.empty()) { 
        return;
    }

    int conn = GetUserByName((char*)leaderName.c_str());
     
    if (pMob[conn].Reconnect == true)
    {
        return; 
    }

    // Procura o líder na lista
    auto it = std::remove_if(ListGrupoSexy.begin(), ListGrupoSexy.end(),
        [&leaderName](SListGrupoTable const& C) {
            return std::string(C.Info.Lider) == leaderName;
        });

    // Se o líder foi encontrado e removido
    if (it != ListGrupoSexy.end()) {
        ListGrupoSexy.erase(it, ListGrupoSexy.end());
       std::cout << "[RemoveLeaderFromGroup] Grupo do líder " << leaderName << " removido com sucesso." << std::endl;
       
        // Aqui você pode liberar outros recursos relacionados ao líder, se necessário
    }
    else {
        std::cout << "[RemoveLeaderFromGroup] Líder " << leaderName << " não encontrado na lista de grupos." << std::endl;
    }
} 
void CUser::Msg_BuscaListaGrupo(pMsgSignalChar* req) {
    // Copia a lista original para preservá-la
    std::vector<SListGrupoTable> copiaGrupos = ListGrupoSexy;

    // Número de líderes por página
    int leadersPerPage = 10;

    // Nome de busca (converter para minúsculas para busca case-insensitive)
    std::string searchString = req->Nick;
    std::transform(searchString.begin(), searchString.end(), searchString.begin(), ::tolower);

    // Filtrar os grupos com base no nome do líder
    std::vector<SListGrupoTable> gruposFiltrados;
    for (const auto& group : copiaGrupos) {
        std::string liderName = group.Info.Lider;
        std::transform(liderName.begin(), liderName.end(), liderName.begin(), ::tolower);

        if (liderName.find(searchString) != std::string::npos) {
            gruposFiltrados.push_back(group);
        }
    }

    // Total de líderes disponíveis na lista filtrada
    int totalLeaders = gruposFiltrados.size();

    // Calcula o total de páginas necessárias
    int totalPages = (totalLeaders + leadersPerPage - 1) / leadersPerPage;

    // Página solicitada pelo cliente
    int Page = req->Value;

    // Ajusta a página solicitada se for inválida
    if (Page > totalPages) Page = totalPages;
    if (Page < 1) Page = 1;

    // Cálculo dos índices de início e fim dos líderes para a página solicitada
    int startIndex = (Page - 1) * leadersPerPage;
    int endIndex = min(startIndex + leadersPerPage, totalLeaders);

    // Criar pacote de resposta
    MSG_ListaGrupo Pack{};
    Pack.Header.ClientId = clientId;
    Pack.Header.Size = sizeof(Pack);
    Pack.Header.PacketId = 0xCDB1;
    Pack.Update = true;

    // Preenche o pacote com os líderes da página solicitada
    int leaderIndex = 0;
    for (int i = startIndex; i < endIndex && leaderIndex < leadersPerPage; i++) {
        strcpy(Pack.Leaders[leaderIndex].Lider, gruposFiltrados[i].Info.Lider);

        if (gruposFiltrados[i].Info.Status) {
            strcpy(Pack.Leaders[leaderIndex].Pass, gruposFiltrados[i].Info.Pass);
        }
        else {
            strcpy(Pack.Leaders[leaderIndex].Pass, ""); // privado
        }

        Pack.Leaders[leaderIndex].Clone = gruposFiltrados[i].Info.Clone;
        Pack.Leaders[leaderIndex].Evocation = gruposFiltrados[i].Info.Evocation;
        Pack.Leaders[leaderIndex].Status = gruposFiltrados[i].Info.Status;
        Pack.Leaders[leaderIndex].Member = gruposFiltrados[i].Info.Member;
        leaderIndex++;
    }

    // Informar o cliente sobre a página atual e o número total de líderes retornados
    Pack.SceneIndex = totalPages;
    Pack.LeaderCount = leaderIndex;

    // Enviar o pacote para o cliente
    AddMessage((BYTE*)&Pack, Pack.Header.Size);
}



 







 