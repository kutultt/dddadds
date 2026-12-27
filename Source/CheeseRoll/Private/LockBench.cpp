#include "LockBench.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

void ALockBench::Build(int32 Kind, bool Hard)
{
	Mode=Kind;
	bSecond=Hard;
	Frame();
	if (Mode==Relay)
	{
		Pattern=Hard ? TArray<int32>{1,2,0,2,1} : TArray<int32>{2,0,1};
		SignalBoard();
	}
	else if (Mode==Pump) Pipes();
	else Hoist();
	for (int32 I=0; I<3; ++I) Pedal(I);
	Reset();
}

void ALockBench::Reset()
{
	Progress=0;
	Pad=-1;
	GaugeMask=bSecond ? 0 : 2;
	Elapsed=Flash=ReturnTime=0.f;
	LowerTime=-1.f;
	bComplete=bLatched=false;
	if (!Ready) return;
	for (int32 I=0; I<Cargo.Num(); ++I)
		Cargo[I]->SetRelativeLocation({77.,I ? 166. : -166.,0.});
	Refresh();
}

int32 ALockBench::Select(FVector P) const
{
	if (bComplete || LowerTime>=0 || FMath::Abs(P.X+134.)>78.) return -1;
	const int32 I=FMath::RoundToInt(P.Y/166.)+1;
	if (I<0 || I>2 || FMath::Abs(P.Y-(I-1)*166.)>76.) return -1;
	return Mode==Crane && I!=1 ? -1 : I;
}

FString ALockBench::Action() const
{
	if (Pad<0 || bComplete || LowerTime>=0) return FString();
	return Mode==Relay ? TEXT("Lock.Relay") : Mode==Pump ? TEXT("Lock.Pump") : TEXT("Lock.Magnet");
}

FString ALockBench::Hint() const
{
	if (bComplete) return FString();
	return Mode==Relay ? TEXT("Lock.RelayHint") : Mode==Pump ? TEXT("Lock.PumpHint") : TEXT("Lock.MagnetHint");
}

double ALockBench::TrolleyY() const
{
	const double Current=184.*FMath::Sin(Elapsed*(2.*PI/5.));
	return FMath::Lerp(Current,ReturnFrom,FMath::SmoothStep(0.,.31,double(ReturnTime)));
}

void ALockBench::Use(FVector P)
{
	Pad=Select(P);
	if (Pad<0) return;
	Flash=0.f;
	if (Mode==Relay)
	{
		if (Pad==Pattern[Progress]) ++Progress;
		else
		{
			Flash=.48f;
			Progress=0;
		}
		bComplete=Progress==Pattern.Num();
	}
	else if (Mode==Pump)
	{
		// The return feeds from both outer pipes meet in the centre reservoir.
		constexpr int32 ValveMasks[]={3,2,6};
		GaugeMask^=ValveMasks[Pad];
		bComplete=GaugeMask==7;
	}
	else
	{
		StopAt=TrolleyY();
		bLatched=FMath::Abs(StopAt-(Target()?166.:-166.))<=46.;
		LowerTime=0.f;
	}
	Refresh();
}

void ALockBench::Advance(float Dt, FVector P)
{
	Elapsed=FMath::Fmod(Elapsed+Dt,5.f);
	ReturnTime=FMath::Max(0.f,ReturnTime-Dt);
	const bool WasFlashing=Flash>0;
	Flash=FMath::Max(0.f,Flash-Dt);
	const int32 OldPad=Pad;
	if (LowerTime>=0.f)
	{
		LowerTime+=Dt;
		if (LowerTime>=1.14f)
		{
			ReturnFrom=bLatched ? (Target()?166.:-166.) : StopAt;
			ReturnTime=.31f;
			if (bLatched)
			{
				const int32 I=Target();
				Cargo[I]->SetRelativeLocation({77.,I?166.:-166.,111.});
				bComplete=++Progress>=(bSecond ? 2 : 1);
			}
			else Flash=.36f;
			LowerTime=-1.f;
		}
	}
	Pad=Select(P);
	if (Mode==Crane || Pad!=OldPad || WasFlashing!=(Flash>0)) Refresh();
}

void ALockBench::Refresh()
{
	auto Lit=[](USceneComponent* Part, bool On)
	{
		if (Part->IsVisible()!=On) Part->SetVisibility(On,true);
	};
	Lit(Fault,Flash>0);
	Lit(Ready,bComplete);
	for (int32 I=0; I<Highlights.Num(); ++I)
	{
		const bool Down=Pad==I && !bComplete && LowerTime<0.f;
		Lit(Highlights[I],Down);
		Pedals[I]->SetRelativeScale3D({1.,1.,Down ? .13 : .31});
	}
	for (int32 I=0; I<Steps.Num(); ++I)
	{
		const bool On=Mode==Relay ? I<Progress : (GaugeMask & (1<<I))!=0;
		Lit(Steps[I],On);
		if (Mode==Pump) Needles[I]->SetRelativeRotation(FRotator(0,0,On ? 48.:-48.));
	}
	if (Mode!=Crane) return;

	// Keep the magnet locked to the trolley during descent and hoisting.
	const double T=LowerTime;
	const int32 I=Target();
	const double Lane=I ? 166.:-166.;
	double Y=TrolleyY();
	double Drop=0.;
	if (T>=0.)
	{
		const double Descent=FMath::SmoothStep(0.,.45,T);
		const double Lift=FMath::SmoothStep(.52,1.14,T);
		Drop=(bLatched ? 111. : 112.)*Descent*(1.-Lift);
		Y=bLatched ? FMath::Lerp(StopAt,Lane,Descent) : StopAt;
		if (bLatched) Cargo[I]->SetRelativeLocation({77.,Lane,111.*Lift});
	}
	else if (bComplete) Y=-166.;
	for (int32 J=0; J<Pawls.Num(); ++J)
	{
		const bool Caught=bComplete || (J==1 && Progress>0);
		const double Latch=Caught ? 1. : (I==J && bLatched ? FMath::SmoothStep(1.05,1.14,T) : 0.);
		const double Side=J ? 1. : -1.;
		Pawls[J]->SetRelativeLocation({77.,Side*(256.-57.*Latch),107.});
	}
	Lit(Aim,!bComplete);
	Aim->SetRelativeLocation({77.,Lane,0.});
	Carriage->SetRelativeLocation({77.,Y,236.});
	Magnet->SetRelativeLocation({77.,Y,192.-Drop});
	Chain->SetRelativeLocation({77.,Y,214.-Drop*.5});
	Chain->SetRelativeScale3D({.086,.086,.44+Drop*.01});
}
