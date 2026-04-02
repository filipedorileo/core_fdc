#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
#include "CEventManager.h"
#include "CDuelLetter.h"
#include "CNPCGener.h"
#include "ItemsAction.h"
#include <algorithm>
#include <random>


void CUser::Msg_reCaptcha(MSG_pRecaptcha* packet)
{

	if (pUser[clientId].Status != 22)
		return;

	MSG_pRecaptcha p{};

	p.Header.PacketId = packet->Header.PacketId;
	p.Header.Size = sizeof p;


	if (packet->Code == 1) // quando confirmar
	{
		if (strcmp(pMob[clientId].passCaptcha, packet->Pass) != 0)
		{
			SendReCaptcha(clientId);
			SendClientMessage(clientId, "O reCaptcha está incorreto..");
			return;
		}

		int len = strlen(packet->Pass);

		if (len <= 0 || len >= 5)
		{
			SendClientMessage(clientId, "O reCaptcha deve ter de 4 números.");
			return;
		}

		p.Code = 2;

		AddMessage((BYTE*)&p, p.Header.Size);


		if (pMob[clientId].QuestsCaptcha == 1) // Lan N
		{
			Teleportar(clientId, 3655, 3640);

			auto now = std::chrono::steady_clock::now();
			if (now - Times.LastLanHouseN <= 2s)
			{
				auto time = std::chrono::duration_cast<std::chrono::milliseconds>(now - Times.LastLanHouseN);

			}

			QuestAccess = 6;
			pMob[clientId].QuestsCaptcha = 0;
			pMob[clientId].FlagCaptcha = 0;
			pMob[clientId].CheckQuestTime = 600;
		}

		if (pMob[clientId].QuestsCaptcha == 2) // Lan M
		{

			Teleportar(clientId, 3768, 3513);
			auto now = std::chrono::steady_clock::now();
			if (now - Times.LastLanHouseM <= 2s)
			{
				auto time = std::chrono::duration_cast<std::chrono::milliseconds>(now - Times.LastLanHouseM);

			}

			QuestAccess = 7;
			pMob[clientId].QuestsCaptcha = 0;
			pMob[clientId].FlagCaptcha = 0;
			pMob[clientId].CheckQuestTime = 600;
		}

		if (pMob[clientId].QuestsCaptcha == 3) // Lan A
		{

			Teleportar(clientId, 3896, 3654);
			auto now = std::chrono::steady_clock::now();
			if (now - Times.LastLanHouseA <= 2s)
			{
				auto time = std::chrono::duration_cast<std::chrono::milliseconds>(now - Times.LastLanHouseA);

			}

			QuestAccess = 8;
			pMob[clientId].QuestsCaptcha = 0;
			pMob[clientId].FlagCaptcha = 0;
			pMob[clientId].CheckQuestTime = 600;
		}


	}


	AddMessage((BYTE*)&p, p.Header.Size);

}