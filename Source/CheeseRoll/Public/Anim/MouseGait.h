#pragma once

#include "CoreMinimal.h"

class UPoseableMeshComponent;

/** Poses the shared Pip/Sugar skeleton in the wheel's heading frame (cm, +X forward). */
class FMouseGait
{
public:
	void Bind(UPoseableMeshComponent& Mesh);
	void Reset();
	void SetActing(int32 Beat, float Sec, bool bSniff)
	{
		ActingBeat=Beat;
		ActingTime=Sec;
		bScent=bSniff;
	}
	void SetPuzzlePose(bool bWeight, bool bChewing, bool bCarrying);
	void Update(UPoseableMeshComponent& Mesh, float Dt, float Travel, const FVector& Velocity,
		bool bGrounded, float Charge, float StandHeight, float Tilt,
		float PitchLean = 0.f, bool bWalking = false, float LieDown = 0.f);

private:
	struct FSide
	{
		int32 Thigh, Shin, Paw, Arm, Forearm, Ear;
	};
	FSide Sides[2]{};
	int32 Pelvis = INDEX_NONE, Chest = INDEX_NONE, Head = INDEX_NONE;
	int32 Tail[3]{};
	TArray<FTransform> Rest, Pose;
	float Phase = 0.f;
	float Effort = 0.f;
	float Air = 0.f;
	float Crouch = 0.f;
	float Time = 0.f;
	float FlightTime = 0.f;
	float RecoveryTime = 0.f;
	float Impact = 0.f;
	float LastVertical = 0.f;
	enum class ETask : uint8 { Free, Weight, Gnaw, Battery };
	ETask Task = ETask::Free;
	float Brace = 0.f;
	float Chew = 0.f;
	float Carry = 0.f;
	int32 ActingBeat = 0;
	float ActingTime = 0.f;
	float IdleSeconds = 0.f;
	float Scent = 0.f;
	float Groom = 0.f;
	bool bScent = false;

	void SolveLeg(const FSide& Side, const FVector& Hip, const FVector& Ankle, const FQuat& FootRotation);
	void PlaceHand(const FSide& Side, float Sign, const FVector& TargetPalm, float Grip);
};
