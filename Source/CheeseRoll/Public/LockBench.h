#pragma once

#include "SalvageSet.h"
#include "LockBench.generated.h"

/** A gate interlock. The walker supplies local coordinates in centimetres and owns the door. */
UCLASS()
class ALockBench : public ASalvageSet
{
	GENERATED_BODY()
public:
	void Build(int32 Kind, bool Hard);
	virtual void Reset() override;
	void Advance(float Dt, FVector LocalFeet);
	void Use(FVector LocalFeet);
	bool Solved() const { return bComplete; }
	FString Action() const;
	FString Hint() const;

private:
	enum { Relay=1, Pump=2, Crane=3 };
	int32 Mode=0, Pad=-1, Progress=0, GaugeMask=0;
	bool bSecond=false, bComplete=false, bLatched=false;
	float Elapsed=0, Flash=0, LowerTime=-1;
	double StopAt=0, ReturnFrom=0;
	float ReturnTime=0.f;
	TArray<int32> Pattern;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Highlights;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pedals;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Steps;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Needles;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Cargo;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pawls;
	UPROPERTY() TObjectPtr<USceneComponent> Magnet;
	UPROPERTY() TObjectPtr<USceneComponent> Carriage;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chain;
	UPROPERTY() TObjectPtr<USceneComponent> Fault;
	UPROPERTY() TObjectPtr<USceneComponent> Ready;
	UPROPERTY() TObjectPtr<USceneComponent> Aim;
	int32 Select(FVector LocalFeet) const;
	int32 Target() const { return bSecond && Progress==0 ? 1 : 0; }
	double TrolleyY() const;
	void Refresh();
	void Frame();
	void Pedal(int32 Index);
	void SignalBoard();
	void Pipes();
	void Hoist();
};
