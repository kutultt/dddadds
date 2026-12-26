#include "Anim/ConfettiBurstComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/UnrealMathUtility.h"

AConfettiPiece::AConfettiPiece()
{
	// Кусочек не тикает сам: кинематическая интеграция — в UConfettiBurstComponent::TickComponent.
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConfettiMesh"));
	RootComponent = Mesh;

	// Движение кинематическое (Unity: коллайдер удаляется) — физiku не затрагиваем.
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetGenerateOverlapEvents(false);
}

UConfettiBurstComponent::UConfettiBurstComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// «Bumped ticks»: кинематические дельты применяются после движения/физики сцены.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UConfettiBurstComponent::BeginPlay()
{
	Super::BeginPlay();

	EnsurePool();
}

void UConfettiBurstComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Уборка: actor'ы пула уничтожаются вместе с компонентом (в Unity GameObject'ы
	// и клоны материалов уничтожаются вместе со сценой/OnDestroy).
	for (const TObjectPtr<AConfettiPiece>& Piece : Pool)
	{
		if (Piece)
		{
			Piece->Destroy();
		}
	}
	Pool.Empty();
	ColorMaterials.Empty();

	Super::EndPlay(EndPlayReason);
}

void UConfettiBurstComponent::TriggerBurst(FVector Location, int32 Count)
{
	// Аналог Unity Burst(): пустые цвета/нулевое количество — выходим.
	if (Colors.Num() == 0)
	{
		return;
	}

	const int32 Requested = (Count < 0) ? BurstCount : Count;
	if (Requested <= 0)
	{
		return;
	}

	// Ленивая инициализация пула (вызов до BeginPlay / после добавления компонента в рантайме).
	if (Pool.Num() == 0)
	{
		EnsurePool();
	}

	// Лимит частиц: одновременно не больше MaxPoolSize кусочков.
	const int32 ToSpawn = FMath::Min(Requested, MaxPoolSize);
	int32 Activated = 0;
	for (int32 i = 0; i < Pool.Num() && Activated < ToSpawn; ++i)
	{
		AConfettiPiece* Piece = Pool[i];
		if (Piece && !Piece->bActive)
		{
			ActivatePiece(Piece, Location);
			++Activated;
		}
	}
}

void UConfettiBurstComponent::EnsurePool()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Меш кубика (Unity-аналог GameObject.CreatePrimitive(PrimitiveType.Cube)).
	if (!CubeMesh)
	{
		CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!CubeMesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("[ConfettiBurst] Не удалось загрузить меш /Engine/BasicShapes/Cube — взрыв отключён."));
			return;
		}
	}

	// Динамические материалы по одному на цвет (Unity-аналог: клон материала + mat.color).
	if (ColorMaterials.Num() == 0 && Colors.Num() > 0)
	{
		UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (BaseMaterial)
		{
			for (const FLinearColor& Color : Colors)
			{
				UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(BaseMaterial, this);
				if (Mid)
				{
					Mid->SetVectorParameterValue(ColorParameterName, Color);
					ColorMaterials.Add(Mid);
				}
			}
		}
		if (ColorMaterials.Num() == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("[ConfettiBurst] Не удалось создать динамические материалы — конфетти будет белым."));
		}
	}

	// Пул actor'ов (создаются один раз, переиспользуются — нет аллокаций в тике).
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	while (Pool.Num() < MaxPoolSize)
	{
		AConfettiPiece* Piece = World->SpawnActor<AConfettiPiece>(
			AConfettiPiece::StaticClass(), FTransform::Identity, SpawnParams);
		if (!Piece)
		{
			break;
		}

		Piece->SetActorHiddenInGame(true);
		Pool.Add(Piece);
	}
}

void UConfettiBurstComponent::ActivatePiece(AConfettiPiece* Piece, const FVector& Origin)
{
	if (!Piece)
	{
		return;
	}

	// Точка появления: origin + случайный разлёт (Unity: Random.Range(-spread, spread) по X/Z,
	// burstHeight + Random.Range(-0.05, 0.1) по Y; в см: -5..10).
	const FVector SpawnPos = Origin + FVector(
		FMath::FRandRange(-Spread, Spread),
		BurstHeight + FMath::FRandRange(-5.0f, 10.0f),
		FMath::FRandRange(-Spread, Spread));

	Piece->SetActorLocation(SpawnPos);
	Piece->SetActorScale3D(FVector(PieceSize));

	// Скорость: в стороны ±SideSpeed, вверх UpSpeed × rand 0.6..1.3 (Unity).
	Piece->Velocity = FVector(
		FMath::FRandRange(-SideSpeed, SideSpeed),
		UpSpeed * FMath::FRandRange(0.6f, 1.3f),
		FMath::FRandRange(-SideSpeed, SideSpeed));

	// Кувыркание: ±360°/с по каждой оси (Unity: spin = Random.Range(-360, 360) по осям).
	Piece->SpinRate = FVector(
		FMath::FRandRange(-360.0f, 360.0f),
		FMath::FRandRange(-360.0f, 360.0f),
		FMath::FRandRange(-360.0f, 360.0f));

	// Случайный цвет из пула динамических материалов (Unity: mat.color = colors[rand]).
	if (Piece->Mesh && ColorMaterials.Num() > 0)
	{
		const int32 ColorIndex = FMath::RandRange(0, ColorMaterials.Num() - 1);
		Piece->Mesh->SetMaterial(0, ColorMaterials[ColorIndex]);
	}

	Piece->Age = 0.0f;
	Piece->bActive = true;
	Piece->SetActorHiddenInGame(false);
}

void UConfettiBurstComponent::DeactivatePiece(AConfettiPiece* Piece)
{
	if (!Piece)
	{
		return;
	}

	Piece->bActive = false;
	Piece->SetActorHiddenInGame(true);
}

void UConfettiBurstComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Кинематическая интеграция кусочков (в тике нет аллокаций — только арифметика и SetActor*).
	for (const TObjectPtr<AConfettiPiece>& PiecePtr : Pool)
	{
		AConfettiPiece* Piece = PiecePtr;
		if (!Piece || !Piece->bActive)
		{
			continue;
		}

		Piece->Age += DeltaTime;

		if (Piece->Age >= LifeTime)
		{
			DeactivatePiece(Piece);
			continue;
		}

		// «Конфетная» гравитация (меньше обычной — парение).
		Piece->Velocity.Z -= Gravity * DeltaTime;

		Piece->SetActorLocation(Piece->GetActorLocation() + Piece->Velocity * DeltaTime);

		// Кувыркание в мировых осях (Unity: tf.Rotate(spin * dt, Space.World)).
		Piece->AddActorWorldRotation(FRotator(
			Piece->SpinRate.X * DeltaTime,
			Piece->SpinRate.Y * DeltaTime,
			Piece->SpinRate.Z * DeltaTime));

		// Усадка в конце жизни (Unity: scale × Clamp01(left / fadeTime)).
		const float Left = LifeTime - Piece->Age;
		if (FadeTime > 0.0f && Left < FadeTime)
		{
			const float Scale = PieceSize * FMath::Clamp(Left / FadeTime, 0.0f, 1.0f);
			Piece->SetActorScale3D(FVector(Scale));
		}
	}
}
