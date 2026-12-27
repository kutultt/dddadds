#include "DepthNode.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

ADepthNode::ADepthNode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Pivot")));
	Model=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(RootComponent);
	Model->SetCollisionProfileName(TEXT("NoCollision"));
}

void ADepthNode::BeginPlay()
{
	Super::BeginPlay();
	if (Kind=="Door")
	{
		// Keep one continuous barrier even where the visible grate has gaps.
		UBoxComponent* Gate=NewObject<UBoxComponent>(this);
		Gate->SetAbsolute(false,false,true);
		Gate->SetupAttachment(Model);
		Gate->SetBoxExtent(FVector(34.,FMath::Max(50.,Model->Bounds.BoxExtent.Y),292.));
		Gate->SetCollisionProfileName(TEXT("BlockAll"));
		Gate->RegisterComponent();
		Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

}

FVector ADepthNode::Contact() const
{
	return GetActorLocation();
}

void ADepthNode::CloseGate()
{
	if (Kind!="Door") return;
	SetActorTickEnabled(false);
	bUsed=false;
	Progress=0;
	Model->SetRelativeLocation(FVector::ZeroVector);
}

void ADepthNode::Activate()
{
	if (bUsed) return;
	bUsed=true;
	if (Kind=="Door" || Kind=="Valve") SetActorTickEnabled(true);
}

void ADepthNode::Tick(float Dt)
{
	Super::Tick(Dt);
	Progress=FMath::Min(1.f,Progress+Dt/1.15f);
	const float U=FMath::SmoothStep(0.f,1.f,Progress);
	if (Kind=="Door") Model->SetRelativeLocation(FVector(0,0,690.*U));
	else if (Kind=="Valve") Model->SetRelativeRotation(FRotator(0,0,420.f*U));
	if (Progress>=1.f) SetActorTickEnabled(false);
}
