#include "WorkshopGameMode.h"

#include "WorkshopPlayerController.h"

AWorkshopGameMode::AWorkshopGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AWorkshopPlayerController::StaticClass();
	HUDClass = nullptr;
}
