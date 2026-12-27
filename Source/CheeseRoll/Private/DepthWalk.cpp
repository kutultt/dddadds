#include "CheeseRiderPawn.h"
#include "CheeseMouse.h"
#include "DepthNode.h"
#include "ScrapRun.h"
#include "GlowScout.h"
#include "BottomRoom.h"
#include "BottomCrossing.h"
#include "DepthAudio.h"
#include "Components/StaticMeshComponent.h"
#include "CGGameState.h"
#include "EngineUtils.h"
#include "Engine/World.h"

void ACheeseRiderPawn::Hint(const TCHAR* Key,float Duration)
{
	FootHint=Key;
	HintTime=Duration;
}

void ACheeseRiderPawn::StartWalk(int32 Number)
{
	// Chapter 2 was retired. Resume its old saves in the next surviving area.
	if (Number==2) Number=3;
	if (!DepthNodes.Num())
	{
		for (TActorIterator<ADepthNode> It(GetWorld()); It; ++It) DepthNodes.Add(*It);
	}
	const bool bEntering=Chapter!=Number;
	Chapter=Number;
	Glimpse=-1.f;
	StoryBeat=4;
	BeatTime=0.f;
	StoryVelocity=FVector::ZeroVector;
	Focus=nullptr;
	FootPrompt.Reset();
	FVector Spot=GetRunState()->GetStart()-FVector(1200.,0,0);
	WalkYaw=0.f;
	for (ADepthNode* N:DepthNodes)
	{
		if (N->Chapter==Number && N->Kind=="Start")
		{
			Spot=N->GetActorLocation();
			WalkYaw=N->GetActorRotation().Yaw;
		}
	}
	FootYaw=WalkYaw;
	SetActorLocation(Spot);
	InitRooms();
	CheeseMeshComp->SetVisibility(Number==3);
	if (Number==3)
	{
		for (ADepthNode* N:DepthNodes)
			if (N->Chapter==3 && N->Kind=="Exit")
				CheeseMeshComp->SetWorldLocationAndRotation(N->GetActorLocation(),FRotator(0,-35,0));
	}
	FadeAlpha=1.f;
	if (bEntering) SaveDepths();
	if (MouseActor) MouseActor->ResetGait();
	Hint(Number==1 ? TEXT("Depth.Bottom") : TEXT("Depth.Dark"),Number==1 ? 4.f : 6.f);
}

void ACheeseRiderPawn::Interact()
{
	if (!Focus || Focus->bUsed) return;
	if (Focus->Kind=="Crack")
	{
		for (ADepthNode* N:DepthNodes)
			if (N->Kind=="Entry") SetActorLocation(N->GetActorLocation());
		WalkYaw=FootYaw=0.f;
		StoryVelocity=FVector::ZeroVector;
		Focus=nullptr;
		Hint(TEXT("Depth.Warren"));
		return;
	}
	if (Focus->Kind=="Exit")
	{
		if (Chapter==1) StartWalk(3);
		else SetBeat(5);
		return;
	}
	if (Focus->Kind=="Valve")
	{
		Focus->Activate();
		for (ADepthNode* N:DepthNodes)
			if (N->Chapter==Chapter && N->Circuit==Focus->Circuit && N->Kind=="Door") N->Activate();
		if (auto* Audio=FindComponentByClass<UDepthAudio>()) Audio->TurnValve();
		Hint(TEXT("Depth.Open"));
	}
}

void ACheeseRiderPawn::Walk(float Dt)
{
	FadeAlpha=FMath::Max(0.f,FadeAlpha-Dt/.55f);
	if (Glimpse>=0.f)
	{
		Glimpse+=Dt;
		const FVector Wheel=RollingAway+FVector(410.*Glimpse,180.*FMath::Sin(Glimpse*1.3f),0.);
		CheeseMeshComp->SetWorldLocationAndRotation(Wheel,FRotator(0,23,0).Quaternion()*FQuat(FVector::RightVector,Glimpse*5.86));
		if (Glimpse>=3.65f) { Glimpse=-1.f; CheeseMeshComp->SetVisibility(false); }
	}
	if (HintTime>0 && (HintTime-=Dt)<=0) FootHint.Reset();
	UpdateDistrict(Dt);
	FindStation();
	if (Scout && Chapter==3) Scout->Follow(Dt,GetActorLocation(),FootYaw);
	if (FeetDown && EarlyJump>0.f && !Focus && !ActiveRoom) FootJump();
	EarlyJump=FMath::Max(0.f,EarlyJump-Dt);
	Grace=FeetDown ? .092f : FMath::Max(0.f,Grace-Dt);
	const bool LandedBefore=FeetDown;
	const FVector Before=GetActorLocation();
	if (Chapter==1)
	{
		if (ActiveRoom && !ActiveRoom->Contains(Before))
		{
			if (ActiveRoom->HasCell() || ActiveRoom->HasGrip()) ActiveRoom->ResetPuzzle(false);
			if (Before.Z>71.) FeetDown=false;
			ActiveRoom=nullptr;
			FootPrompt.Reset();
			FootHint.Reset();
		}
		for (ABottomRoom* Room:Rooms)
			if (Room->Contains(Before)) ActiveRoom=Room;
	}
	const FVector Input=FVector(RollValue,SteerValue,0.).GetClampedToMaxSize(1.);
	const double Pace=ActiveRoom && ActiveRoom->HasGrip()?156.:ActiveRoom && ActiveRoom->HasCell()?212.:bSprint?415.:252.;
	const FVector Desired=FRotator(0,WalkYaw,0).RotateVector(Input)*Pace;
	StoryVelocity.Z=0;
	StoryVelocity=FMath::VInterpConstantTo(StoryVelocity,Desired,Dt,2100.f);
	FVector Left=StoryVelocity*FMath::Min(Dt,.1f);
	FVector Next=Before;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MouseWalk),false,this);
	const FCollisionShape Shape=FCollisionShape::MakeCapsule(29.f,63.f);
	// Sweep the remaining tangent too. A second wall may be just around the corner.
	for (int32 I=0; I<3 && !Left.IsNearlyZero(.001); ++I)
	{
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit,Next,Next+Left,FQuat::Identity,ECC_Visibility,Shape,Query))
		{
			Next+=Left;
			break;
		}
		const FVector Away=Hit.Normal.GetSafeNormal2D();
		Next=Hit.Location+Away*(Hit.bStartPenetrating ? Hit.PenetrationDepth+.2f : .2f);
		Left=FVector::VectorPlaneProject(Left*(1.-Hit.Time),Away);
	}
	Next.Z=Before.Z;
	const double Frame=FMath::Min(.1f,Dt);
	const int32 Steps=FMath::Max(1,FMath::CeilToInt(Frame*90));
	const double Delta=Frame/Steps;
	FVector Carried=FVector::ZeroVector;
	if (ActiveRun || ActiveRoom || ActiveCrossing)
	{
		const FVector Origin=ActiveRun ? ActiveRun->GetActorLocation() : ActiveRoom ? ActiveRoom->GetActorLocation() : ActiveCrossing->GetActorLocation();
		const FVector Travel=(Next-Before)/Steps;
		FVector Feet=Before-Origin-FVector(0,0,70);
		for (int I=0;I<Steps;++I)
		{
			const FVector Last=Feet;
			Feet+=Travel;
			const bool Safe=ActiveRun ? ActiveRun->Step(Delta,Feet,Last,UpSpeed,FeetDown)
				: ActiveRoom ? ActiveRoom->Step(Delta,Feet,Last,UpSpeed,FeetDown,FootYaw)
				: ActiveCrossing->Step(Delta,Feet,Last,UpSpeed,FeetDown);
			if (ActiveRun) Carried+=ActiveRun->Transport();
			if (!Safe)
			{
				ResetRoom();
				return;
			}
		}
		Next=Origin+Feet+FVector(0,0,70);
	}
	else if (!FeetDown)
	{
		for (int I=0;I<Steps;++I) { UpSpeed-=1120.*Delta; Next.Z+=UpSpeed*Delta; }
		if (Next.Z<=70.) { UpSpeed=0; Next.Z=70; FeetDown=true; }
	}
	SetActorLocation(Next);
	bOnTrolley=!Carried.IsNearlyZero(.001);
	StoryVelocity=(Next-Before-Carried)/FMath::Max(Dt,.001f);
	if (!LandedBefore && FeetDown && ActiveRun)
		if (auto* Audio=FindComponentByClass<UDepthAudio>()) Audio->LandOnMetal();
	// Snapping hands to a handle must never impart velocity to the next frame.
	if (ActiveRoom && ActiveRoom->HasGrip()) StoryVelocity=FVector(Desired.X,0,0);
	if (ActiveRoom && ActiveRoom->Gnawing()) StoryVelocity=FVector::ZeroVector;
	if (StoryVelocity.SizeSquared2D()>400.)
	{
		if (!ActiveRoom || (!ActiveRoom->HasGrip() && !ActiveRoom->Gnawing()))
			FootYaw=FMath::FixedTurn(FootYaw,float(StoryVelocity.Rotation().Yaw),610.f*Dt);
		NotifyFirstMove();
	}
	Focus=nullptr;
	FootPrompt.Reset();
	if (ActiveRoom)
	{
		ActiveRoom->Display(Next,FootYaw,FootPrompt,FootHint);
		return;
	}
	if (ActiveLock) { UpdateConsole(Dt); return; }
	if (!FeetDown || ActiveCrossing || ActiveRun) return;
	double Best=DBL_MAX;
	for (ADepthNode* N:DepthNodes)
	{
		if (N->Chapter!=Chapter || N->bUsed) continue;
		if (N->Kind!="Glimpse" && N->Kind!="Crack" && N->Kind!="Exit" && N->Kind!="Valve") continue;
		const double D=FVector::DistSquared2D(N->Contact(),Next);
		if (D>FMath::Square(N->Reach) || D>=Best) continue;
		if (GetWorld()->LineTraceTestByChannel(Next,N->Contact(),ECC_Visibility,Query)) continue;
		Best=D;
		Focus=N;
	}
	if (Focus)
	{
		if (Focus->Kind=="Valve") FootPrompt=TEXT("Depth.Turn");
		else if (Focus->Kind=="Crack") FootPrompt=TEXT("Depth.Crack");
		else if (Focus->Kind=="Exit") FootPrompt=Chapter==1 ? TEXT("Depth.Leave") : TEXT("Depth.Mount");
		else if (Focus->Kind=="Glimpse") {
			Focus->Activate();
			Hint(TEXT("Depth.There"));
			Glimpse=0.f;
			RollingAway=Focus->GetActorLocation()+FVector(398,0,0);
			CheeseMeshComp->SetWorldLocation(RollingAway);
			CheeseMeshComp->SetVisibility(true);
		}
	}
}
