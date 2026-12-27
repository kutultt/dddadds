#pragma once

#include "SalvageSet.h"
#include "BottomCrossing.generated.h"

/** Short, retryable obstacles on the walking route. Local distances are in cm. */
UCLASS()
class ABottomCrossing : public ASalvageSet
{
	GENERATED_BODY()
public:
	enum { Lids=1, Tin=2, Plank=3 };
	void Build(int32 Kind);
	virtual void Reset() override;
	FVector Start() const;
	bool Step(float Dt,FVector& P,const FVector& Prev,double& ZSpeed,bool& Grounded);

private:
	static constexpr double Deck=124.;
	static constexpr double Back=-380.;
	static constexpr double Front=340.;
	static constexpr double Hinge=-20.;
	static constexpr double TinStart=-309.;
	static constexpr double TinStop=28.;
	static constexpr double TinHeight=68.;
	static constexpr double Shelf=141.;
	static constexpr double Face=110.;
	static constexpr double LidRadius=82.;

	int32 Type=0;
	double Clock=0, TinX=TinStart, Slope=0, Rock=0, RockRate=0;
	FVector LidCenter[3];
	double Dip[3]={};
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Floats;
	UPROPERTY() TObjectPtr<USceneComponent> TinBody;
	UPROPERTY() TObjectPtr<USceneComponent> Indicator;
	UPROPERTY() TObjectPtr<USceneComponent> Timber;

	void AnimateLids(double Dt,FVector Feet,bool Loaded);
	void AnimatePlank(double Dt,FVector& P,FVector Feet,bool Loaded);
	void MoveTin(double Dt,FVector& P,FVector Feet,bool Loaded);
	double Surface(FVector P) const;
	void BuildBank();
	void BuildTin();
	void BuildPlank();
	void BuildLids();
};