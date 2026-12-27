#include "CheeseRiderPawn.h"
#include "BottomRoom.h"
#include "LockBench.h"
#include "DepthAudio.h"
#include "ScrapRun.h"
#include "BottomCrossing.h"
#include "BottomLife.h"
#include "BottomFinds.h"
#include "DepthNode.h"
#include "Engine/World.h"
#include "CheeseMouse.h"

void ACheeseRiderPawn::InitRooms()
{
	ActiveRoom=nullptr;
	ActiveCrossing=nullptr;
	CrossingId=0;
	SniffTime=0.f;
	FeetDown=true;
	UpSpeed=0;
	InitWorkshop();
	if (Chapter!=1) return;
	if (TestRoom)
	{
		if (!Rooms.Num())
		{
			auto* Room=GetWorld()->SpawnActor<ABottomRoom>(FVector(22000,-34000,2200),FRotator::ZeroRotator);
			Room->Build(TestRoom,nullptr);
			Rooms.Add(Room);
		}
		ActiveRoom=Rooms[0];
		ResetRoom();
		return;
	}
	// Reuse the original three valve circuits. Keep their actors for the editor and
	// reset the same grates instead of changing the level or the path to the drain.
	if (!Rooms.Num())
	{
		Life=GetWorld()->SpawnActor<ABottomLife>();
		Finds=GetWorld()->SpawnActor<ABottomFinds>();
		for (ADepthNode* N:DepthNodes)
		{
			if (N->Chapter!=1) continue;
			if (N->Kind=="Life") Life->Install(N->GetActorLocation(),N->GetActorRotation().Yaw,N->Circuit);
			if (N->Kind=="Memory") Finds->Install(N->GetActorLocation(),N->Circuit);
		}
		for (int32 I=1; I<=3; ++I)
			for (ADepthNode* N:DepthNodes) if (N->Kind=="Crossing" && N->Circuit==I)
			{
				auto* Crossing=GetWorld()->SpawnActor<ABottomCrossing>(N->GetActorLocation(),FRotator::ZeroRotator);
				Crossing->Build(I);
				Crossings.Add(Crossing);
			}
		const int32 Circuits[]={5,17,29};
		for (int32 Circuit:Circuits)
		{
			ADepthNode* Door=nullptr;
			ADepthNode* Handle=nullptr;
			for (ADepthNode* Node:DepthNodes)
			{
				if (Node->Chapter!=1 || Node->Circuit!=Circuit) continue;
				if (Node->Kind=="Mechanism") Handle=Node;
				if (Node->Kind=="Door") Door=Node;
			}
			if (!Door || !Handle) continue;
			const FVector Origin=Handle->GetActorLocation()+FVector(146,Circuit%2?-118:118,-92);
			auto* Room=GetWorld()->SpawnActor<ABottomRoom>(Origin,FRotator::ZeroRotator);
			if (!Room) continue;
			Room->Build(Circuit==5?ABottomRoom::Ruler:Circuit==17?ABottomRoom::Bridge:ABottomRoom::Blower,Door);
			Rooms.Add(Room);
			Handle->bUsed=true;
			Handle->SetActorHiddenInGame(true);
			Handle->SetActorEnableCollision(false);
		}
	}
	else
	{
		for (ABottomRoom* Room:Rooms) Room->ResetPuzzle(true);
		for (ABottomCrossing* Span:Crossings) Span->Reset();
	}
}
void ACheeseRiderPawn::ResetRoom()
{
	if (!IsInPuzzle()) return;
	if (ActiveRoom) ActiveRoom->ResetPuzzle(ActiveRoom->Solved());
	if (ActiveCrossing) ActiveCrossing->Reset();
	if (ActiveRun) ActiveRun->Reset();
	if (ActiveLock) ActiveLock->Reset();
	EarlyJump=Grace=0.f;
	bOnTrolley=false;
	FootHint.Reset();
	FootPrompt.Reset();
	Focus=nullptr;
	HintTime=0;
	WalkYaw=FootYaw=0;
	StoryVelocity=FVector::ZeroVector;
	FeetDown=true;
	UpSpeed=0;
	if (ActiveRun) SetActorLocation(ActiveRun->Start());
	else if (ActiveLock) SetActorLocation(ActiveLock->GetActorLocation()+FVector(-300,0,70));
	else SetActorLocation(ActiveRoom ? ActiveRoom->Start() : ActiveCrossing->Start());
	if (MouseActor) MouseActor->ResetGait();
	if (ActiveRoom) ActiveRoom->Display(GetActorLocation(),FootYaw,FootPrompt,FootHint);
}
void ACheeseRiderPawn::PuzzleUseStarted()
{
	if (!IsSearching() || !FeetDown) return;
	if (ActiveLock)
	{
		if (!ActiveLock->Action().IsEmpty())
			if (auto* Audio=FindComponentByClass<UDepthAudio>()) Audio->ClickSwitch();
		ActiveLock->Use(GetActorLocation()-ActiveLock->GetActorLocation()-FVector(0,0,70));
		UpdateConsole(0.f);
		return;
	}
	if (Chapter==3) { LaunchScout(); return; }
	if (Chapter!=1) return;
	if (ActiveRoom && !FootPrompt.IsEmpty()) ActiveRoom->Use(GetActorLocation(),true);
	else Smell();
}
void ACheeseRiderPawn::PuzzleUseReleased()
{
	if (ActiveRoom) ActiveRoom->Use(GetActorLocation(),false);
}
void ACheeseRiderPawn::FootJump()
{
	if (Focus && Focus->Kind!="Glimpse") { Interact(); return; }
	if (Chapter!=1 && Chapter!=3) return;
	if (!FeetDown && (Grace<=0.f || ActiveRoom)) { EarlyJump=.125f; return; }
	Grace=EarlyJump=0.f;
	if (ActiveRoom) ActiveRoom->Jump(GetActorLocation(),UpSpeed);
	else UpSpeed=442.;
	if (UpSpeed>0) FeetDown=false;
}
void ACheeseRiderPawn::Smell()
{
	if (!Finds) return;
	FVector At=GetActorLocation();
	FVector Goal=At+FVector(1400,0,0);
	double Best=DBL_MAX;
	for (ADepthNode* N:DepthNodes)
	{
		if (N->Chapter!=1 || (N->Kind!="Scent" && N->Kind!="Exit")) continue;
		const double Ahead=N->GetActorLocation().X-At.X;
		if (Ahead<245 || Ahead>=Best) continue;
		Best=Ahead;
		Goal=N->GetActorLocation();
	}
	const FVector Dir=(Goal-At).GetSafeNormal2D();
	FootYaw=Dir.Rotation().Yaw;
	Finds->Sniff(At+Dir*31+FVector(0,0,11),Goal+FVector(0,0,25));
	SniffTime=1.05f;
}

void ACheeseRiderPawn::UpdateDistrict(float Dt)
{
	if (!Finds || Chapter!=1) return;
	SniffTime=FMath::Max(0.f,SniffTime-Dt);
	const FVector Here=GetActorLocation();
	const int32 Item=Finds->Check(Dt,Here,MemoryMask);
	Life->Update(Dt,this);
	if (Item>=0 && Item<5 && !(MemoryMask & (1<<Item)))
	{
		MemoryMask|=1<<Item;
		Hint(*FString::Printf(TEXT("Memory.%d"),Item),3.f);
		SaveDepths();
	}
	ActiveCrossing=nullptr;
	CrossingId=0;
	for (int32 I=0;I<Crossings.Num();++I)
	{
		const FVector P=Here-Crossings[I]->GetActorLocation();
		if (P.X>=-1020 && P.X<=830 && FMath::Abs(P.Y)<760)
		{
			ActiveCrossing=Crossings[I];
			CrossingId=I+1;
			break;
		}
	}
}
