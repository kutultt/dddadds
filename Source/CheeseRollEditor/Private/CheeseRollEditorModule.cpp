#include "Modules/ModuleManager.h"

class FCheeseRollEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override { }
	virtual void ShutdownModule() override { }
};

IMPLEMENT_MODULE(FCheeseRollEditorModule, CheeseRollEditor)
