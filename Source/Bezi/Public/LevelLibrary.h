#pragma once

#include "CoreMinimal.h"
#include "BoardTypes.h"

/** All handcrafted levels, in play order. Defined as ASCII in LevelLibrary.cpp. */
namespace LevelLibrary
{
	BEZI_API const TArray<FLevelDef>& GetLevels();
}
