#include "BottomCrossing.h"
#include "Components/SceneComponent.h"

namespace
{
	constexpr uint32 Rivet=0xB0A38A, Black=0x181F24, TinPlate=0x728082, Iron=0x354048;
	constexpr uint32 Oxide=0x81371F, Copper=0xBE6838, PaintBlue=0x21615F;
	constexpr uint32 OldGold=0xEBAB45, AmberGlow=0xFFD779, Aqua=0x73F4CB;
	const FRotator AlongX(90.,0,0), AlongY(0,0,90.), Flat(0,0,0);
}

void ABottomCrossing::BuildBank()
{
	const bool Water=Type!=Tin;
	const uint32 Trim=Type==Lids ? PaintBlue : Type==Plank ? 0x704633 : Oxide;
	const double SurfaceHeight=Water ? Deck : Shelf;
	// The old boiler casings physically funnel the mouse onto the playable section.
	for (double S:{-1.,1.})
	{
		Guard({-102.,S*521.,254},{1660,442,508});
		Piece(0,{-102.,S*501.,177},{1660,402,354},Iron);
		Piece(0,{-102.,S*502.,366},{1660,404,24},Trim);
		Piece(1,{-102.,S*391.,417},{127,127,1658},Trim,AlongX);
		Piece(1,{-102.,S*365.,499},{40,40,1658},Copper,AlongX);
		Piece(1,{-102.,S*309.,SurfaceHeight+113},{22,22,1655},Black,AlongX);
		for (int I=0;I<4;++I)
		{
			const double X=-799.+463.*I;
			Piece(1,{X,391.*S,417},{143,143,29},TinPlate,AlongX);
			Piece(0,{X,302.*S,178},{34,18,356},Trim);
			Piece(0,{X,291.*S,270},{22,6,17},Rivet);
		}
		// Hooded sidelights outline both banks without a painted trail.
		for (double X:{-508.,388.})
		{
			Piece(0,{X,299.*S,218},{59,37,101},Black);
			Piece(1,{X,277.*S,219},{27,27,68},AmberGlow,Flat,1.85f);
			Piece(0,{X,283.*S,258},{54,49,11},Trim);
		}
	}
	Lamp({-430.,-145.,445.},0xFFD49B,560.f,1015.f);
	Lamp({320.,188.,460.},Water ? 0x73CCC9 : 0xFFD893,584.f,1090.f);
	auto Walkway=[&](double X0,double X1,double Height0,double Height1,uint32 Color)
	{
		const double Dx=X1-X0, Dz=Height1-Height0;
		const double Span=FMath::Sqrt(Dx*Dx+Dz*Dz);
		const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Dz,Dx));
		const FRotator Tilt(Angle,0,0);
		const FVector Mid((X0+X1)*.5,0.,(Height0+Height1)*.5);
		Piece(0,Mid-Tilt.RotateVector({0,0,11}),{Span,600,22},Color,Tilt);
		for (double S:{-1.,1.})
			Piece(0,Mid+FVector(0,S*264.,1),{Span,10,3},OldGold,Tilt,.22f);
	};
	auto Sill=[&](double X)
	{
		Piece(0,{X,0,SurfaceHeight-12},{24,597,24},Trim);
		for (int I=-4;I<=4;++I)
			Piece(1,{X,I*65.,SurfaceHeight},{11,11,3},Rivet);
	};
	if (Water)
	{
		Walkway(-925,-630,0,Deck,TinPlate);
		Walkway(-630,Back,Deck,Deck,Iron);
		Piece(0,{Back-15,0,57},{30,600,114},Black);
		Walkway(Front,470,Deck,Deck,Iron);
		Sill(Back-12);
		Piece(0,{Front+15,0,57},{30,600,114},Black);
		for (double S:{-1.,1.})
		{
			Piece(1,{0,S*281.,62},{39,39,750},Oxide,AlongX);
			Piece(1,{S*174,S*281.,62},{47,47,31},TinPlate,AlongX);
		}
		Piece(0,{Hinge,0,22},{720,600,40},0x102E32,Flat,.087f);
		// Small scrap islands cling to the wall of the flooded sluice.
		for (int I=0;I<7;++I)
		{
			const double S=I%2==0 ? -1. : 1.;
			Piece(0,{-307.+I*93.,S*(210.+I*4.),43.},{I%2?31.:53.,16,7},I%3?Copper:Rivet,FRotator(5,139.*I,7));
		}
	}
	else
	{
		Piece(0,{(Face+400)*.5,0,Shelf*.5},{400.-Face,600,Shelf},Oxide);
		Walkway(Face,400,Shelf,Shelf,Iron);
	}
	Walkway(Water ? 470. : 400.,716,SurfaceHeight,0,TinPlate);
	Sill((Water?Front:Face)+12.);
}

void ABottomCrossing::BuildLids()
{
	// Corrugated jar caps with their pressed centre and the curled rim.
	for (int I=0;I<3;++I)
	{
		auto* G=Group(FVector::ZeroVector);
		Floats.Add(G);
		const uint32 Enamel=I==1 ? Oxide : PaintBlue;
		Piece(1,{0,0,-68},{130,130,116},Iron,Flat,.04f,G);
		Piece(1,{0,0,-36},{139,139,14},Copper,Flat,.05f,G);
		Piece(1,{0,0,-16},{164,164,24},Enamel,Flat,.1f,G);
		Piece(1,{0,0,-4},{164,164,9},OldGold,Flat,.26f,G);
		Piece(1,{0,0,-2},{148,148,5},Enamel,Flat,.15f,G);
		Piece(1,{0,0,.9},{104,104,1.5},Rivet,Flat,.08f,G);
		Piece(1,{0,0,1.9},{95,95,1.6},Enamel,Flat,.16f,G);
		Piece(1,{0,0,3},{28,28,2},OldGold,Flat,.22f,G);
		for (int J=0;J<12;++J)
		{
			const FRotator R(0,30.*J,0);
			Piece(0,R.RotateVector({81,0,-19}),{6,13,15},TinPlate,R,.05f,G);
		}
	}
}

void ABottomCrossing::BuildTin()
{
	TinBody=Group({TinStart,0,0});
	// A sardine tin standing on its base. The rolled rim, striped label and pull tab
	// all travel with the solid support used by the walking pawn.
	Piece(1,{0,0,34},{141,141,62},TinPlate,Flat,.1f,TinBody);
	Piece(1,{0,0,34},{143,143,45},Oxide,Flat,.17f,TinBody);
	for (double H:{6.,62.})
	{
		Piece(1,{0,0,H},{146,146,9},Rivet,Flat,.18f,TinBody);
		Piece(1,{0,0,H+(H<30. ? 9. : -9.)},{144,144,5},OldGold,Flat,.36f,TinBody);
	}
	Piece(1,{0,0,66},{141,141,4},OldGold,Flat,.25f,TinBody);
	Piece(1,{0,0,68},{127,127,2},TinPlate,Flat,.09f,TinBody);
	Piece(1,{0,0,69.4},{104,104,1.6},Iron,Flat,.08f,TinBody);
	Piece(1,{0,0,70.6},{99,99,1.6},TinPlate,Flat,.08f,TinBody);
	Piece(1,{-12,0,73},{54,31,4},Rivet,Flat,.21f,TinBody);
	Piece(1,{-21,0,75.5},{22,18,2},Iron,Flat,.07f,TinBody);
	Piece(1,{8,0,75},{10,10,4},OldGold,Flat,.16f,TinBody);
	for (double S:{-1.,1.})
	{
		Piece(0,{-73.,S*11.,34},{2,24,6},AmberGlow,FRotator(0,0,S*29.),.39f,TinBody);
		Piece(0,{-155,S*82.,3},{549,7,6},Copper);
		Piece(0,{TinStop,94.*S,9},{79,17,18},Iron);
		Piece(0,{TinStop,94.*S,19},{63,10,3},OldGold,Flat,.41f);
		Piece(0,{Face-5,S*94.,73},{10,23,115},Black);
		Piece(0,{Face-12,S*94.,73},{5,12,83},OldGold,Flat,.34f);
	}
	Piece(1,{TinStop,0,1},{149,149,2},OldGold,Flat,.25f);
	Piece(1,{TinStop,0,2.5},{136,136,2},Iron);
	Indicator=Group({Face-17.,0.,92.});
	for (double S:{-1.,1.})
		Piece(0,{0,S*94.,-19.},{7,14,87},Aqua,Flat,1.55f,Indicator);
}

void ABottomCrossing::BuildPlank()
{
	Timber=Group({Hinge,0,Deck});
	// A split oak board on a loose horizontal axle. The wood and metal straps
	// rotate together using the same pivot that determines foot contact.
	Piece(1,{Hinge,0,86},{46,46,766},Iron,AlongX);
	Piece(1,{Hinge,0,83},{66,66,560},Oxide,AlongY);
	for (double S:{-1.,1.})
	{
		Piece(1,{Hinge,S*88.,84.},{79,79,25},Rivet,AlongY);
		Piece(0,{Hinge,S*88.,72.},{98,21,55},Iron);
	}
	Piece(0,{0,0,-14.},{720,122,28},0x8B5234,Flat,.09f,Timber);
	for (int I=0;I<7;++I)
	{
		const double Y=-51.+I*16.5;
		const double Shift=I%2==0 ? -76. : 72.;
		Piece(0,{Shift,Y,.4},{215.+38.*I,1.8,.9},I%3?0x693725:0xA7734C,FRotator(0,.54*Shift/72.,0),.07f,Timber);
	}
	for (double X:{-311.,0.,311.})
	{
		Piece(0,{X,0,-12.},{27,125,28},Iron,Flat,.11f,Timber);
		for (double S:{-1.,1.})
			Piece(1,{X,S*45,3.},{12,12,4},OldGold,Flat,.18f,Timber);
	}
}