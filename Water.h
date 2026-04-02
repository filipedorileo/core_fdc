#include "cServer.h"
#include "Basedef.h"

class CWaterScroll
{
public:

	bool Use_Item(int clientId, int _volatile, int srcSlot, STRUCT_ITEM* srcItem, bool macro = false);

	void KilledAt(int clientId, int targetId, int generateIndex);

	void Process();

	void MacroDagua(int clientId, int sala, int once = 0);


};

extern CWaterScroll WaterScroll;
