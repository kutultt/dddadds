#include "DepthSave.h"
#include "CheeseRiderPawn.h"
#include "CGGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"

UDepthSave* UDepthSave::Read()
{
	if (!UGameplayStatics::DoesSaveGameExist(Slot(),0)) return nullptr;
	UDepthSave* S=Cast<UDepthSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0));
	if (!S || S->Version!=1 || S->Chapter<0 || S->Chapter>5 || S->Falls<0 ||
		!FMath::IsFinite(S->Seconds) || !FMath::IsFinite(S->Peak)) return nullptr;
	if (S->bResumeWheel && (S->Location.ContainsNaN() || S->Location.Size2D()>13300 ||
		S->Location.Z < 35. || S->Location.Z>12000. || S->Velocity.ContainsNaN())) S->bResumeWheel=false;
	return S;
}

bool ACheeseRiderPawn::SaveDepths(bool bExact) const
{
	const auto* Run=GetRunState();
	if (TestRoom || !bPlayedIntro || !Run || !Run->IsScrapyard()) return false;
	auto* S=NewObject<UDepthSave>();
	S->Chapter=Chapter;
	S->Memories=MemoryMask;
	S->Falls=Run->GetFalls();
	S->Seconds=Run->GetElapsedTime();
	S->Peak=Run->GetBestHeightMeters();
	if (Chapter==4 && bExact)
	{
		S->bResumeWheel=true;
		S->Location=GetActorLocation();
		if (HasSlipped())
		{
			if (RemountTime>=0.f) S->Location=RemountPoint;
			else
			{
				S->Slip=SlipTime;
				S->Side=SlipSide;
				S->Velocity=SlipVelocity;
			}
		}
		else
		{
			S->Velocity=CapsuleComp->GetPhysicsLinearVelocity();
			S->Angular=CapsuleComp->GetPhysicsAngularVelocityInRadians();
			S->Balance=Balance;
			S->Rate=BalanceRate;
			S->Sway=SwayPhase;
			S->Edge=EdgeTime;
		}
	}
	const bool Ok=UGameplayStatics::SaveGameToSlot(S,UDepthSave::Slot(),0);
	if (!Ok) UE_LOG(LogTemp,Warning,TEXT("Could not write campaign save"));
	return Ok;
}

void ACheeseRiderPawn::SaveOnExit()
{
	if (!bExitWritten && Chapter==4 && bPlayedIntro)
		bExitWritten=SaveDepths(true);
}

void ACheeseRiderPawn::RestoreDepths(const UDepthSave& File)
{
	MemoryMask=File.Memories & 31;
	GetRunState()->RestoreRun(File.Falls,File.Seconds,File.Peak);
	if (File.Chapter==0) SetBeat(1);
	else if (File.Chapter<4) StartWalk(File.Chapter);
	else if (File.Chapter==5)
	{
		SetActorLocation(FVector(0,-6283.,10353.));
		ReachRim();
	}
	else
	{
		// Consume the previous exit position immediately. No menu can select
		// a former position after a fall, even if the program later crashes.
		SetBeat(0);
		if (!File.bResumeWheel) return;
		TeleportTo(File.Location);
		GetRunState()->UpdateGoalProgress(File.Location);
		if (File.Slip>=0.f)
		{
			SetRolling(false);
			SlipTime=File.Slip;
			SlipSide=File.Side;
			SlipVelocity=File.Velocity;
			bSlideGrounded=false;
			SlideTravel=0.f;
			return;
		}
		CapsuleComp->SetPhysicsLinearVelocity(File.Velocity);
		CapsuleComp->SetPhysicsAngularVelocityInRadians(File.Angular);
		const FVector Local=GetRunState()->GetRouteFrame(File.Location).UnrotateVector(File.Velocity);
		PriorSpeed=FVector2D(Local.Y,Local.X);
		Balance=File.Balance;
		BalanceRate=File.Rate;
		SwayPhase=File.Sway;
		EdgeTime=File.Edge;
	}
}
