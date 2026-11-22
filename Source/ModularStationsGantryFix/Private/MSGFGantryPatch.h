#pragma once

#include "CoreMinimal.h"

// Repairs Modular Stations 2.0.6's gantry class before its class default object is built.
namespace MSGFGantryPatch
{
	// Retries the patch if no class registration was seen yet and logs the outcome.
	void ReportAtStartup();

	// Stops listening for class registrations.
	void Unregister();
}
