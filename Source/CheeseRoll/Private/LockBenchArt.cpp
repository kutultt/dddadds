#include "LockBench.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	constexpr uint32 Oil=0x1e2528, Enamel=0x405057, Iron=0x758486, Brass=0xc28650, PaintChips=0x994529;
	constexpr uint32 Bone=0xfcdfab, BrassLight=0xffb654, Mint=0x62ffb3, Red=0xf23821;
	constexpr uint32 Keys[]={0xff6526,0x41cfff,0xbf75ff};
	const FRotator AlongX(90,0,0), AlongY(0,0,90), Flat(0,0,0);
}

void ALockBench::Frame()
{
	// A pair of stock flanged supports; the centre stays open for Pip.
	for (double S : {-1.,1.})
	{
		const double Y=S*274.;
		Guard({124,Y,136},{56,51,272});
		Piece(0,{124,Y,11},{79,61,22},Oil);
		Piece(1,{124,Y,135},{33,33,258},Mode==Pump ? Brass : Enamel);
		Piece(1,{102,Y,135},{9,9,246},Mode==Pump ? Iron : Brass);
		for (double Z : {28.,125.,234.,261.}) Piece(1,{124,Y,Z},{52,52,12},Iron);
		for (int32 J=0; J<4; ++J)
		{
			Piece(0,{94,Y,58.+J*14},{7,35,6},J%2 ? Oil : BrassLight,FRotator(0,0,-17),.38f);
			Piece(0,{37.-J*69,Y-S*2.,2},{45,6,3},J%2 ? Brass : Iron);
		}
		Piece(0,{106,Y,203},{35,46,61},Oil);
		Piece(1,{84,Y,203},{33,33,16},Brass,AlongX);
		Piece(2,{75,Y,203},{15,25,25},0x712f1c,Flat,.28f);
	}
	Fault=Group({0,0,0});
	Ready=Group({0,0,0});
	for (double S : {-1.,1.})
	{
		Piece(2,{70,S*274,203},{19,29,29},Red,Flat,3.f,Fault);
		Piece(2,{70,S*274,203},{19,29,29},Mint,Flat,2.f,Ready);
	}
	Lamp({-188,-167,320},0xffbe7f,306,817);
	Lamp({-83,204,278},0x86c3d6,221,668);
}

void ALockBench::Pedal(int32 Index)
{
	const double Y=166.*(Index-1);
	USceneComponent* Outline=Group({-134.,Y,0.});
	Highlights.Add(Outline);
	auto* Plate=Group({0.,0.,0.});
	Pedals.Add(Plate);
	if (Mode==Crane && Index!=1) return;
	const uint32 Color=Mode==Relay ? Keys[Index] : Mode==Crane ? BrassLight : 0x70b9aa;
	Piece(0,{-134,Y,2},{137,136,6},Oil,Flat,.08f,Plate);
	Piece(1,{-134,Y,6},{120,120,5},Iron,Flat,.08f,Plate);
	Piece(1,{-134,Y,10},{111,111,5},Color,Flat,.54f,Plate);
	Piece(1,{-134,Y,13},{97,97,4},Enamel,Flat,.08f,Plate);
	for (double S : {-1.,1.})
	{
		Piece(0,{0,67*S,7},{140,6,9},Bone,Flat,2.6f,Outline);
		Piece(0,{67*S,0,7},{6,140,9},Bone,Flat,2.6f,Outline);
		for (double V : {-1.,1.}) Piece(1,{-134+S*53.,Y+V*53.,7},{10,10,6},Brass,Flat,.08f,Plate);
	}
	if (Mode==Relay)
	{
		// One, two or three bars repeat on the sequencer for colour-blind players.
		for (int32 I=0; I<=Index; ++I) Piece(0,{-134,Y+(I-.5*Index)*23.,16},{62,14,3},Color,Flat,1.12f,Plate);
	}
	else if (Mode==Pump)
	{
		for (int32 I=0; I<3; ++I) Piece(0,{-134,Y,16},{84,8,4},Brass,FRotator(0.,60.*I,0.),.08f,Plate);
		Piece(1,{-134,Y,19},{28,28,6},Iron,Flat,.08f,Plate);
	}
	else
	{
		Piece(0,{-140,Y,16},{57,11,4},Color,Flat,1.1f,Plate);
		for (double S : {-1.,1.}) Piece(0,{-119,Y+14*S,16},{41,11,4},Color,FRotator(0,-S*45,0),1.1f,Plate);
	}
}

void ALockBench::SignalBoard()
{
	Piece(0,{136,0,227},{49,524,96},0x273b3b);
	Piece(0,{105,0,227},{14,475,80},Oil);
	Piece(0,{109,0,280},{92,558,8},PaintChips);
	for (double S : {-1.,1.})
	{
		Piece(1,{100,S*244.,227},{10,10,15},Brass,AlongX);
		Piece(0,{81,-223.,222.+S*10},{6,33,7},Bone,FRotator(0,0,S*36),.95f);
	}
	const int32 Count=Pattern.Num();
	for (int32 J=0; J<Count; ++J)
	{
		const double Y=(J-.5*(Count-1))*(bSecond ? 88. : 127.);
		const int32 Mark=Pattern[J];
		Piece(1,{98,Y,232},{68,68,22},Brass,AlongX);
		Piece(1,{84,Y,232},{57,57,12},Enamel,AlongX);
		Piece(1,{77,Y,232},{49,49,6},Keys[Mark],AlongX,.95f);
		for (int32 I=0; I<=Mark; ++I) Piece(0,{73,Y+(I-.5*Mark)*13.,232},{4,7,29},Oil);
		Piece(0,{93,Y,189},{26,63,12},Iron);
		Steps.Add(Piece(0,{78,Y,189},{11,60,9},Mint,Flat,2.6f));
	}
	for (double Y : {-166.,0.,166.})
	{
		Piece(0,{28,Y,2},{179,8,3},Iron);
		Piece(1,{-56,Y,6},{23,23,8},Brass);
	}
}

void ALockBench::Pipes()
{
	Piece(1,{134,0,219},{40,40,559},Brass,AlongY);
	Piece(1,{134,0,258},{16,16,559},PaintChips,AlongY);
	for (double S : {-1.,1.})
	{
		Piece(1,{134,238*S,189},{42,42,117},Enamel);
		Piece(1,{134,238*S,134},{53,53,12},Brass);
		Piece(1,{56,166*S,4},{11,11,223},Brass,AlongX);
		Piece(1,{61,83*S,5},{11,11,172},Brass,AlongY);
		Piece(1,{61,166*S,8},{21,21,16},Iron);
		Piece(1,{134,119*S,219},{61,61,9},PaintChips,AlongY);
	}
	Piece(1,{2,0,5},{11,11,114},Brass,AlongX);
	Piece(1,{61,0,9},{23,23,18},Iron);
	for (int32 I=0; I<3; ++I)
	{
		const double Y=(I-1)*166.;
		Piece(1,{117,Y,220},{115,115,48},Enamel,AlongX);
		Piece(1,{87,Y,220},{110,110,21},Brass,AlongX);
		Piece(1,{73,Y,220},{97,97,10},Oil,AlongX);
		Piece(1,{67,Y,220},{89,89,6},Bone,AlongX,.38f);
		for (int32 K=-3; K<=3; ++K)
		{
			const double A=23.*K;
			const double Rad=FMath::DegreesToRadians(A);
			Piece(0,{61,Y+35*FMath::Sin(Rad),220+35*FMath::Cos(Rad)},{7,8,14},
				K>0 ? 0x159a75 : K==0 ? Enamel : 0xce4823,FRotator(0,0,A),.39f);
		}
		auto* Pivot=Group({54,Y,220});
		Needles.Add(Pivot);
		Piece(0,{0,0,14},{6,6,43},Oil,Flat,.08f,Pivot);
		Piece(1,{47,Y,220},{15,15,11},Iron,AlongX);
		Piece(1,{64,Y,194},{21,21,14},Enamel,AlongX);
		Steps.Add(Piece(2,{56,Y,194},{13,17,17},Mint,Flat,2.8f));
	}
}

void ALockBench::Hoist()
{
	Piece(0,{105,0,264},{51,553,39},PaintChips);
	for (double Z : {242.,285.}) Piece(0,{105,0,Z},{71,570,9},Enamel);
	for (int32 I=-9; I<=9; ++I)
		Piece(0,{74,I*27.,264},{9,20,35},I%2 ? Oil : BrassLight,FRotator(0,0,-23),.35f);
	Carriage=Group({77,0,236});
	Piece(0,{0,0,0},{71,92,32},Oil,Flat,.05f,Carriage);
	for (double S : {-1.,1.})
	{
		Piece(1,{-26,29*S,8},{40,40,25},Iron,AlongX,.08f,Carriage);
		Piece(1,{-42,29*S,8},{22,22,10},Brass,AlongX,.15f,Carriage);
	}
	Chain=Piece(1,{77,0,214},{9,9,44},Iron);
	Magnet=Group({77,0,192});
	Piece(1,{0,0,10},{46,46,19},Oil,Flat,.06f,Magnet);
	Piece(1,{0,0,0},{88,88,22},PaintChips,Flat,.13f,Magnet);
	Piece(1,{0,0,-10},{91,91,7},BrassLight,Flat,1.7f,Magnet);
	Piece(1,{0,0,-15},{90,90,6},Iron,Flat,.14f,Magnet);
	Aim=Group({0,0,0});
	for (double S : {-1.,1.})
	{
		Piece(0,{0,S*63,8},{130,7,7},BrassLight,Flat,2.f,Aim);
		Piece(0,{S*63,0,8},{7,130,7},BrassLight,Flat,2.f,Aim);
		Piece(0,{-78,17*S,6},{47,10,7},BrassLight,FRotator(0,-S*46.,0),1.6f,Aim);
	}
	for (int32 I=0; I<(bSecond?2:1); ++I)
	{
		const double Y=I ? 166.:-166.;
		const double Side=I ? 1. : -1.;
		Piece(0,{77,Y,1},{122,121,4},Oil);
		Guard({77,Y,9},{104,105,18});
		// A spring pawl extending from each column holds the spool after a lift.
		Piece(0,{102,Side*266,107},{64,43,31},PaintChips);
		auto* Catch=Group({77,Side*256,107});
		Pawls.Add(Catch);
		Piece(0,{0,0,0},{44,85,10},Iron,Flat,.08f,Catch);
		Piece(0,{0,-37*Side,1},{52,10,11},BrassLight,Flat,.26f,Catch);
		auto* Load=Group({77,Y,0});
		Cargo.Add(Load);
		// Wound armatures with visible copper coils and a steel pickup plate.
		Piece(1,{0,0,34},{83,83,54},Brass,Flat,.13f,Load);
		for (int32 J=0; J<4; ++J) Piece(1,{0,0,14.+J*11.},{87,87,6},PaintChips,Flat,.1f,Load);
		for (double Z : {8.,58.}) Piece(1,{0,0,Z},{103,103,10},Iron,Flat,.11f,Load);
		Piece(1,{0,0,62},{55,55,6},Enamel,Flat,.15f,Load);
	}
}
