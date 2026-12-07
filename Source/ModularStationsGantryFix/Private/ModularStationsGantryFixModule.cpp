#include "ModularStationsGantryFixModule.h"

#include "MSGFDockFix.h"
#include "MSGFGantryPatch.h"

DEFINE_LOG_CATEGORY(LogModularStationsGantryFix);

void FModularStationsGantryFixModule::StartupModule()
{
	MSGFGantryPatch::ReportAtStartup();
	FMSGFDockFix::Install();
}

void FModularStationsGantryFixModule::ShutdownModule()
{
	MSGFGantryPatch::Unregister();
}

IMPLEMENT_MODULE(FModularStationsGantryFixModule, ModularStationsGantryFix)
