#pragma once
#include "SalvageSet.h"
#include "BottomRoom.generated.h"

class ADepthNode;

/** A local walking surface in centimetres. Uses the same update in the sandbox and the chapter. */
UCLASS()
class ABottomRoom : public ASalvageSet
{
	GENERATED_BODY()
public:
	enum { Ruler=1, Bridge=2, Blower=3 };
	void Build(int32 Which,ADepthNode* Exit);
	void ResetPuzzle(bool RestartClock);
	bool Contains(FVector World) const;
	FVector Start() const;
	FVector Local(FVector World) const { return World-GetActorLocation()-FVector(0,0,70); }
	void Use(FVector World,bool Pressed);
	void Jump(FVector World,double& ZSpeed);
	bool Step(float Dt,FVector& Feet,const FVector& Previous,double& ZSpeed,bool& Grounded,float& Yaw);
	void Display(FVector World,float Yaw,FString& Prompt,FString& Hint);
	bool HasGrip() const { return Grip; }
	bool Gnawing() const { return Chew; }
	bool HasCell() const { return Carry; }
	bool Solved() const { return Complete; }
	bool SetUp() const;
	double Ground(FVector P) const;
private:
	int32 Kind=0;
	UPROPERTY() TObjectPtr<ADepthNode> Gate;
	UPROPERTY() TObjectPtr<USceneComponent> Device;
	UPROPERTY() TObjectPtr<USceneComponent> Box;
	UPROPERTY() TObjectPtr<USceneComponent> Battery;
	UPROPERTY() TObjectPtr<USceneComponent> Cord;
	UPROPERTY() TObjectPtr<USceneComponent> Blades;
	UPROPERTY() TObjectPtr<USceneComponent> Air;
	UPROPERTY() TObjectPtr<USceneComponent> Status;
	UPROPERTY() TObjectPtr<USceneComponent> Powered;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ramp;
	float Elapsed=0, Angle=0, Bite=0, Swing=0, Spin=0;
	double Weight=-433;
	FVector Cell;
	bool Grip=false, Chew=false, Carry=false, Plugged=false, Wind=false, Complete=false;
	const TCHAR* Action(FVector P) const;
	void Mechanism();
	void MakeRuler();
	void MakeDoor();
	void MakeFan();
	void Arrow(FVector Top,uint32 Ink,USceneComponent* Parent);
};