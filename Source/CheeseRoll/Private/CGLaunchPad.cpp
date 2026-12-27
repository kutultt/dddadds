#include "CGLaunchPad.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

ACGLaunchPad::ACGLaunchPad()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Static);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetMobility(EComponentMobility::Static);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(RootComponent);
	Surface->SetMobility(EComponentMobility::Movable);
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Landing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Landing"));
	Landing->SetupAttachment(RootComponent);
	Landing->SetMobility(EComponentMobility::Static);
	Landing->SetCollisionProfileName(TEXT("BlockAll"));
	Landing->SetHiddenInGame(true);
	Landing->SetVisibility(false);
	Landing->SetCastShadow(false);
}

float ACGLaunchPad::Fire(float ImpactSpeed)
{
	SpringTime = 0.f;
	SetActorTickEnabled(true);
	// A toaster has a fixed spring. A firmer landing stretches the trampoline further.
	return LaunchSpeed + (bToaster ? 0.f : FMath::Clamp((ImpactSpeed - 560.f) * .13f, -38.f, 55.f));
}

void ACGLaunchPad::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SpringTime += DeltaTime;
	const float T = FMath::Min(SpringTime / (bToaster ? .76f : .62f), 1.f);
	if (bToaster)
	{
		const float Height = 128.f * FMath::Min(1.f, 4.7f*T) * (1.f - FMath::SmoothStep(.24f,1.f,T));
		Surface->SetRelativeLocation(FVector::UpVector * Height);
	}
	else
	{
		// The net is modelled 14 cm below its fixed rim. Deform around that rim.
		const float Stretch = 1.f + 2.1f*FMath::Sin(5.f*PI*T)*FMath::Exp(-4.5f*T)*(1.f-T);
		Surface->SetRelativeScale3D(FVector(1.,1.,Stretch));
	}

	if (T >= 1.f) SetActorTickEnabled(false);
}
