#include "ChunkManager.h"
#include "ChunkObstacleSet.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"

AChunkManager::AChunkManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;

	USceneComponent* Root =
		CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SetRootComponent(Root);

	Ground =
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));

	Ground->SetupAttachment(Root);
	Ground->SetMobility(EComponentMobility::Movable);
	Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Floor =
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));

	Floor->SetupAttachment(Root);
	Floor->SetMobility(EComponentMobility::Movable);
	Floor->SetCollisionProfileName(TEXT("BlockAll"));
	Floor->SetVisibility(false);
}

void AChunkManager::BeginPlay()
{
	Super::BeginPlay();

	if (GroundMesh)
	{
		Ground->SetStaticMesh(GroundMesh);
		Floor->SetStaticMesh(GroundMesh);
	}

	if (GroundMaterial)
	{
		Ground->SetMaterial(0, GroundMaterial);
	}

	const float Span =
		(2 * (LoadRadius + UnloadPadding) + 1) * ChunkSize;

	Ground->SetWorldScale3D(
		FVector(Span / 100.f, Span / 100.f, 1.f)
	);

	Floor->SetWorldScale3D(
		FVector(20000.f, 20000.f, 1.f)
	);

	Ground->SetVisibility(true);
	Ground->SetHiddenInGame(false);
}

void AChunkManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Pawn =
		UGameplayStatics::GetPlayerPawn(this, 0);

	if (!Pawn)
	{
		return;
	}

	const FVector Loc = Pawn->GetActorLocation();

	Ground->SetWorldLocation(
		FVector(
			FMath::GridSnap(Loc.X, ChunkSize),
			FMath::GridSnap(Loc.Y, ChunkSize),
			GetActorLocation().Z
		)
	);

	const FIntPoint Cur(
		FMath::FloorToInt(Loc.X / ChunkSize),
		FMath::FloorToInt(Loc.Y / ChunkSize)
	);

	if (!ObstacleSet)
	{
		return;
	}

	const int32 KeepRadius = LoadRadius + UnloadPadding;

	for (auto It = Loaded.CreateIterator(); It; ++It)
	{
		const FIntPoint D = It.Key() - Cur;

		if (FMath::Max(
			FMath::Abs(D.X),
			FMath::Abs(D.Y)
		) > KeepRadius)
		{
			ReleaseChunk(It.Value());
			It.RemoveCurrent();
		}
	}

	TArray<FIntPoint> Missing;

	for (int32 DX = -LoadRadius; DX <= LoadRadius; ++DX)
	{
		for (int32 DY = -LoadRadius; DY <= LoadRadius; ++DY)
		{
			const FIntPoint C = Cur + FIntPoint(DX, DY);

			if (!Loaded.Contains(C))
			{
				Missing.Add(C);
			}
		}
	}

	Missing.Sort([&Cur](const FIntPoint& A, const FIntPoint& B)
		{
			return (A - Cur).SizeSquared() <
				(B - Cur).SizeSquared();
		});

	for (int32 i = 0;
		i < Missing.Num() && i < ChunksPerTick;
		++i)
	{
		BuildChunk(Missing[i]);
	}
}

void AChunkManager::BuildChunk(const FIntPoint& Coord)
{
	FChunkComps& Comps = Loaded.Add(Coord);

	const TArray<FObstacleType>& Types = ObstacleSet->Types;

	if (Types.IsEmpty())
	{
		return;
	}

	float TotalWeight = 0.f;

	for (const FObstacleType& T : Types)
	{
		TotalWeight += T.Mesh ? T.Weight : 0.f;
	}

	if (TotalWeight <= 0.f)
	{
		return;
	}

	FRandomStream Rng(
		static_cast<int32>(
			HashCombine(
				GetTypeHash(Coord),
				GetTypeHash(WorldSeed)
			)
			)
	);

	const int32 Cells = ObstacleSet->CellsPerSide;

	if (Cells <= 0)
	{
		return;
	}

	const float CellSize = ChunkSize / Cells;

	const FVector2D Origin(
		Coord.X * ChunkSize,
		Coord.Y * ChunkSize
	);

	const float Z = GetActorLocation().Z;

	TArray<TArray<FTransform>> Buckets;
	Buckets.SetNum(Types.Num());

	for (int32 CX = 0; CX < Cells; ++CX)
	{
		for (int32 CY = 0; CY < Cells; ++CY)
		{
			const float Fill = Rng.FRand();
			const float JX = Rng.FRandRange(0.15f, 0.85f);
			const float JY = Rng.FRandRange(0.15f, 0.85f);
			const float Pick = Rng.FRand() * TotalWeight;
			const float Yaw = Rng.FRandRange(0.f, 360.f);
			const float ScaleAlpha = Rng.FRand();

			if (Fill > ObstacleSet->CellFillChance)
			{
				continue;
			}

			const FVector2D P = Origin + FVector2D(
				(CX + JX) * CellSize,
				(CY + JY) * CellSize
			);

			if (P.Size() < SafeRadius)
			{
				continue;
			}

			float Acc = 0.f;
			int32 TypeIndex = INDEX_NONE;

			for (int32 i = 0; i < Types.Num(); ++i)
			{
				if (!Types[i].Mesh)
				{
					continue;
				}

				Acc += Types[i].Weight;
				TypeIndex = i;

				if (Pick <= Acc)
				{
					break;
				}
			}

			if (TypeIndex == INDEX_NONE)
			{
				continue;
			}

			const FVector2D SR = Types[TypeIndex].ScaleRange;

			const float ScaleValue = FMath::Lerp(
				SR.X,
				SR.Y,
				ScaleAlpha
			);

			Buckets[TypeIndex].Add(
				FTransform(
					FRotator(0.f, Yaw, 0.f),
					FVector(P.X, P.Y, Z),
					FVector(ScaleValue)
				)
			);
		}
	}

	for (int32 i = 0; i < Buckets.Num(); ++i)
	{
		if (Buckets[i].IsEmpty())
		{
			continue;
		}

		UInstancedStaticMeshComponent* Comp = AcquireComp(i);

		Comp->AddInstances(Buckets[i], false, true);

		Comps.Emplace(i, Comp);
	}
}

void AChunkManager::ReleaseChunk(FChunkComps& Comps)
{
	for (const TPair<int32, UInstancedStaticMeshComponent*>& Entry : Comps)
	{
		Entry.Value->ClearInstances();

		Pools.FindOrAdd(Entry.Key).Add(Entry.Value);
	}

	Comps.Reset();
}

UInstancedStaticMeshComponent* AChunkManager::AcquireComp(int32 TypeIndex)
{
	TArray<UInstancedStaticMeshComponent*>& Pool =
		Pools.FindOrAdd(TypeIndex);

	const FObstacleType& T = ObstacleSet->Types[TypeIndex];

	UInstancedStaticMeshComponent* Comp = nullptr;

	if (!Pool.IsEmpty())
	{
		Comp = Pool.Pop();
	}
	else
	{
		Comp = NewObject<UInstancedStaticMeshComponent>(this);

		Comp->SetupAttachment(GetRootComponent());
		Comp->RegisterComponent();
	}

	Comp->SetStaticMesh(T.Mesh);

	// Apply the per-type material, if one was set in the data asset.
	if (T.MaterialOverride)
	{
		Comp->SetMaterial(0, T.MaterialOverride);
	}

	Comp->SetCollisionProfileName(
		T.bBlocksMovement
		? TEXT("BlockAll")
		: TEXT("NoCollision")
	);

	Comp->SetCanEverAffectNavigation(false);

	return Comp;
}