
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChunkManager.generated.h"

class UChunkObstacleSet;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class PROYECTSURVIVAL_API AChunkManager : public AActor
{
	GENERATED_BODY()

public:
	AChunkManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UChunkObstacleSet> ObstacleSet;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMesh> GroundMesh;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UMaterialInterface> GroundMaterial;

	UPROPERTY(EditAnywhere)
	float ChunkSize = 3000.f;

	UPROPERTY(EditAnywhere)
	int32 LoadRadius = 2;

	UPROPERTY(EditAnywhere)
	int32 UnloadPadding = 1;

	UPROPERTY(EditAnywhere)
	int32 WorldSeed = 12345;

	UPROPERTY(EditAnywhere)
	float SafeRadius = 400.f;

	UPROPERTY(EditAnywhere)
	int32 ChunksPerTick = 1;

private:

	using FChunkComps =
		TArray<TPair<int32, UInstancedStaticMeshComponent*>>;

	void BuildChunk(const FIntPoint& Coord);

	void ReleaseChunk(FChunkComps& Comps);

	UInstancedStaticMeshComponent* AcquireComp(int32 TypeIndex);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Floor;

	TMap<FIntPoint, FChunkComps> Loaded;

	TMap<int32, TArray<UInstancedStaticMeshComponent*>> Pools;
};
