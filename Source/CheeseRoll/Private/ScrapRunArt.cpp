#include "ScrapRun.h"
#include "Components/SceneComponent.h"

namespace
{
	constexpr uint32 Steel=0x465761, Tar=0x141C20, Zinc=0x8C9390, Rust=0x984323;
	constexpr uint32 Yellow=0xFFB52F, Teal=0x216764, Ivory=0xFFE9C1, Red=0xF44415;
	const FRotator Across(0,0,90), Lengthwise(90,0,0), Flat(0,0,0);
}

void AScrapRun::Banks(double HalfWidth)
{
	const double Outer=FMath::Max(410.,HalfWidth);
	const uint32 Enamel=Style==Sorter ? Rust : Style==Shuttle ? Teal : 0x795B39;
	for (double S:{-1.,1.})
	{
		// Span the whole gallery. The approach and return ramps are deliberately
		// wider than the machinery so a player at a wall can walk to the centre.
		const double Dx=EndOfRamp-Ramp;
		const FRotator Tilt(-S*FMath::RadiansToDegrees(FMath::Atan2(HeightOfDeck,Dx)),0.,0.);
		const FVector Mid(S*(EndOfRamp+Ramp)*.5,0.,HeightOfDeck*.5);
		const double Span=FMath::Sqrt(Dx*Dx+HeightOfDeck*HeightOfDeck);
		Piece(0,Mid-Tilt.RotateVector({0,0,7}),{Span,Outer*2.,14},Steel,Tilt);
		for (int J=-3;J<=3;++J)
			Piece(0,Mid+Tilt.RotateVector({J*34.,0,1}),{7,Outer*2.,3},Zinc,Tilt);
		Piece(0,{S*(Bank+Ramp)*.5,0.,HeightOfDeck*.5},{Ramp-Bank,576,HeightOfDeck},Steel);
		Piece(0,{S*(Bank+9.),0.,HeightOfDeck-5.},{18,576,12},Yellow,Flat,.31f);
		for (int J=-4;J<=4;++J)
			Piece(0,{S*(Bank+9.),J*63.,HeightOfDeck+1.5},{21,23,2},Tar,FRotator(0,0,30));

		const double Y=S*(Outer+288.)*.5;
		Guard({0.,Y,221.},{2.*Ramp,Outer-288.,442.});
		Piece(0,{0.,Y,112.},{2.*Ramp,Outer-288.,224.},Enamel);
		Piece(0,{0.,Y,223.},{2.*Ramp,Outer-288.,18},Steel);
		Piece(1,{0,S*350.,286.},{109,109,2.*Ramp},Steel,Lengthwise);
		Piece(1,{0,S*295.,343.},{23,23,2.*Ramp},Rust,Lengthwise);
		for (double X:{-456.,0.,456.})
		{
			Piece(1,{X,S*350.,286.},{126,126,24},Enamel,Lengthwise);
			Piece(0,{X,S*289.,109.},{38,17,220},Tar);
			Piece(0,{X,S*281.,201.},{36,16,77},Steel);
			Piece(1,{X,S*269.,201.},{18,18,56},Ivory,Flat,1.64f);
			Piece(0,{X,S*272.,236.},{39,36,9},Enamel);
		}
	}
	// A recessed bed of crusher rollers. Contact with the teeth resets the run.
	Piece(0,{0,0,7},{2.*Bank,576,12},Tar);
	for (int I=-5;I<=5;++I)
	{
		const double X=I*70.;
		Piece(1,{X,0,13},{45,45,576},I%3 ? Steel : Rust,Across);
		for (double S:{-1.,1.})
			Piece(1,{X,S*(121.+(I%2)*40.),13},{61,61,43},I%2 ? Tar : Zinc,Across);
	}
	Lamp({-371.,-164.,449.},0xFFD2A6,541.f,1019.f);
	Lamp({223.,171.,427.},Style==Shuttle ? 0x82D1E2 : 0xFFAD63,521.f,930.f);
}

void AScrapRun::Press()
{
	const double L=Narrow ? 122. : 142., W=Narrow ? 92. : 86.;
	for (int I=0;I<4;++I)
	{
		const FVector At=Tread(I);
		const double S=At.Y<0. ? -1. : 1.;
		const double Arm=291.-FMath::Abs(At.Y);
		Piece(0,At+FVector(0,S*Arm*.5,-42),{64,Arm,44},Rust);
		Piece(1,At+FVector(0,S*Arm,-42),{121,121,22},Steel,Across);
		Piece(1,At+FVector(0,S*(Arm-18.),-42),{86,86,26},Zinc,Across);
		Piece(1,At-FVector(0,0,30),{68,68,37},Tar);
		Piece(0,At-FVector(0,0,10),{L,W,20},Yellow,Flat,.24f);
		Piece(0,At-FVector(0,0,2),{L-14.,W-13.,5},Teal,Flat,.13f);
		for (double Q:{-1.,1.})
		{
			Piece(1,At+FVector(Q*(L*.5-14.),S*(W*.5-13.),1),{9,9,3},Zinc);
			Piece(0,At+FVector(Q*29.,0.,1),{5,W-24.,2},Steel);
		}
	}
}

void AScrapRun::Hoist()
{
	const double W=Narrow ? 136. : 186.;
	Carriage=Group({-Dock,0.,HeightOfDeck});
	Piece(0,{0,0,-17},{184,W,33},Teal,Flat,.1f,Carriage);
	Piece(0,{0,0,-3},{184,W,6},Yellow,Flat,.33f,Carriage);
	Piece(0,{0,0,0},{169,W-15.,2},Steel,Flat,.15f,Carriage);
	for (int J=-4;J<=4;++J)
		Piece(0,{J*17.,0,1},{6,W-31.,2},Zinc,Flat,.2f,Carriage);
	for (double S:{-1.,1.})
	{
		// Two parallel runway rails with a centre sag matching the physics path.
		const double Y=199.*S;
		for (int J=0;J<6;++J)
		{
			const double X=-Dock+2.*Dock*J/6., Z=HeightOfDeck-22.*FMath::Sin(PI*J/6.);
			const double Dz=22.*(FMath::Sin(PI*J/6.)-FMath::Sin(PI*(J+1.)/6.));
			Piece(1,{X+Dock/6.,Y,Z+Dz*.5-42.},{18,18,82},Zinc,
				FRotator(90.+FMath::RadiansToDegrees(FMath::Atan2(Dz,Dock/3.)),0,0));
		}
		for (double Q:{-1.,1.})
		{
			Piece(0,{Dock*Q,Y,44},{38,49,85},Rust);
			Piece(1,{Dock*Q,Y,69},{48,48,17},Zinc);
		}
		Piece(0,{0.,S*120.,-16},{19,240,19},Steel,Flat,.06f,Carriage);
		Piece(0,{0.,S*W*.46,8},{176,9,16},Yellow,Flat,.24f,Carriage);
		auto* Wheel=Group({0.,Y,HeightOfDeck-10.});
		Pulleys.Add(Wheel);
		Piece(1,{0,0,0},{52,52,28},Rust,Across,.1f,Wheel);
		Piece(1,{0,-S*15.,0},{36,36,4},Steel,Across,.12f,Wheel);
		Piece(0,{0,-S*18.,0},{41,3,6},Ivory,Flat,.32f,Wheel);
		Piece(1,{0,-S*21.,0},{13,13,6},Zinc,Across,.13f,Wheel);
	}
}

void AScrapRun::Shutters()
{
	const double L=Narrow ? 122. : 144., W=Narrow ? 144. : 198.;
	for (int I=0;I<3;++I)
	{
		const double X=210.*(I-1);
		auto* Platform=Group({X,0,HeightOfDeck});
		Panels.Add(Platform);
		Piece(0,{0,0,-12},{L,W,23},Rust,Flat,.13f,Platform);
		for (int J=-2;J<=2;++J)
			Piece(0,{J*(L-20.)*.2,0,-2},{(L-20.)*.2-3.,W-12.,5},J%2 ? 0x754931 : 0x945F3D,Flat,.14f,Platform);
		auto* Alarm=Group({X,0,HeightOfDeck+2.});
		Alarm->AttachToComponent(Platform,FAttachmentTransformRules::KeepRelativeTransform);
		Alarm->SetRelativeLocation({0,0,2});
		Warnings.Add(Alarm);
		for (double S:{-1.,1.})
		{
			Piece(0,{0,S*(W*.5-12.),0},{L,17,4},Steel,Flat,.09f,Platform);
			Piece(0,{S*(L*.5-6.),0,0},{12,W,4},Yellow,Flat,.33f,Platform);
			Piece(0,{S*(L*.5-6.),0,1},{12,W,2},Red,Flat,2.6f,Alarm);
			Piece(1,{0.,S*(W*.25+146.),-19.},{21,21,292.-W*.5},Steel,Across,.07f,Platform);
			Piece(0,{X,269.*S,89},{55,32,141},Tar);
			Piece(0,{X,252.*S,99},{18,4,102},Zinc);
		}
	}
}
