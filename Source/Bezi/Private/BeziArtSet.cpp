#include "BeziArtSet.h"

UBeziArtSet* UBeziArtSet::Get()
{
	static TWeakObjectPtr<UBeziArtSet> Cached;
	if (!Cached.IsValid())
	{
		UBeziArtSet* Loaded = LoadObject<UBeziArtSet>(nullptr, AssetPath());
		if (Loaded)
		{
			Loaded->AddToRoot();
		}
		Cached = Loaded;
	}
	return Cached.Get();
}
