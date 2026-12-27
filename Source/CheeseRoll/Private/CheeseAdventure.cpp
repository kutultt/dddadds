#include "CheeseRiderPawn.h"
#include "CheeseMouse.h"
#include "DepthSave.h"
#include "GlowScout.h"
#include "BottomRoom.h"
#include "CGGameState.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
	constexpr float ChaseDuration = 15.f;
	constexpr float FallDuration = 6.5f;
	constexpr float WakeDuration = 9.5f;
	constexpr float MountDuration = .6f;
	constexpr float RimHeight = 10283.f;
	const FVector WakeSpot = FVector(33150.,0.,70.);
}

void ACheeseRiderPawn::SetRolling(bool bEnable)
{
	if (bEnable == CapsuleComp->IsSimulatingPhysics()) return;
	if (!bEnable)
	{
		CapsuleComp->SetSimulatePhysics(false);
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorRotation(FRotator::ZeroRotator, ETeleportType::TeleportPhysics);
	}
	else
	{
		CapsuleComp->SetCollisionProfileName(TEXT("Pawn"));
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		CapsuleComp->SetSimulatePhysics(true);
	}
}

void ACheeseRiderPawn::BeginAdventure(bool bResume)
{
	if (bPlayedIntro || !GetRunState() || !GetRunState()->IsScrapyard()) return;
	bPlayedIntro = true;
	SetRolling(false);
	CheeseMeshComp->SetAbsolute(true,true,false);
	#if WITH_EDITOR
	if (FParse::Value(FCommandLine::Get(),TEXT("PipRoom="),TestRoom) && TestRoom>=1 && TestRoom<=3)
	{
		StartWalk(1);
		return;
	}
	TestRoom=0;
#endif
	UDepthSave* File=bResume ? UDepthSave::Read() : nullptr;
	if (File) RestoreDepths(*File);
	else { SetBeat(1); SaveDepths(); }
	if (IsOnFoot()) TickAdventure(0.f);
}

void ACheeseRiderPawn::SetBeat(int32 Beat)
{
	StoryBeat = Beat;
	BeatTime = FadeAlpha = 0.f;
	StoryVelocity = FVector::ZeroVector;
	if (Beat == 4) StartWalk(1);
	if (Beat == 3)
	{
		FadeAlpha=1.f;
		SetActorLocation(WakeSpot);
		FootYaw = 0.f;
		CheeseMeshComp->SetVisibility(false);
		if (MouseActor) MouseActor->ResetGait();
	}
	if (Beat == 5)
	{
		FootStart=GetActorLocation();
		if (Scout) Scout->SetActorHiddenInGame(true);
	}
	if (Beat == 0)
	{
		Chapter=4;
		if (MouseActor) MouseActor->SetActing(0,0,false);
		CheeseMeshComp->SetVisibility(true);
		CheeseMeshComp->SetAbsolute(false,true,false);
		CheeseMeshComp->SetRelativeLocation(FVector::ZeroVector);
		TeleportTo(GetRunState()->GetStart());
		SaveDepths();
	}
}

void ACheeseRiderPawn::TickAdventure(float Dt)
{
	BeatTime += Dt;
	const FVector Before = GetActorLocation();
	if (StoryBeat==8) { RollIntoLight(Dt); return; }
	if (StoryBeat == 1 || StoryBeat == 2)
	{
		// Catch up in a wide arc, hurdle the buckled conduit, then jump off the lip.
		const bool Falling=StoryBeat==2;
		const double T=Falling?ChaseDuration+BeatTime:BeatTime;
		const double Fall=FMath::Max(0.,T-ChaseDuration);
		const double Run=FMath::Max(0.,T-1.7);
		const double Dist=475.*((Run<1.2?Run*Run/2.4:Run-.6)-12.7);
		const double Weave=FMath::SmoothStep(1.5,4.,T)*(1.-FMath::SmoothStep(11.,15.,T));
		const double X=-24520.+Weave*(129.*FMath::Sin(T*1.47)+43.*FMath::Sin(T*2.04));
		const double Jump=FMath::Clamp((T-7.52)/.96,0.,1.);
		const double Lift=4.*Jump*(1.-Jump)*109. + Fall*(344.-316.*Fall);
		const double Offset=210.+303.*FMath::SmoothStep(0.,2.1,T)-221.*FMath::SmoothStep(4.,14.,T);
		const double Lead=Dist+Offset;
		const double H=RimHeight+220.;
		// Roll over the fallen conduit, then bounce once on the mud.
		const double Over=FMath::Clamp((Lead+3468.)/300.,0.,1.);
		const double Bounce=FMath::Clamp((Lead+3168.)/127.,0.,1.);
		const double Rise=74.*4.*Over*(1.-Over)+13.*4.*Bounce*(1.-Bounce);
		FVector At(X,-9970.+Dist,H+Lift);
		FVector Wheel(-24520.+77.*FMath::Sin(T*1.52),-9970.+Lead,H+Rise-283.*FMath::Square(FMath::Max(0.,Lead/475.)));
		FootYaw=90.f;
		if (Fall>=1.32)
		{
			// Match cut into the vertical flue. Keep the camera and rig off the playable spiral.
			const double U=(Fall-1.32)/(FallDuration-1.32);
			At=FVector(21100.+102.*FMath::Sin(5.8*U),-33000.+87.*FMath::Cos(7.3*U),7575.-3260.*U-3850.*U*U);
			Wheel=At+FVector(216.*FMath::Cos(9.*U),178.*FMath::Sin(U*6.),-261.-986.*U);
			FootYaw=90.+81.*FMath::Sin(6.*U);
		}
		const bool Cut=Dt<=0.f || (At-Before).SizeSquared()>1.e6;
		StoryVelocity=Cut ? FVector::ZeroVector : (At-Before)/Dt;
		if (!Falling && StoryVelocity.SizeSquared2D()>60.)
			FootYaw=StoryVelocity.Rotation().Yaw;
		SetActorLocation(At);
		CheeseMeshComp->SetWorldLocationAndRotation(Wheel,FRotator(0,90.+8.*FMath::Sin(1.52*T),7.*FMath::Cos(T*4.)).Quaternion()*
			FQuat(FVector::RightVector,Lead/WheelRadius));
		if (!Falling)
		{
			FadeAlpha=1.f-FMath::SmoothStep(0.f,.65f,BeatTime);
			if (BeatTime>=ChaseDuration) SetBeat(2);
		}
		else
		{
			FadeAlpha=FMath::SmoothStep(FallDuration-.46f,FallDuration,BeatTime);
			if (BeatTime>=FallDuration) SetBeat(3);
		}
	}
	else if (StoryBeat == 3)
	{
		FadeAlpha = 1.f-FMath::SmoothStep(.15f,1.16f,BeatTime);
		if (BeatTime >= WakeDuration) { SetBeat(4); FadeAlpha=0; }
	}
	else if (IsSearching()) Walk(Dt);
	else if (StoryBeat==5)
	{
		const float T=FMath::Min(BeatTime/MountDuration,1.f);
		const FVector Home=CheeseMeshComp->GetComponentLocation();
		const FVector Hop=FMath::Lerp(FootStart,Home+FVector::UpVector*(WheelRadius+MouseStandHeight),double(T))
			+ FVector::UpVector*(4.*145.*T*(1.-T));
		FootYaw=FMath::FixedTurn(FootYaw,0.f,480.f*Dt);
		StoryVelocity=(Hop-Before)/FMath::Max(Dt,.001f);
		SetActorLocation(Hop);
		CheeseMeshComp->SetWorldRotation(FRotator(0.,-35.*(1.-T),0.));
		FadeAlpha=FMath::SmoothStep(.52f,1.03f,BeatTime);
		if (BeatTime>=1.03f) { SetBeat(0); FadeAlpha=1.f; }
	}
}

void ACheeseRiderPawn::PoseOnFoot(float Dt)
{
	FRotator Facing(0.,FootYaw,0.);
	MouseActor->SetActing(StoryBeat,BeatTime,SniffTime>0.f);
	if (StoryBeat==8)
	{
		const float Speed=StoryVelocity.Size2D();
		MouseActor->SetActorLocationAndRotation(GetActorLocation()+FVector::UpVector*MouseStandHeight,Facing);
		MouseActor->UpdateGait(Dt,Speed,FVector(Speed,0,0),true,0,MouseStandHeight,0);
		return;
	}
	MouseActor->SetPuzzlePose(ActiveRoom && ActiveRoom->HasGrip(),ActiveRoom && ActiveRoom->Gnawing(),
		ActiveRoom && ActiveRoom->HasCell());
	const bool bFlying = (StoryBeat==1 && BeatTime>=7.52f && BeatTime<8.48f) || StoryBeat==2 || StoryBeat==5 || IsWalkingInAir();
	const float Lie = StoryBeat==3 ? 1.f-FMath::SmoothStep(2.6f,5.f,BeatTime) : 0.f;
	const float Gather = StoryBeat==1 ? FMath::SmoothStep(ChaseDuration-.38f,ChaseDuration,BeatTime) : 0.f;
	FVector Feet=GetActorLocation()-FVector::UpVector*70.;
	if (StoryBeat==2)
	{
		const double T=BeatTime;
		Facing.Pitch=-32.*FMath::SmoothStep(0.,1.28,T)-360.*FMath::SmoothStep(1.61,4.94,T)
			+52.*FMath::SmoothStep(4.94,6.41,T);
		Facing.Roll=24.*FMath::Sin(T*3.6)*FMath::SmoothStep(0.,1.32,T);
		Feet=GetActorLocation()-Facing.RotateVector(FVector(0,0,70));
	}
	MouseActor->SetActorLocationAndRotation(Feet,Facing);
	MouseActor->UpdateGait(Dt,StoryVelocity.Size2D(),Facing.UnrotateVector(StoryVelocity),
		!bFlying,Gather,MouseStandHeight,0.f,0.f,true,Lie);
}

void ACheeseRiderPawn::ReachRim()
{
	if (Chapter==5 || HasSlipped() || IsOnFoot()) return;
	SetRolling(false);
	Chapter=5;
	GetRunState()->StopClock();
	CheeseMeshComp->SetVisibility(true);
	CheeseMeshComp->SetAbsolute(false,true,false);
	CheeseMeshComp->SetRelativeLocation(FVector::ZeroVector);
	FootStart=GetActorLocation();
	FootYaw=0.f;
	bCharging=false;
	ChargeAlpha=0.f;
	Balance=FVector2D::ZeroVector;
	SetBeat(8);
	SaveDepths();
}

void ACheeseRiderPawn::RollIntoLight(float Dt)
{
	// In the first shot the wheel turns onto the pier. Pip turns back to face the pit.
	const float T=FMath::Min(BeatTime/8.7f,1.f);
	const float U=T*(1.36f+.28f*T-.64f*T*T);
	const FVector Before=GetActorLocation();
	const FVector Rim(0,-10468.,RimHeight+WheelRadius);
	const FVector Next=FMath::Lerp(FootStart,Rim,double(U));
	SetActorLocation(Next);
	StoryVelocity=(Next-Before)/FMath::Max(Dt,.001f);
	RollAngle=FMath::Fmod(RollAngle+FVector::Dist2D(Before,Next)/WheelRadius,2.f*PI);
	CheeseMeshComp->SetWorldRotation(FRotator(0,-90.,0).Quaternion()*FQuat(FVector::RightVector,RollAngle));
	FootYaw=-90.f+180.f*FMath::SmoothStep(8.65f,10.1f,BeatTime);
	if (BeatTime>=15.f) GetRunState()->NotifyFinished();
}
