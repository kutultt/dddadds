#include "CheeseRiderPawn.h"
#include "CheeseMouse.h"
#include "CGGameState.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace RideBalance
{
	// Input and surface signs are expressed in the track frame, independent of camera yaw.
	constexpr float PushRight = .85f;
	constexpr float PushForward = .44f;
	constexpr float TurnLean = .19f;
	constexpr float AccelLean = -.72f;
	constexpr float SlopeLean = 1.44f;
	constexpr float Sway = .13f;
	constexpr float IceSway = .33f;
	constexpr float Bump = .31f;
	constexpr float SprintLean = .63f;
	constexpr float Spring = 14.f;
	constexpr float Damping = 4.85f;
	constexpr float EdgeGrace = .20f;
	constexpr float GrabWindow = .28f;
	constexpr float FadeOut = .36f;
	constexpr float FadeIn = .42f;
}

void ACheeseRiderPawn::UpdateBalance(float Dt)
{
	using namespace RideBalance;
	const FRotator Frame = GetRunState()->GetRouteFrame(GetActorLocation());
	const FVector V = Frame.UnrotateVector(GetVelocity());
	const FVector2D Speed(V.Y,V.X);
	const FVector2D Accel = ((Speed-PriorSpeed)/(FMath::Max(Dt,.001f)*1330.)).GetClampedToMaxSize(1.);
	PriorSpeed = Speed;
	const float Motion = FMath::Clamp(float(Speed.Size())/520.f,0.f,1.5f);
	const float Fast = FMath::SmoothStep(1.f,1.46f,Motion);
	SwayPhase = FMath::Fmod(SwayPhase+Dt*Motion*2.5f,20.f*PI);
	const float Rough = bBumpy && bGrounded ? Bump : 0.f;
	const float Wave = Motion*(Sway+(bIcy && bGrounded ? IceSway : 0.f));
	FVector2D Target(SteerValue*PushRight + TurnLean*V.Y/365.,RollValue*PushForward);
	Target += Accel * AccelLean;
	Target += Grade*(bGrounded ? SlopeLean : 0.f);
	Target.X += Wave*FMath::Sin(SwayPhase) + Rough*FMath::Sin(4.f*SwayPhase);
	Target.Y += Wave*FMath::Cos(1.5f*SwayPhase) + Rough*FMath::Cos(3.7f*SwayPhase) + SprintLean*Fast;
	// Preserve angular momentum after a key is released. Small integration steps
	// keep the grace period and the amount of overshoot stable on a slow frame.
	for (float Time=FMath::Min(Dt,.15f); Time>0.f;)
	{
		const float Step=FMath::Min(Time,1.f/120.f);
		Time-=Step;
		BalanceRate += ((Target-Balance)*Spring-BalanceRate*Damping)*Step;
		Balance += BalanceRate*Step;
		EdgeTime = Balance.SizeSquared()>=1. ? EdgeTime+Step : 0.f;
	}
	if (EdgeTime>=EdgeGrace || V.Z < -1120.) StartSlip();
}

void ACheeseRiderPawn::StartSlip()
{
	auto* Run=GetRunState();
	Run->RecordFall();
	const FVector V=GetVelocity();
	const FRotator Frame=Run->GetRouteFrame(GetActorLocation());
	SlipSide=Frame.RotateVector(FVector(Balance.Y,Balance.X,0.).GetSafeNormal());
	if (SlipSide.IsNearlyZero()) SlipSide=Frame.RotateVector(FVector::RightVector);
	SlipVelocity=-Frame.Vector()*FMath::Clamp(V.Size2D()*.84,285.,475.) + SlipSide*78.;
	SlipVelocity.Z=V.Z < -300. ? V.Z : 82.;
	SetRolling(false);
	bCharging=bGrounded=bSlideGrounded=false;
	JumpBuffer=ChargeAlpha=GrabTime=SettleTime=SlideTravel=SlipTime=0.f;
	RemountTime=-1.f;
}

void ACheeseRiderPawn::EndSlide(const FVector& Where)
{
	RemountPoint=Where;
	RemountTime=GrabTime=0.f;
	SlipVelocity=FVector::ZeroVector;
}

void ACheeseRiderPawn::Slide(float Dt)
{
	using namespace RideBalance;
	if (RemountTime>=0.f)
	{
		RemountTime+=Dt;
		if (RemountTime >= FadeOut)
		{
			TeleportTo(RemountPoint);
			FadeAlpha=1.f;
		}
		else FadeAlpha=FMath::SmoothStep(0.f,FadeOut,RemountTime);
		return;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(RiderSlide),false,this);
	auto Floor=[&](const FVector& A, const FVector& B, FHitResult& Hit)
	{
		return GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Query) && Hit.ImpactNormal.Z>.7;
	};
	for (float Left=FMath::Min(Dt,.16f); Left>0.f;)
	{
		const float Step=FMath::Min(Left,1.f/90.f);
		Left-=Step;
		SlipTime+=Step;
		GrabTime=FMath::Max(0.f,GrabTime-Step);
		const FVector Here=GetActorLocation();
		const FVector Downhill=-GetRunState()->GetRouteFrame(Here).Vector();
		const float Drift=FMath::Clamp(float(SlipVelocity.Size2D()),0.f,520.f);
		const FVector Direction=(Downhill + SlipSide*(.26f*FMath::Exp(-SlipTime))).GetSafeNormal2D();
		FVector Next=Here + Direction*(Step*Drift);
		// The slide is kinematic. Keep it on the playable side of the rock wall
		// and the heap, even after a long fall with sideways momentum.
		if (GetRunState()->IsScrapyard() && Next.Z < 10200.)
			Next = Next.GetSafeNormal2D()*FMath::Clamp(Next.Size2D(),3940.,9040.) + FVector::UpVector*Here.Z;
		const float Drop=FMath::Max(-1810.,SlipVelocity.Z+GetWorld()->GetGravityZ()*Step);
		Next.Z+=Drop*Step;
		FHitResult Hit;
		const FVector Vertical=FVector::UpVector;
		const FVector Base(Next.X,Next.Y,Here.Z);
		bSlideGrounded=Drop<=0 && Floor(Base-Vertical*(WheelRadius-12.f),Next-Vertical*(WheelRadius+6.f),Hit);
		if (bSlideGrounded)
		{
			Next.Z=Hit.Location.Z+WheelRadius;
			const AActor* Land=Hit.GetActor();
			const bool Soft=Land && Land->ActorHasTag(TEXT("Soft"));
			const bool Ice=Land && Land->ActorHasTag(TEXT("Ice"));
			const float Friction = Next.Z < 85. ? 730.f : Soft ? 410.f : Ice ? 24.f : 83.f;
			const float Slant=FVector::DotProduct(Direction,Hit.ImpactNormal)*900.;
			SlipVelocity=Direction*FMath::Max(0.f,Drift+(Slant-Friction)*Step);
			SettleTime=SlipVelocity.Size2D()<20. ? SettleTime+Step : 0.f;
		}
		else
		{
			SettleTime=0.f;
			SlipVelocity=Direction*FMath::Max(Drift,255.f)+Vertical*Drop;
		}
		SlideTravel+=FVector::Distance(Here,Next);
		SetActorLocation(Next);
		if (SettleTime>.14f || Next.Z < 69.)
		{
			Next.Z=FMath::Max(Next.Z,70.);
			// A ledge may be narrower than the wheel. Settle on the nearest
			// clear point of this surface or carry on downhill.
			auto Fits=[&](const FVector& P)
			{
				return !GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(WheelRadius-1.f),Query);
			};
			Next.Z+=1.;
			if (!Fits(Next))
			{
				bool bFree=false;
				for (int32 Radius=40; Radius<=320 && !bFree; Radius+=40)
				{
					for (int32 A=0; A<360; A+=45)
					{
						const FVector P=Next+FRotator(0,A,0).Vector()*Radius;
						FHitResult H;
						if (!Floor(P,P-Vertical*(WheelRadius+12.f),H)) continue;
						const FVector Stand=H.Location+Vertical*(WheelRadius/H.ImpactNormal.Z+1.);
						if (Stand.Z<=Next.Z+2. && Fits(Stand)) { Next=Stand; bFree=true; break; }
					}
				}
				if (!bFree) { SettleTime=0.f; SlipVelocity=Direction*310.; continue; }
			}
			EndSlide(Next);
			return;
		}

		// Offer a catch only within reach of a lip or soft landing, including the
		// last instant after passing it. Save the tested contact, never a stage index.
		if (SlipTime<.07f || Next.Z < 115.) continue;
		const FVector Across = FVector::CrossProduct(Direction,Vertical);
		for (const FVector Offset : {FVector::ZeroVector,Direction*98.,-Direction*98.,Across*100.,-Across*100.,Across*166.,-Across*166.})
		{
			FHitResult Hand, Beyond;
			const FVector Reach=Next+Offset;
			if (!Floor(Reach+Vertical*136.,Reach-Vertical*205.,Hand) || Hand.Location.Z<45.) continue;
			const FVector Outside=Offset.IsNearlyZero() ? Direction : -Offset.GetSafeNormal();
			const FVector Test=Hand.Location+Outside*153.;
			const auto* Surface=Hand.GetActor();
			const bool Soft=Surface && Surface->ActorHasTag(TEXT("Soft"));
			if (!Soft && Floor(Test+Vertical*35.,Test-Vertical*46.,Beyond)) continue;
			if (Hand.ImpactNormal.Z<.80) continue;
			FVector Hold=Hand.Location+Vertical*(WheelRadius/Hand.ImpactNormal.Z+4.);
			if (GetWorld()->OverlapBlockingTestByChannel(Hold,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(WheelRadius-1.f),Query)) continue;
			GrabPoint=Hold;
			GrabTime=GrabWindow;
			break;
		}
	}
}

void ACheeseRiderPawn::AnimateSlip(float Dt)
{
	const float T=FMath::SmoothStep(0.f,.42f,SlipTime);
	const FRotator Frame=GetRunState()->GetRouteFrame(GetActorLocation());
	CheeseMeshComp->SetWorldRotation(Frame.Quaternion()*FQuat(FVector::RightVector,RollAngle-SlideTravel/WheelRadius));
	const double Spin=SlideTravel/52.+SlipTime*3.;
	const FQuat Turn=FQuat(Frame.RotateVector(FVector::RightVector),-Spin)*Frame.Quaternion();
	const FVector Pivot=GetActorLocation()+SlipSide*(T*93.)+FVector::UpVector*
		(FMath::Lerp(130.,-11.,double(T))+41.*FMath::Sin(PI*T));
	const FQuat Tilt=FQuat::Slerp(Frame.Quaternion(),Turn,T);
	MouseActor->SetActorLocationAndRotation(Pivot-Tilt.RotateVector(FVector::UpVector*54.),Tilt);
	MouseActor->UpdateGait(Dt,0.f,SlipVelocity,false,0.f,MouseStandHeight,0.f);
}
