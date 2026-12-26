#include "CheeseMouse.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/Paths.h"

namespace
{
	/** Загружает /Game/Models/<Name>.<Name>; если ассет ещё не импортирован — тихо nullptr. */
	UStaticMesh* LoadModelMesh(const TCHAR* AssetName)
	{
		const FString AssetPath = FPaths::ProjectContentDir() / FString::Printf(TEXT("Models/%s.uasset"), AssetName);
		if (!FPaths::FileExists(AssetPath))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CheeseMouse] Модель не найдена: %s (импортируйте FBX через editor-python)"), AssetName);
			return nullptr;
		}
		const FString ObjPath = FString::Printf(TEXT("/Game/Models/%s.%s"), AssetName, AssetName);
		return Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, *ObjPath));
	}
}

ACheeseMouse::ACheeseMouse()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	MouseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MouseMesh"));
	MouseMesh->SetupAttachment(SceneRoot);
	MouseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HatComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SantaHat"));
	HatComp->SetupAttachment(SceneRoot);
	HatComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HatComp->SetVisibility(false);

	JacketComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NJacket"));
	JacketComp->SetupAttachment(SceneRoot);
	JacketComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	JacketComp->SetVisibility(false);

	PantsComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NPants"));
	PantsComp->SetupAttachment(SceneRoot);
	PantsComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Импорт FBX вышел осями Blender==UE: мышь в моделях смотрит вдоль -Y (нос/хвост
	// по Y), а по маппингу (mapping.md §1) она должна смотреть +X (вперёд по трассе).
	// Доворачиваем все четыре компонента одинаково на yaw+90 (-Y -> +X), чтобы
	// скины (шапка/куртка/штаны) остались совмещены с телом.
	const FRotator FaceForward(0.f, 90.f, 0.f);
	MouseMesh->SetRelativeRotation(FaceForward);
	HatComp->SetRelativeRotation(FaceForward);
	JacketComp->SetRelativeRotation(FaceForward);
	PantsComp->SetRelativeRotation(FaceForward);
	PantsComp->SetVisibility(false);
}

void ACheeseMouse::BeginPlay()
{
	Super::BeginPlay();
	LoadMeshes();
}

void ACheeseMouse::LoadMeshes()
{
	if (!BaseMouseMesh)
	{
		BaseMouseMesh = LoadModelMesh(TEXT("mouse"));
		if (BaseMouseMesh && !MouseMesh->GetStaticMesh())
		{
			MouseMesh->SetStaticMesh(BaseMouseMesh);
		}
	}

	if (!WhiteMouseMesh)
	{
		WhiteMouseMesh = LoadModelMesh(TEXT("skin_white"));
	}
	if (!HatMesh)
	{
		HatMesh = LoadModelMesh(TEXT("skin_santa_hat"));
		if (HatMesh)
		{
			HatComp->SetStaticMesh(HatMesh);
		}
	}
	if (!JacketMesh)
	{
		JacketMesh = LoadModelMesh(TEXT("skin_njacket"));
		if (JacketMesh)
		{
			JacketComp->SetStaticMesh(JacketMesh);
		}
	}
	if (!PantsMesh)
	{
		PantsMesh = LoadModelMesh(TEXT("skin_npants"));
		if (PantsMesh)
		{
			PantsComp->SetStaticMesh(PantsMesh);
		}
	}
}

void ACheeseMouse::SetEquippedSkins(const TArray<ECheeseSkin>& InSkins)
{
	LoadMeshes();

	const bool bWhite = InSkins.Contains(ECheeseSkin::White);
	const bool bHat = InSkins.Contains(ECheeseSkin::SantaHat);
	const bool bJacket = InSkins.Contains(ECheeseSkin::NJacket);
	const bool bPants = InSkins.Contains(ECheeseSkin::NPants);

	// White заменяет весь меш мыши (мех белый); глаза/нос в модели остались тёмными — лицо читается.
	if (MouseMesh)
	{
		UStaticMesh* Target = bWhite ? WhiteMouseMesh : BaseMouseMesh;
		if (!Target)
		{
			Target = BaseMouseMesh ? BaseMouseMesh : WhiteMouseMesh;
		}
		MouseMesh->SetStaticMesh(Target);
	}

	HatComp->SetVisibility(bHat);
	JacketComp->SetVisibility(bJacket);
	PantsComp->SetVisibility(bPants);
}
