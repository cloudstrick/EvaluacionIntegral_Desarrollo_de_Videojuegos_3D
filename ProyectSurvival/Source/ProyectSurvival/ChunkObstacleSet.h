#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ChunkObstacleSet.generated.h"

USTRUCT(BlueprintType)
struct FObstacleType
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UMaterialInterface> MaterialOverride;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float Weight = 1.f;

	UPROPERTY(EditAnywhere)
	FVector2D ScaleRange = FVector2D(0.8f, 1.2f);

	UPROPERTY(EditAnywhere)
	bool bBlocksMovement = true;
};

UCLASS(BlueprintType)
class PROYECTSURVIVAL_API UChunkObstacleSet : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	TArray<FObstacleType> Types;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	int32 CellsPerSide = 6;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0", ClampMax = "1"))
	float CellFillChance = 0.35f;
};