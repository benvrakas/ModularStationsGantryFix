#include "ModularStationsGantryFixModule.h"

#include "MSGFGantryPatch.h"

DEFINE_LOG_CATEGORY(LogModularStationsGantryFix);

void FModularStationsGantryFixModule::StartupModule()
{
	MSGFGantryPatch::ReportAtStartup();
}

void FModularStationsGantryFixModule::ShutdownModule()
{
	MSGFGantryPatch::Unregister();
}

IMPLEMENT_MODULE(FModularStationsGantryFixModule, ModularStationsGantryFix)
