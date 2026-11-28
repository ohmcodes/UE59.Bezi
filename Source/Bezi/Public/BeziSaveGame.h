#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "BeziSaveGame.generated.h"

UCLASS()
class BEZI_API UBeziSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	/** Level ids the player has delivered. */
	UPROPERTY() TArray<FString> Completed;
	/** Fewest parts used per level id. */
	UPROPERTY() TMap<FString, int32> BestParts;

	static constexpr const TCHAR* Slot = TEXT("ParadoxWorkshop");
};
