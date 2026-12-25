#include "Modules/ModuleManager.h"

class FCheeseRollModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { }
	virtual void ShutdownModule() override { }
};

IMPLEMENT_MODULE(FCheeseRollModule, CheeseRoll)
