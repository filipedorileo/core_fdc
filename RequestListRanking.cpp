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
//// Mapeia o ID do cliente para a página solicitada
//std::unordered_map<int, int> clientRequestedPages;
//
//// Função para obter a página solicitada para um cliente
//int GetRequestedPage(int clientId) {
//    auto it = clientRequestedPages.find(clientId);
//    if (it != clientRequestedPages.end()) {
//        return it->second;
//    }
//    else {
//        return 1; // Página padrão se não encontrada
//    }
//}
//
//// Função para definir a página solicitada para um cliente
//void SetRequestedPage(int clientId, int page) {
//    clientRequestedPages[clientId] = page;
//}
//  
//
//  
   


p487* LoadRankingFromBin(const std::string& playerName)
{
    // Diretório onde os arquivos estão salvos
    const std::string directory = "Rank\\";

    // Cria o caminho completo para o arquivo binário
    std::string filename = directory + playerName + ".bin";

    // Abre o arquivo binário para leitura
    std::ifstream binFile(filename, std::ios::binary | std::ios::in);
    if (!binFile.is_open())
    {
    //    std::cout << "LoadRankingFromBin::Erro ao abrir o arquivo para leitura: " << filename << std::endl;
        return nullptr; // Retorna nullptr se não conseguiu abrir o arquivo
    }

    // Aloca dinamicamente a estrutura p487
    p487* rankInfo = new p487;

    // Lê os dados do arquivo binário para a estrutura p487
    binFile.read(reinterpret_cast<char*>(rankInfo), sizeof(p487));

    // Fecha o arquivo
    binFile.close();

    // Verifica se a leitura foi bem-sucedida
    if (!binFile.good())
    {
       // std::cout << "LoadRankingFromBin::Erro ao ler o arquivo: " << filename << std::endl;
        delete rankInfo; // Libera a memória alocada
        return nullptr;
    }

    return rankInfo; // Retorna o ponteiro para a estrutura carregada
}

bool SaveRankingToBin(int usr)
{
    // Diretório onde os arquivos serão salvos
    const std::string directory = "Rank\\";

   // std::cout << "SaveRankingToBin::Iniciado " << directory << std::endl; 
    // Verifica se o diretório existe, se não existir, cria o diretório
    if (!std::filesystem::exists(directory))
    {
        if (!std::filesystem::create_directory(directory))
        {
            std::cout << "SaveRankingToBin::Erro ao criar o diretório: " << directory << std::endl;
            return false;
        }
    }

    // Nome do arquivo binário baseado no nome do jogador
    std::string filename = directory + pMob[usr].Mobs.Player.Name + ".bin";
  //  std::cout << "Salvando arquivo em: " << filename << std::endl;

    // Abre o arquivo binário para escrita
    std::ofstream binFile(filename, std::ios::binary | std::ios::out);
    if (!binFile.is_open())
    {
        std::cout << "SaveRankingToBin::Erro ao abrir o arquivo para escrita: " << filename << std::endl;
        return false;
    }

    // Preenche a estrutura RankInfo com os dados do jogador
    p487 rankInfo;
    strncpy(rankInfo.Name, pMob[usr].Mobs.Player.Name, sizeof(rankInfo.Name));
    rankInfo.Level = pMob[usr].Mobs.Player.Status.Level + 1;
    rankInfo.Fama = pMob[usr].Mobs.Fame;
    rankInfo.Cidadania = pMob[usr].Mobs.Citizen;
    rankInfo.Mantle = pMob[usr].Mobs.Player.Equip[15].Index;
    rankInfo.PvMKill = pMob[usr].Mobs.Counters.PvM.Mob;
    rankInfo.PvPKill = pMob[usr].Mobs.Counters.PvP.Kill;
    rankInfo.Evolution = pMob[usr].Mobs.Player.Equip[0].Effect[1].Value;
    rankInfo.GuildIndex = pMob[usr].Mobs.Player.GuildIndex;

    // Copia os equipamentos
    for (int i = 0; i < 20; i++)
    {
        rankInfo.Equip[i] = pMob[usr].Mobs.Player.Equip[i];
    }

    // Escreve os dados no arquivo binário
    binFile.write(reinterpret_cast<const char*>(&rankInfo), sizeof(rankInfo));

    // Verifica se a escrita foi bem-sucedida
    if (!binFile.good())
    {
        std::cout << "SaveRankingToBin::Erro ao escrever no arquivo: " << filename << std::endl;
        return false;
    }

    // Fecha o arquivo
    binFile.close();
   //std::cout << "SaveRankingToBin::Arquivo salvo com sucesso!" << std::endl;

    return true;
}
 
void SetRankTopFrag(int usr)
{

    std::string name = pMob[usr].Mobs.Player.Name;

    if (name.empty())
        return;

   
    SaveRankingToBin(usr);



    if (pMob[usr].Mobs.Player.bStatus.Level >= 401)
        return;

    int kills = GetTotKill(usr);
     
    auto HasGuild = std::find_if(h_kRanking.begin(), h_kRanking.end(),
        [&name](SRankingTable const& C)
        {
            if (std::string(C.Info.Player) == name)
                return true;

            return false;
        });
     
    if (HasGuild == h_kRanking.end())
    {

        if (pMob[usr].Mobs.Player.bStatus.Level < 401)
        { 
            SRankingTable Arena{};

            int GuildIndex = pMob[usr].Mobs.Player.GuildIndex;
            strcpy(Arena.Info.Player, name.c_str());
            strcpy(Arena.Info.GuildName, g_pGuild[GuildIndex].Name.c_str());

            Arena.Info.Class = pMob[usr].Mobs.Player.ClassInfo;
            Arena.Info.Level = pMob[usr].Mobs.Player.Status.Level;
            Arena.Info.Kingdom = pMob[usr].Mobs.Player.CapeInfo;
            Arena.Info.Evolution = pMob[usr].Mobs.Player.Equip[0].EFV2;
            Arena.Info.Guild = GuildIndex;
            Arena.Info.Patent = pMob[usr].Mobs.Player.GuildMemberType;
            Arena.Info.Frags = kills;
            Arena.Info.Power = (int)GetOverPower(pMob[usr]);
            h_kRanking.push_back(Arena);
        }

    }
    else
    {
        if (pMob[usr].Mobs.Player.bStatus.Level < 401)
        {
            int GuildIndex = pMob[usr].Mobs.Player.GuildIndex;
            strcpy(HasGuild->Info.Player, name.c_str());

            strcpy(HasGuild->Info.GuildName, g_pGuild[GuildIndex].Name.c_str());

            HasGuild->Info.Class = pMob[usr].Mobs.Player.ClassInfo;
            HasGuild->Info.Level = pMob[usr].Mobs.Player.Status.Level + 1;
            HasGuild->Info.Kingdom = pMob[usr].Mobs.Player.CapeInfo;
            HasGuild->Info.Evolution = pMob[usr].Mobs.Player.Equip[0].EFV2;
            HasGuild->Info.Guild = GuildIndex;
            HasGuild->Info.Patent = pMob[usr].Mobs.Player.GuildMemberType;
            HasGuild->Info.Frags = kills;
            HasGuild->Info.Power = (int)GetOverPower(pMob[usr]);
        }

    }
     
    SaveRanking(); 
}

bool ReadRanking()
{
    std::string File = "Ranking.txt";
    std::fstream infile(File);

    if (!infile.is_open())
        return false;

    h_kRanking.clear();

    std::string line;

    // Defina os delimitadores que você espera encontrar
    std::vector<char> delimiters = { ',', '.', ' ' };

    while (std::getline(infile, line))
    {
        // Divida a linha em partes usando Split
        auto tokens = Split2(line, delimiters);

        // Certifique-se de que há dados suficientes
        if (tokens.size() < 11) {
            continue;
        }

        SRankingTable Arena{};

        // Preencher a estrutura com os dados
        std::strncpy(Arena.Info.Player, tokens[0].c_str(), sizeof(Arena.Info.Player));
        Arena.Info.Level = std::stoi(tokens[1]);
        Arena.Info.Class = std::stoi(tokens[2]);
        Arena.Info.Evolution = std::stoi(tokens[3]);
        Arena.Info.Guild = std::stoi(tokens[4]);
        Arena.Info.Patent = std::stoi(tokens[5]);
        Arena.Info.Kingdom = std::stoi(tokens[6]);
        Arena.Info.Exp = std::stoll(tokens[7]);
        std::strncpy(Arena.Info.GuildName, tokens[8].c_str(), sizeof(Arena.Info.GuildName));
        Arena.Info.Power = std::stoi(tokens[9]);
        Arena.Info.Frags = std::stoi(tokens[10]);

        // Verifique se o jogador deve ser incluído no ranking
        if (Arena.Info.Player[0] == '\0' || Arena.Info.Level > 401) continue;

        h_kRanking.push_back(Arena);
    }

    infile.close();
    return true;
}

 
bool SaveRanking()
{ 
    std::string File = "Ranking.txt";

    // Abra o arquivo no modo de saída (std::ios::out | std::ios::trunc para sobrescrever o arquivo)
    std::ofstream file(File, std::ios::out | std::ios::trunc);

    if (!file.is_open())
    {
        return false;
    }

    // Classifique o ranking
    std::sort(h_kRanking.begin(), h_kRanking.end(),
        [](const SRankingTable& C, const SRankingTable& D)
        {
            // Primeiro critério: Evolução
            if (C.Info.Evolution != D.Info.Evolution)
            {
                return C.Info.Evolution > D.Info.Evolution;
            }
            //  Segundo critério: Level
            if (C.Info.Level != D.Info.Level)
            {
                return C.Info.Level > D.Info.Level;
            }
            //  Terceiro critério: Power
            if (C.Info.Power != D.Info.Power)
            {
                return C.Info.Power > D.Info.Power;
            }
            // Quarto critério: Frags
            return C.Info.Frags > D.Info.Frags;
        });

    // Crie um vetor temporário para armazenar as entradas atualizadas do ranking
    std::vector<std::string> updatedEntries;

    // Percorra o vetor de ranking
    for (const auto& Arena : h_kRanking)
    {
        if (Arena.Info.Player[0] != '\0' && Arena.Info.Level <= 401)
        {
            // Construa a string com as informações do jogador
            std::ostringstream formattedString;
            formattedString << Arena.Info.Player << ","
                << Arena.Info.Level << ","
                << Arena.Info.Class << ","
                << Arena.Info.Evolution << ","
                << Arena.Info.Guild << ","
                << Arena.Info.Patent << ","
                << Arena.Info.Kingdom << ","
                << Arena.Info.Exp << ","
                << Arena.Info.GuildName << ","
                << Arena.Info.Power << ","   // Adicionado o campo Power
                << Arena.Info.Frags;         // Adicionado o campo Frags

            // Adicione a string ao vetor temporário
            updatedEntries.push_back(formattedString.str());
        }
    }

    // Escreva todas as entradas atualizadas no arquivo
    for (const auto& entry : updatedEntries)
    {
        file << entry << std::endl;
    }

    // Feche o arquivo
    file.close();

    return true;
}


void CUser::Msg_ViewRankLevel(pMsgSignal* req)
{
    for (INT32 i = 1; i < MAX_PLAYER; i++)
    { 
        SetRankTopFrag(i);
    }
     

    int Page = req->Value; // Página solicitada pelo cliente
    p528 Pack{};
    Pack.Header.ClientId = clientId;
    Pack.Header.Size = sizeof Pack;
    Pack.Header.PacketId = 0x528;
    Pack.Update = true;

    int participantsPerPage = 10;
    int startIndex = (Page - 1) * participantsPerPage;
    int endIndex = startIndex + participantsPerPage;

    // Ordena o ranking por experiência
    std::sort(h_kRanking.begin(), h_kRanking.end(),
        [](SRankingTable const& C, SRankingTable const& D)
        {
            return C.Info.Exp > D.Info.Exp;
        });

    // Preenche os dados de acordo com a página solicitada
    for (int i = startIndex; i < endIndex && i < h_kRanking.size(); ++i)
    {
        Pack.Rank[i - startIndex] = h_kRanking[i].Info;
    }

    Pack.SceneIndex = Page; // Envia a página atual para o cliente 


    if (Pack.Header.Size != sizeof(Pack)) {
        return;  
    }


    AddMessage((BYTE*)&Pack, Pack.Header.Size);


}

void CUser::Msg_ViewRankPvP(pMsgSignal* req)
{
    for (INT32 i = 1; i < MAX_PLAYER; i++)
    {
        SetRankTopFrag(i);
    }


    int Page = req->Value; // Página solicitada pelo cliente
    p528 Pack{};
    Pack.Header.ClientId = clientId;
    Pack.Header.Size = sizeof Pack;
    Pack.Header.PacketId = 0x529;
    Pack.Update = true;

    int participantsPerPage = 10;
    int startIndex = (Page - 1) * participantsPerPage;
    int endIndex = startIndex + participantsPerPage;

    // Ordena o ranking por Frags
    std::sort(h_kRanking.begin(), h_kRanking.end(),
        [](SRankingTable const& C, SRankingTable const& D)
        {
            return C.Info.Frags > D.Info.Frags;
        });

    // Preenche os dados de acordo com a página solicitada
    for (int i = startIndex; i < endIndex && i < h_kRanking.size(); ++i)
    {
        Pack.Rank[i - startIndex] = h_kRanking[i].Info;
    }

    Pack.SceneIndex = Page; // Envia a página atual para o cliente


    if (Pack.Header.Size != sizeof(Pack)) {
        return;
    }


    AddMessage((BYTE*)&Pack, Pack.Header.Size);


}

void CUser::Msg_ViewRankScore(pMsgSignal* req)
{
    for (INT32 i = 1; i < MAX_PLAYER; i++)
    {
        SetRankTopFrag(i);
    }


    int Page = req->Value; // Página solicitada pelo cliente
    p528 Pack{};
    Pack.Header.ClientId = clientId;
    Pack.Header.Size = sizeof Pack;
    Pack.Header.PacketId = 0x530;
    Pack.Update = true;

    int participantsPerPage = 10;
    int startIndex = (Page - 1) * participantsPerPage;
    int endIndex = startIndex + participantsPerPage;

    // Ordena o ranking por experiência
    std::sort(h_kRanking.begin(), h_kRanking.end(),
        [](SRankingTable const& C, SRankingTable const& D)
        {
            return C.Info.Power > D.Info.Power;
        });

    // Preenche os dados de acordo com a página solicitada
    for (int i = startIndex; i < endIndex && i < h_kRanking.size(); ++i)
    {
        Pack.Rank[i - startIndex] = h_kRanking[i].Info;
    }

    Pack.SceneIndex = Page; // Envia a página atual para o cliente


    if (Pack.Header.Size != sizeof(Pack)) {
        return;
    }


    AddMessage((BYTE*)&Pack, Pack.Header.Size);


}

void SendRankList(int conn, int page, int itemsPerPage) {
    
}






//void SendRankList(int conn, int page, int itemsPerPage) {
//    //if (conn <= 0 || conn >= MAX_PLAYER || itemsPerPage <= 0)
//    //    return;
//
//    //std::cout << "\nPagina recebida: " << page << std::endl;
//
//    //// Armazena o horário do último pedido de ranking do jogador
//    //pUser[conn].LastTimeRequestRank = CurrentTime;
//
//    //// Verifica se o jogador existe
//    //auto player = &pMob[conn];
//
//    //// Cria a estrutura para armazenar as informações dos jogadores do ranking
//    //RankInfo Packet;
//    //memset(&Packet, 0, sizeof(Packet));
//
//    //// Obtém todas as contas e verifica se há pelo menos um jogador na conta
//    //std::vector<STRUCT_ACCOUNT> allAccounts = DBReadAllAccounts();
//    //if (allAccounts.empty())
//    //    return;
//
//    //// Conjunto para rastrear nomes de jogadores únicos no ranking
//    //std::unordered_set<std::string> uniqueNames;
//
//    //// Loop para preencher a lista de rankings
//    //for (const auto& account : allAccounts) {
//    //    // Iterar pelos personagens válidos no vetor CHAR_SLOT
//    //    for (size_t s = 0; s < 4; s++) {
//    //        std::string playerName = account.Mob[s].Player.Name;
//    //        if (playerName.size() > 16)
//    //            continue;
//
//    //        int evolution = account.Mob[s].Player.GetEvolution();
//
//    //        // Verifica se o nome já está no conjunto (i.e., já adicionado ao ranking)
//    //        if (uniqueNames.find(playerName) == uniqueNames.end()) {
//    //            // Adiciona o nome do jogador ao conjunto
//    //            uniqueNames.insert(playerName);
//
//    //            // Copia o nome do jogador para o pacote, garantindo segurança de memória
//    //            strncpy_s(Packet.PlayerID[Packet.Loop].name, playerName.c_str(), sizeof(Packet.PlayerID[Packet.Loop].name) - 1);
//    //            Packet.PlayerID[Packet.Loop].name[sizeof(Packet.PlayerID[Packet.Loop].name) - 1] = '\0';
//
//    //            // Preenche os dados do jogador no pacote
//    //            Packet.PlayerID[Packet.Loop].exp = account.Mob[s].Player.Exp;
//    //            Packet.PlayerID[Packet.Loop].player_class = evolution;
//    //            Packet.PlayerID[Packet.Loop].level = account.Mob[s].Player.bStatus.Level + 1;
//    //            Packet.PlayerID[Packet.Loop].mob_class = account.Mob[s].Player.ClassInfo;
//    //            Packet.PlayerID[Packet.Loop].guild = account.Mob[s].Player.GuildIndex;
//    //            Packet.PlayerID[Packet.Loop].clan = account.Mob[s].Player.CapeInfo;
//    //            Packet.PlayerID[Packet.Loop].kills = 0;
//    //            Packet.PlayerID[Packet.Loop].death = 0;
//    //            Packet.PlayerID[Packet.Loop].Position = Packet.Loop + 1;
//    //            Packet.Loop++;
//    //        }
//    //        else {
//    //            // Se o nome já estiver no ranking, atualiza se a evolução nova for maior
//    //            for (int j = 0; j < Packet.Loop; j++) {
//    //                if (std::string(Packet.PlayerID[j].name) == playerName) {
//    //                    if ((int)account.Mob[s].Player.Equip[0].EFV2 > Packet.PlayerID[j].player_class) {
//    //                        Packet.PlayerID[j].exp = account.Mob[s].Player.Exp;
//    //                        Packet.PlayerID[j].player_class = evolution;
//    //                        Packet.PlayerID[j].level = account.Mob[s].Player.bStatus.Level + 1;
//    //                        Packet.PlayerID[j].mob_class = account.Mob[s].Player.ClassInfo;
//    //                        Packet.PlayerID[j].guild = account.Mob[s].Player.GuildIndex;
//    //                        Packet.PlayerID[j].clan = account.Mob[s].Player.CapeInfo;
//    //                        Packet.PlayerID[j].kills = 0;
//    //                        Packet.PlayerID[j].death = 0;
//    //                        Packet.PlayerID[j].Position = j + 1;
//    //                    }
//    //                }
//    //            }
//    //        }
//    //    }
//    //}
//
//    //// Calcula o total de páginas
//    //int totalItems = Packet.Loop;
//    //int totalPages = (totalItems + itemsPerPage - 1) / itemsPerPage;
//
//    //// Garante que a página recebida está dentro dos limites
//    //if (page < 1) page = 1;
//    //if (page > totalPages) page = totalPages;
//
//    //// Calcula o índice inicial e final com base na página
//    //int startIdx = (page - 1) * itemsPerPage;
//    //int endIdx = min(startIdx + itemsPerPage, totalItems);
//
//    //// Preenche a estrutura do pacote para a página atual
//    //RankInfo PaginatedPacket;
//    //memset(&PaginatedPacket, 0, sizeof(PaginatedPacket));
//    //PaginatedPacket.Header = Packet.Header;
//    //PaginatedPacket.Header.Size = sizeof(PaginatedPacket);
//    //PaginatedPacket.Header.PacketId = 0x911C;
//    //PaginatedPacket.Header.ClientId = conn;
//    //PaginatedPacket.Loop = 0;
//
//    //for (int i = startIdx; i < endIdx; ++i) {
//    //    PaginatedPacket.PlayerID[PaginatedPacket.Loop] = Packet.PlayerID[i];
//    //    PaginatedPacket.Loop++;
//    //}
//
//    //// Define o tamanho do pacote de dados do ranking e envia para o jogador
//    //pUser[conn].AddMessage((BYTE*)&PaginatedPacket, sizeof(PaginatedPacket));
//    //pUser[conn].SendMessageA();
//
//    //std::cout << "Total de Páginas: " << totalPages << std::endl;
//    //std::cout << "Itens Enviados: " << endIdx - startIdx << std::endl;
//}
 



