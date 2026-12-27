#pragma once

#include "SalvageSet.h"
#include "ScrapRun.generated.h"

/** Local traversals over a scrap sorter, a cable shuttle or failing trapdoors. */
UCLASS()
class AScrapRun : public ASalvageSet
{
	GENERATED_BODY()
public:
	void Build(int32 Type, double HalfWidth, bool Hard);
	virtual void Reset() override;
	FVector Start() const;
	bool Step(float Dt, FVector& P, const FVector& Prev, double& ZSpeed, bool& Grounded);
	FVector Transport() const { return Carried; }

private:
	enum { Sorter=1, Shuttle=2, Hatch=3 };
	static constexpr double HeightOfDeck=128., Bank=398., Ramp=525., EndOfRamp=768.;
	static constexpr double Dock=232.;
	int32 Style=0;
	bool Narrow=false;
	FVector Carried=FVector::ZeroVector;
	FVector Cart=FVector::ZeroVector;
	double Phase=-1.;
	int32 Direction=1;
	double Delay[3]={};
	double Sink[3]={};
	bool Dead[3]={};
	UPROPERTY() TObjectPtr<USceneComponent> Carriage;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pulleys;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Panels;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Warnings;
	FVector Tread(int32 I) const;
	double FloorAt(FVector At) const;
	int32 OnHatch(FVector At) const;
	bool OnCart(FVector At) const;
	void MoveCart(double Dt, FVector& P, const FVector& Prev, bool Grounded);
	void DropPanels(double Dt, FVector Prev, bool Grounded);
	void Banks(double HalfWidth);
	void Press();
	void Hoist();
	void Shutters();
};
