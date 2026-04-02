#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include "CNPCGener.h"


void CUser::Msg_CharProfile(pMsgSignal* packet)
{
	int TargetId = packet->Value;

	if (TargetId <= 0 || TargetId >= 1000 || TargetId == clientId)
		return;


	if (pUser[TargetId].Status != 22)
	{
		SendClientMessage(clientId, "Este jogador não está conectado.");
		return;
	}

	p487 Pack{};
	Pack.Header.PacketId = 0x487;
	Pack.Header.ClientId = clientId;
	Pack.Header.Size = sizeof Pack;

	std::string GuildString = " Sem Guild";

	if (pMob[TargetId].Mobs.Player.GuildIndex)
	{
		GuildString = g_pGuild[pMob[TargetId].Mobs.Player.GuildIndex].Name;

	}

	strcpy(Pack.GuildName, GuildString.c_str());
	strcpy(Pack.Name, pMob[TargetId].Mobs.Player.Name);

	Pack.Level = pMob[TargetId].Mobs.Player.Status.Level + 1;
	Pack.Fama = pMob[TargetId].Mobs.Fame;
	Pack.Cidadania = pMob[TargetId].Mobs.Citizen;
	Pack.Mantle = pMob[TargetId].Mobs.Player.Equip[15].Index;
	Pack.PvMKill = pMob[TargetId].Mobs.Counters.PvM.Mob;
	Pack.PvPKill = pMob[TargetId].Mobs.Counters.PvP.Kill;
	Pack.Evolution = pMob[TargetId].Mobs.Player.Equip[0].EFV2;
	Pack.GuildIndex = pMob[TargetId].Mobs.Player.GuildIndex;

	for (int i = 0; i < 20; i++)
	{
		Pack.Equip[i] = pMob[TargetId].Mobs.Player.Equip[i];

	}

	AddMessage((BYTE*)&Pack, Pack.Header.Size);
}

 

void CUser::Msg_CharProfileRank(pMsgSignalChar* packet)
{
    std::string playerName = packet->Nick;
     
    // Carrega o ranking do arquivo binário
    p487* rankInfo = LoadRankingFromBin(playerName);

    if (rankInfo != nullptr)
    {
        p487 Pack{};
        Pack.Header.PacketId = 0x487;
        Pack.Header.ClientId = clientId;
        Pack.Header.Size = sizeof(Pack);

        std::string GuildString = "Sem Guild";

        if (rankInfo->GuildIndex)
        {
            GuildString = g_pGuild[rankInfo->GuildIndex].Name;
        }

        strcpy(Pack.GuildName, GuildString.c_str());
        strcpy(Pack.Name, rankInfo->Name);

        Pack.Level = rankInfo->Level;
        Pack.Fama = rankInfo->Fama;
        Pack.Cidadania = rankInfo->Cidadania;
        Pack.Mantle = rankInfo->Mantle;
        Pack.PvMKill = rankInfo->PvMKill;
        Pack.PvPKill = rankInfo->PvPKill;
        Pack.Evolution = rankInfo->Evolution;
        Pack.GuildIndex = rankInfo->GuildIndex;

        for (int i = 0; i < 20; i++)
        {
            Pack.Equip[i] = rankInfo->Equip[i];
        }

        AddMessage((BYTE*)&Pack, Pack.Header.Size);

        // Libere a memória alocada para rankInfo
        delete rankInfo;
    }
    else
    {
        std::cout << "Erro ao carregar o ranking do jogador: " << playerName << std::endl;
        // Preencher com dados padrão ou tratar o erro
    }
}
