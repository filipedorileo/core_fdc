#pragma once
#include "UOD_Arena.h"
#include "GetFunc.h"
#include "SendFunc.h"
#include <ctime>
#include "Basedef.h"

class CEventHit
{
public:
	CEventHit();

public:

	std::string ChiefName{ "HIT-HERE" };
	std::string AutoTradeName			{ "#Pascoa" };

	STRUCT_POSITION hs_MinAreaPos;
	STRUCT_POSITION hs_MaxAreaPos;


	int m_FairyLv0{ 3908 };
	int m_FairyLv1{ 3915 };
	int m_FairyLv2{ 3915 };

	int m_RewardPrize{ 475 }; 

public:

	std::chrono::time_point<std::chrono::steady_clock> m_StyClockLv0;
	std::chrono::time_point<std::chrono::steady_clock> m_StyClockLv1;
	std::chrono::time_point<std::chrono::steady_clock> m_StyClockLv2;

public:

	bool entry(int usr, int npc);

	bool progress(int usr, int npc);

	bool on_area(int usr);



	bool check_fairy(int usr);
};

extern CEventHit EventManager;