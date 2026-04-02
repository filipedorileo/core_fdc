#pragma once

#include "CEvent.h"

class TOD_Mission : public CEvent
{
public:
	TOD_Mission(std::chrono::milliseconds interval)
		: CEvent(interval)
	{
	}

	~TOD_Mission() = default;

	virtual void Work();
	void SetLastUpdateMission(CUser& user) const;
	void MobKilled(int killer, int killed) const;
	void Reset(CUser& user) const;

	void SetStatus(bool status)
	{
		_status = status;
	}

	long TimeToNextMission = 0.32 * 60.0 * 60.0;
private:
	void SetNextDailyQuest(CUser& user);
	void UncompletedMission(CUser& user);
	bool _status{ true };
};

