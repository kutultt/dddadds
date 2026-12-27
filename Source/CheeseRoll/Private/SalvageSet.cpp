#include "SalvageSet.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ASalvageSet::ASalvageSet()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Tube(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Shapes={Cube.Object,Tube.Object,Ball.Object};
}
USceneComponent* ASalvageSet::Group(FVector At)
{
	auto* Part=NewObject<USceneComponent>(this);
	Part->SetupAttachment(RootComponent);
	Part->SetRelativeLocation(At);
	Part->RegisterComponent();
	return Part;
}
UStaticMeshComponent* ASalvageSet::Piece(int32 Shape,FVector At,FVector Size,uint32 Color,FRotator Rot,float Glow,USceneComponent* Parent)
{
	auto* Part=NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(Parent?Parent:RootComponent.Get());
	Part->SetStaticMesh(Shapes[Shape]);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetRelativeTransform(FTransform(Rot,At,Size*.01));
	const uint64 Key=Color+((uint64)FMath::RoundToInt(Glow*1000.f)<<32);
	auto& Mat=Palette.FindOrAdd(Key);
	if (!Mat)
	{
		// Loading only for live actors leaves the graph editable by the material commandlet.
		if (!Paint) Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Meadow/M_Salvage.M_Salvage"));
		if (!Paint) { Part->RegisterComponent(); return Part; }
		Mat=UMaterialInstanceDynamic::Create(Paint,this);
		Mat->SetVectorParameterValue(TEXT("Paint"),FLinearColor(FColor(Color>>16,Color>>8,Color)));
		Mat->SetScalarParameterValue(TEXT("Light"),Glow);
	}
	Part->SetMaterial(0,Mat);
	Part->RegisterComponent();
	return Part;
}
UPointLightComponent* ASalvageSet::Lamp(FVector At,uint32 Color,float Power,float Radius)
{
	auto* Part=NewObject<UPointLightComponent>(this);
	Part->SetupAttachment(RootComponent);
	Part->SetRelativeLocation(At);
	Part->SetLightColor(FLinearColor(FColor(Color>>16,Color>>8,Color)));
	Part->SetCastShadows(false);
	Part->SetAttenuationRadius(Radius);
	Part->SetIntensity(Power);
	Part->RegisterComponent();
	return Part;
}
void ASalvageSet::Guard(FVector At,FVector Size)
{
	auto* Box=NewObject<UBoxComponent>(this);
	Box->SetupAttachment(RootComponent);
	Box->SetRelativeLocation(At);
	Box->SetBoxExtent(Size*.5);
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Box->RegisterComponent();
}