#include "cServer.h"
#include "Basedef.h"
#include "SendFunc.h"
#include "GetFunc.h"
 
bool CUser::ChangeServer(PacketHeader *Header)
{
	// Não funciona
	p20D*p = (p20D*)(Header);
	  

	p->Login[15] = 0;
	p->Password[11] = 0;

	if (RebootCount != 0)
	{
		SendClientMessage(clientId, "Servidor em modo de Reinicialização. Entre em contato com o suporte!");
		SendMessageA();
		return true;
	}

	Status = USER_ACCEPT; 

	const std::string nickName = p->Login;

	char mac[18];
	sprintf(mac, "%02X:%02X:%02X:%02X:%02X:%02X", (int)p->Mac[0], (int)p->Mac[1], (int)p->Mac[2],
		(int)p->Mac[3], (int)p->Mac[4], (int)p->Mac[5]);

	const  std::string macAddrs = mac;


	h_kBan.clear();//zera o ponteiro por que o ponteiro não é zerado antes de ser preenchido.
	ReadBanList();//aqui ele busca novamente oque tem no txt e repassa para o ponteiro que esta zerado antes de checar.

	auto ItsOk = std::find_if(h_kBan.begin(), h_kBan.end(),
		[&macAddrs](STC_BAN const& Ban)
		{

			if (macAddrs == Ban.MacAddress)
				return true;


			return false;
		}); //copia a db tb testa

	if (ItsOk != h_kBan.end())
	{
		int tipo = ItsOk->Tipo;

		if (tipo == 1)
		{

			SendClientMessage(clientId, "Voce foi Banido do Servidor,contate o suporte.");

			SendMessageA();
			return false;
		}
	}

	std::vector<CUser*> users;
	INT32 total = 0;
	for (INT32 i = 1; i < MAX_PLAYER; i++)
	{
		if (pUser[i].Status < USER_SELCHAR || i == clientId)
			continue;

		if (memcmp(pUser[i].MacAddress, p->Mac, 8) == 0)
		{
			total++;

			users.push_back(&pUser[i]);
		}
	}

	std::stringstream str;
	for (const auto& user : users)
	{
		str << "Conta " << user->User.Username << " logado na conta\n";
		str << "Status da conta: ";
		if (user->Status == USER_PLAY)
		{
			str << "JOGANDO\n";
			str << "Personagem: " << pMob[user->clientId].Mobs.Player.Name;
		}
		else if (user->Status == USER_SELCHAR)
			str << "SELEaaO DE PERSONAGEM";
		else
			str << "Outro (" << user->Status << ")";

		str << "\n";

		Log(user->clientId, LOG_INGAME, "O login %s tentou logar na conta com o mesmo mac.", p->Login);
	}



	if (total >= 80)
	{
		SendClientMessage(clientId, "Limite de 8 contas por computador");
		/*CloseUser(clientId);*/
		SendMessageA();
		return true;
	}
	 


	// Caso exista aspas ou espaao no login, excluira
	for (INT32 i = 0; i < 16; i++)
	{
		if (p->Login[i] == '\'')
			p->Login[i] = 0;

		if (p->Login[i] == ' ')
			p->Login[i] = 0;
	}

	_strupr_s(p->Login);
	strncpy_s(User.Username, p->Login, 16);

	NormalLog = std::make_unique<CLog>("..\\Logs\\Players", User.Username);
	HackLog = std::make_unique<CLog>("..\\Logs\\Hack", User.Username);

	Log(clientId, LOG_INGAME, "=========================== NOVA SESSaO ==========================\nTentativa de logar na conta - IP: %s Mac: (%02X:%02X:%02X:%02X:%02X:%02X). ClientId: %d", IP, (int)p->Mac[0], (int)p->Mac[1], (int)p->Mac[2],
		(int)p->Mac[3], (int)p->Mac[4], (int)p->Mac[5], clientId);

	if (!str.str().empty())
		Log(clientId, LOG_INGAME, str.str().c_str());

	// Checa se a senha ja foi errada mais de tras vezes
	// 00422D52
	INT32 checkFail = CheckFailAccount(p->Login); // local29
	if (checkFail >= 3)
	{
		SendClientMessage(clientId, g_pLanguageString[_NN_3_Tims_Wrong_Pass]);

		SendMessageA();
		return true;
	}



	// Envia o pacote a DBsrv
	p->Header.ClientId = clientId;
	p->Header.PacketId = 0x803;

	AddMessageDB((BYTE*)Header, sizeof p20D);

	Status = USER_LOGIN;
	pMob[clientId].Mode = 0;
	pMob[clientId].clientId = clientId;
	return true;
}