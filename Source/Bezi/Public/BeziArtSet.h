#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BeziArtSet.generated.h"

class UStaticMesh;
class UMaterialInterface;
class USoundBase;
class UFont;
class UTexture2D;

/**
 * One data asset (/Game/Art/DA_Art) that hard-references every mesh, material, font and sound the game spawns
 * from code. /Game/Art is in DirectoriesToAlwaysCook, so whatever this asset points at is cooked for Wasm too.
 * Created and filled by Tools/Python/make_assets.py; nothing here needs hand-editing in the editor.
 */
UCLASS(BlueprintType)
class BEZI_API UBeziArtSet : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> Cube;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> Sphere;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> Cylinder;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> Cone;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> Plane;
	/** The courier: the Bezi mascot model (RawAssets/bezi_mascot.fbx, imported by Tools/Python/import_mascot_mesh.py). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meshes") TObjectPtr<UStaticMesh> MascotMesh;

	/** Lit material with vector param "Color" and scalar "Glow" (emissive multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials") TObjectPtr<UMaterialInterface> Solid;
	/** Unlit material with vector param "Color" and scalar "Glow" (glowing parts, blueprint grid lines). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials") TObjectPtr<UMaterialInterface> Glow;
	/** Unlit translucent material with vector param "Color" and scalar "Opacity" (ghost previews, gates). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials") TObjectPtr<UMaterialInterface> Ghost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TObjectPtr<UObject> Font;
	/** The Bezi mascot, recoloured orange (Branding/mascot-orange.png, imported by Tools/Python/import_mascot.py). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TObjectPtr<UTexture2D> Mascot;
	/** Tray icons keyed by part: arrow, phase, portal, shrink, echo (RawAssets/Icons, Tools/MakeIcons.ps1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TMap<FName, TObjectPtr<UTexture2D>> Icons;
	/** Work-order thumbnails in level order (RawAssets/Thumbs, Tools/MakeThumbs.ps1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI") TArray<TObjectPtr<UTexture2D>> LevelThumbs;

	/** Optional sounds keyed by name ("place", "run", "win", "fail", "portal", "flip", "click", ...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TMap<FName, TObjectPtr<USoundBase>> Sounds;

	static const TCHAR* AssetPath() { return TEXT("/Game/Art/DA_Art.DA_Art"); }
	static UBeziArtSet* Get();
};
