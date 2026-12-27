#include "CGWardrobePickup.h"
#include "CheeseRiderPawn.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "UI/CheeseRollUIManager.h"

ACGWardrobePickup::ACGWardrobePickup()
{
	PrimaryActorTick.bCanEverTick = true;
	PickupZone = CreateDefaultSubobject<USphereComponent>(TEXT("PickupZone"));
	SetRootComponent(PickupZone);
	PickupZone->InitSphereRadius(41.f);
	PickupZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	Ring->SetupAttachment(PickupZone);
	Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Prize = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Prize"));
	Prize->SetupAttachment(Ring);
	Prize->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACGWardrobePickup::BeginPlay()
{
	Super::BeginPlay();
	auto* UI = GetGameInstance()->GetSubsystem<UCheeseRollUIManager>();
	if (!UI || UI->HasSkin(SkinIndex))
	{
		Destroy();
		return;
	}
	OnActorBeginOverlap.AddDynamic(this, &ThisClass::Collect);
}

void ACGWardrobePickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Phase = GetWorld()->GetTimeSeconds() * 2.f + SkinIndex;
	Ring->SetRelativeLocationAndRotation(FVector(0, 0, 9.f * FMath::Sin(Phase)),
		FRotator(0.f, 26.f * FMath::Cos(Phase * .5f), 0.f));
}

void ACGWardrobePickup::Collect(AActor* Me, AActor* Other)
{
	const auto* Rider = Cast<ACheeseRiderPawn>(Other);
	if (Rider && !Rider->HasSlipped() && !Rider->IsOnFoot())
	{
		if (auto* UI = GetGameInstance()->GetSubsystem<UCheeseRollUIManager>())
		{
			UI->UnlockSkin(SkinIndex);
			Destroy();
		}
	}
}
