#include "CheeseMouse.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "CheeseRiderPawn.h"

ACheeseMouse::ACheeseMouse()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	MouseMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("MouseMesh"));
	MouseMesh->SetupAttachment(SceneRoot);
	MouseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MouseMesh->SetBoundsScale(1.25f);

	HatComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SantaHat"));
	JacketComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NJacket"));
	PantsComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NPants"));
	for (USkeletalMeshComponent* Part : {HatComp.Get(), JacketComp.Get(), PantsComp.Get()})
	{
		Part->SetupAttachment(MouseMesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->bUseAttachParentBound = true;
		Part->SetVisibility(false);
	}
}

void ACheeseMouse::BeginPlay()
{
	Super::BeginPlay();
	LoadMeshes();
}

void ACheeseMouse::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (ACheeseRiderPawn* Rider = Cast<ACheeseRiderPawn>(GetOwner()))
	{
		Rider->UpdateRiderVisuals(DeltaTime);
	}
}

void ACheeseMouse::LoadMeshes()
{
	if (MouseMesh->GetSkinnedAsset()) return;
	auto* Body = LoadObject<USkeletalMesh>(nullptr, CheeseRollMeshPaths::Mouse);
	if (!Body) return;
	HatComp->SetSkinnedAssetAndUpdate(LoadObject<USkeletalMesh>(nullptr, CheeseRollMeshPaths::SkinSantaHat));
	JacketComp->SetSkinnedAssetAndUpdate(LoadObject<USkeletalMesh>(nullptr, CheeseRollMeshPaths::SkinNJacket));
	PantsComp->SetSkinnedAssetAndUpdate(LoadObject<USkeletalMesh>(nullptr, CheeseRollMeshPaths::SkinNPants));
	MouseMesh->SetSkinnedAssetAndUpdate(Body);
	Gait.Bind(*MouseMesh);
	for (USkeletalMeshComponent* Part : {HatComp.Get(), JacketComp.Get(), PantsComp.Get()})
	{
		Part->SetLeaderPoseComponent(MouseMesh, true);
	}
}

void ACheeseMouse::SetEquippedSkins(const TArray<ECheeseSkin>& InSkins)
{
	LoadMeshes();
	HatComp->SetVisibility(InSkins.Contains(ECheeseSkin::SantaHat));
	JacketComp->SetVisibility(InSkins.Contains(ECheeseSkin::NJacket));
	PantsComp->SetVisibility(InSkins.Contains(ECheeseSkin::NPants));
}

void ACheeseMouse::UpdateGait(float DeltaTime, float Travel, const FVector& Velocity, bool bGrounded, float Charge, float StandHeight, float Tilt, float PitchLean, bool bWalking, float LieDown)
{
	Gait.Update(*MouseMesh, DeltaTime, Travel, Velocity, bGrounded, Charge, StandHeight, Tilt, PitchLean, bWalking, LieDown);
}
