#include <Windows.h>
#include "cServer.h"

#ifndef __SENDFUNC_H__
#define __SENDFUNC_H__

std::vector<STRUCT_ACCOUNT> DBReadAllAccounts(); 
 

bool GetRoletaReward(const uint16_t clientId, bool login);
bool GirarRoleta(const uint16_t clientId); 

void SendLockStatus(int clientId);
void RemoveLeaderListGroup(const std::string& leaderName);
void SetListGrupoSexy(int usr);
bool LoadMissionPassFromBin(int userId);
bool SaveMissionPassToBin(int userId);
bool SaveDailyToBin(int userId);
bool LoadDailyFromBin(int userId);
p487* LoadRankingFromBin(const std::string& filename);
bool SaveRankingToBin(int usr);
void SetRankTopFrag(int usr);
void FuncaoParaRemoverQuantidades(STRUCT_ITEM* item, int qtd);
INT32 CriarMobLojinhaLeilaoStore(int posX, int posY, int seller);
void RemoveMobLeilaoStore(int clientId);
void LimparInfoLeilao(int clientId);
void AtualizarSaldoLeilao(int conn);
void SendLeilaoStoreInfos(int clientId, int targetItemType);
void SendLeilaoStoreMyInfos(int clientId);
void SendLeilaoStoreAlvoInfos(int clientId, int Dono);
void SendLeilaoStoreAllInfos(int clientId, int type, int requestedPage);
void SendMarketHonror(int clientId);



void SendReconnectInfogrupo(int clientId);

void SendUpdatePassgrupoMembroxLider(int Membro, int Lider, int indice);
void SendMissionInfo(int clientId);
void SendDailyRewardInfo(INT32 clientId);








// Envia uma mensagem ao usuario
bool SendClientMessage(int clientId, const char *msg, ...);
void SendColorChat(TNColor Color, const char* Msg, ...);

void SendClientChat(int clientId, TNColor Color, const char* Msg, ...);
// Envia um sigal
void SendSignalParmReconect(INT32 toClientId, INT32 clientId, INT16 packetId, INT32 value);
void SendSignalParm(INT32 toClientId, INT32 clientId, INT16 packetId, INT32 value);
void SendSignalParm2(INT32 toClientId, INT32 clientId, INT16 packetId, INT32 value, INT32 value2);
void SendSignalParm3(INT32 toClientId, INT32 clientId, INT16 packetId, INT32 value, INT32 value2, INT32 value3);
void SendSignal(INT32 toClientId, INT32 clientId, INT16 packetId);
void SendClientSignalParmCoord(int conn, int id, unsigned short signal, int parm, int x1, int y1, int x2, int y2);

//remove mob do grupo 
void RemoveSummonerParty(INT32 clientId);

int TenhoQuantosMembros(int sLeader);
int TenhoQuantasEvoc(int sLeader);  

void SendPartyEvocation(int Leaderconn, int Indice);

//sistema novo
bool verificarInvent(int id, int conn, int qtd); 

// Envia o mob para o usuario
void SendCreateMob(int sendClientID, int createClientID, INT32 send = 0);

// Envia o mob para todos da area
void SendGridMob(int Index);

// Envia os buffs do usuario
void SendAffect(int clientId);

// Atualiza um slot do inventario do usuario
void SendItem(int clientId, SlotType invType, int slotId, STRUCT_ITEM *item);
 
// Atualiza os itens equipados no usuario
void SendEquip(int clientId); 
void SendLeilaoStoreInfos(int clientId, int targetItemType);
void ResetLeilao(int clientId);
//void SendLeilaoStoreInfos(int clientId, int targetItemType);
// Atualiza os status do personagem
void SendScore(int clientIndex);
void SendEtc(int clientId); 


void AmountMinus2(STRUCT_ITEM* item);

// Atualiza o gold do banco do usuario
void SendCargoCoin(int clientId);

//teste


// 
void DeleteMob(int clientId, int reason);

//
void SendSay(int clientId, const char *msg, ...);


bool LimiteAutoVendaAtingido(unsigned char* Mac);

// 
void SendRemoveMob(UINT16 killerId, UINT16 killedId,  UINT32 mType, INT32 send);
//
void SendEmotion(int clientId, int val1, int val2);

//
void SendNoticeArea(const char *Message, unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2); 

void SendPremioArea(const char* Message, unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2); //

void TROCAEVENTO(const char* Message, unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2); //

void SendPremioArea1(const char* Message, unsigned int x1, unsigned int y1, unsigned int x2, unsigned int y2); //

bool GroupItemForPlayer(int playerIndex, int itemId, int max);

//
void SendSetHpMp(int clientId);

void SendCreateItem(int toClientId, int initId, int unk);
void SendRemoveItem(int dest, int itemid, int bSend); 
void SendLeilaoItems(int clientId, STRUCT_ITEM* items, short* tipos, int itemCount);
void SendAddParty(int target, int whom, int leader); 

void SendRemoveParty(int target, int whom);

void SendHpMode(int clientId);

void SendCarry(int clientId);
void SendDamage(unsigned int min_x, unsigned int min_y, unsigned int max_x, unsigned int max_y);
void SendEnvEffect(int min_x, int min_y, int max_x, int max_y, int type1, int type2);

void SendNotice(const char*msg, ...);
void SendGuildNotice(INT32 guildId, const char *msg, ...);
void SendServerNotice(const char *msg, ...);
void SendWarInfo(INT32 arg1, INT32 arg2);

void SendGuildList(INT32 clientId);

void SendChatGuild(INT32 clientId, INT32 guildId, const char *msg, ...);

void SendRepurchase(int clientId);
void SendWeather();

void SendCounterMob(int clientId, short value, short total);

void teste(int clientId, short value, short total, int x1, int y1, int x2, int y2);
 
void SendQuiz(int clientId);
void SendQuiz(int clientId, const char* question, std::array<std::string, 4> answers);
 
void SendKingdomBattleInfo(int clientId, int kingdom, bool status);


 
void SendAutoPartyInfo(int clientId);
 

void MulticastGetCreateMob(int clientId);

void SendChatMessage(int clientId, int color, const char* message, ...);
void SendChatMessage(int color, const char* message, ...);
 
void SendClientPacket(int clientId);
void ClearAreaQuest(int conn, int x1, int y1, int x2, int y2);

#endif