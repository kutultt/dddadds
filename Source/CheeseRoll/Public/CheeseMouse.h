#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CheeseRollTypes.h"
#include "CheeseMouse.generated.h"

class UStaticMeshComponent;
class UStaticMesh;

/**
 * Визуальная мышь (порт mouseVisual из CheeseRider.cs + скины F5).
 * Отдельный актор: позицию/курс каждый тик задаёт ACheeseRiderPawn (аналог LateUpdate),
 * а компонент процедурной анимации (MouseRiderAnim) добавляет дельты вращения позже —
 * в группе тика TG_PostUpdateWork (см. mapping.md, риск №6).
 *
 * Скины: White заменяет весь меш мыши; шапка/куртка/штаны — отдельные меши-аксессуары
 * с тем же pivot (низ лап),attach к SceneRoot без смещений (решение координатора).
 */
UCLASS()
class ACheeseMouse : public AActor
{
	GENERATED_BODY()

public:
	ACheeseMouse();

	/** Надеть/сняать набор скинов (вызывает контроллер из профиля). */
	void SetEquippedSkins(const TArray<ECheeseSkin>& InSkins);

	/** Меши грузятся в BeginPlay (ассеты появляются после python-импорта); вызов повторять безопасно. */
	void LoadMeshes();

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "CheeseRoll")
	TObjectPtr<UStaticMeshComponent> MouseMesh;

protected:
	virtual void BeginPlay() override;

private:
	// Аксессуары (видимы только при надевании).
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HatComp;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> JacketComp;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PantsComp;

	// Базовый меш мыши (для снятия скина White).
	UPROPERTY()
	TObjectPtr<UStaticMesh> BaseMouseMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> WhiteMouseMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> HatMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> JacketMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> PantsMesh;
};
