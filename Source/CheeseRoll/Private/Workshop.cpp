#include "CheeseRiderPawn.h"
#include "DepthNode.h"
#include "DepthAudio.h"
#include "ScrapRun.h"
#include "LockBench.h"
#include "GlowScout.h"
#include "Engine/World.h"

void ACheeseRiderPawn::InitWorkshop()
{
	ActiveRun=nullptr;
	ActiveLock=nullptr;
	LockNode=nullptr;
	LockKind=0;
	bOnTrolley=false;
	EarlyJump=Grace=0.f;
	Waiting.Reset();
	if (TestRoom) return;
	if (Stations.IsEmpty())
		for (ADepthNode* Node:DepthNodes)
			if (Node->Kind=="Bench" || Node->Kind=="Run") Stations.Add(Node);

	for (ADepthNode* Node:Stations)
	{
		if (Node->Chapter!=Chapter) continue;
		// Run anchors use a signed variant and the widest corridor half-width.
		if (Node->Kind=="Run")
		{
			if (auto* Existing=Runs.Find(Node)) { (*Existing)->Reset(); continue; }
			auto* Run=GetWorld()->SpawnActor<AScrapRun>(Node->GetActorLocation(),FRotator::ZeroRotator);
			Run->Build(FMath::Abs(Node->Circuit),Node->Reach,Node->Circuit<0);
			Runs.Add(Node,Run);
			continue;
		}
		// Panels pair to the physical grate by chapter and circuit, never by actor order.
		ADepthNode* Gate=nullptr;
		for (ADepthNode* N:DepthNodes)
			if (N->Chapter==Chapter && N->Kind=="Door" && N->Circuit==Node->Circuit) { Gate=N; break; }
		if (!Gate) continue;
		Gate->CloseGate();
		if (auto* Existing=Locks.Find(Node)) { (*Existing)->Reset(); continue; }
		auto* Bench=GetWorld()->SpawnActor<ALockBench>(Node->GetActorLocation(),FRotator::ZeroRotator);
		Bench->Build(FMath::RoundToInt(Node->Reach),FMath::Abs(Node->GetActorRotation().Yaw)>90.f);
		Locks.Add(Node,Bench);
		LinkedGates.Add(Node,Gate);
	}
	if (Chapter==3 && !Scout)
		Scout=GetWorld()->SpawnActor<AGlowScout>(GetActorLocation(),FRotator::ZeroRotator);
	if (Scout) Scout->SetActorHiddenInGame(Chapter!=3);
}

void ACheeseRiderPawn::FindStation()
{
	if (TestRoom) return;
	auto* OldRun=ActiveRun.Get();
	auto* OldLock=ActiveLock.Get();
	ActiveRun=nullptr;
	ActiveLock=nullptr;
	LockNode=nullptr;
	LockKind=0;
	if (!ActiveCrossing && !ActiveRoom)
	{
		for (ADepthNode* Node:Stations)
		{
			if (Node->Chapter!=Chapter) continue;
			const FVector Delta=GetActorLocation()-Node->GetActorLocation();
			if (Node->Kind=="Run" && FMath::Abs(Delta.X)<807.)
			{
				ActiveRun=Runs.FindRef(Node);
				CrossingId=3+FMath::Abs(Node->Circuit);
				break;
			}
			if (Node->Kind=="Bench" && Delta.X>=-554. && Delta.X<735.)
			{
				ALockBench* Bench=Locks.FindRef(Node);
				if (!Bench || Bench->Solved()) break;
				ActiveLock=Bench;
				LockKind=FMath::RoundToInt(Node->Reach);
				LockNode=Node;
				break;
			}
		}
	}
	if (OldRun!=ActiveRun || OldLock!=ActiveLock)
	{
		FootHint.Reset();
		FootPrompt.Reset();
		HintTime=0;
		if (OldRun && GetActorLocation().Z>71.) FeetDown=false;
	}
	if (!ActiveRun && !ActiveCrossing) CrossingId=0;
}

void ACheeseRiderPawn::UpdateConsole(float Dt)
{
	if (!ActiveLock || !LockNode) return;
	auto& Duration=Waiting.FindOrAdd(LockNode->Circuit);
	Duration+=Dt;
	ActiveLock->Advance(Dt,GetActorLocation()-ActiveLock->GetActorLocation()-FVector(0,0,70));
	FootPrompt=FeetDown ? ActiveLock->Action() : FString();
	if (Duration>=120.f) FootHint=ActiveLock->Hint();
	if (!ActiveLock->Solved()) return;
	if (ADepthNode* Door=LinkedGates.FindRef(LockNode)) Door->Activate();
	if (auto* Audio=FindComponentByClass<UDepthAudio>()) Audio->TurnValve();
	FootPrompt.Reset();
	ActiveLock=nullptr;
	LockNode=nullptr;
	LockKind=0;
	Hint(TEXT("Depth.Open"),1.5f);
}

void ACheeseRiderPawn::LaunchScout()
{
	if (!Scout || ActiveRun || ActiveLock) return;
	const FVector Here=GetActorLocation();
	FVector Target=Here+FVector(1080,0,64);
	double Best=DBL_MAX;
	for (ADepthNode* Node:DepthNodes)
	{
		if (Node->Chapter!=3 || Node->Kind!="Guide") continue;
		const double Dx=Node->GetActorLocation().X-Here.X;
		if (Dx>330 && Dx<Best) { Best=Dx; Target=Node->GetActorLocation(); }
	}
	Scout->Fly(Here,Target);
}