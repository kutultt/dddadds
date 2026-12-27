#include "BottomRoom.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr uint32 Iron=0x43505a, Edge=0x9ba69e, Dark=0x19252a, Wood=0xd99946, Cream=0xffe2aa;
	constexpr uint32 Teal=0x318486, Gold=0xffb02e, Green=0x6affcf, Rust=0x90432a, Copper=0xc47a49;
	const FRotator Cross(0,0,90), Axle(90,0,0), Flat(0,0,0);
	constexpr int32 Block=0, Pin=1, Bulb=2;

	// Dress a bay with the dented, vertex-painted salvaged parts used in the rest
	// of the pit. Only the guards and the local walking surface affect gameplay.
	void FindPart(ABottomRoom* Bay, const TCHAR* Name, FVector Offset, FRotator Facing, FVector Scale, USceneComponent* Parent=nullptr)
	{
		const FString Path=FString::Printf(TEXT("/Game/Meadow/SM_%s.SM_%s"),Name,Name);
		auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
		if (!Mesh) return;
		auto* Part=NewObject<UStaticMeshComponent>(Bay);
		Part->SetupAttachment(Parent ? Parent : Bay->GetRootComponent());
		Part->SetStaticMesh(Mesh);
		if (auto* Wet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Meadow/M_WetScrap.M_WetScrap")))
			Part->SetMaterial(0,Wet);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetRelativeTransform(FTransform(Facing,Offset,Scale));
		Part->RegisterComponent();
	}
}

void ABottomRoom::Arrow(FVector Top,uint32 Ink,USceneComponent* Parent)
{
	for (double S:{-1.,1.}) Piece(Block,Top+FVector(0,S*14,0),{8,37,2},Ink,FRotator(0,S*33,0),.72f,Parent);
}

void ABottomRoom::Build(int32 Which,ADepthNode* Exit)
{
	Kind=Which;
	Gate=Exit;
	const bool Lab=!Gate;
	if (Lab)
	{
		Piece(Block,{0,0,-30},{3200,2050,60},Iron);
		Piece(Block,{1300,0,390},{60,2050,840},Iron);
		Piece(Block,{-1510,0,390},{60,2050,840},Iron);
		for (double S:{-1.,1.}) Piece(Block,{0,990*S,390},{3050,60,840},Iron);
		Guard({1300,0,390},{60,2050,840});
		Guard({-1510,0,390},{60,2050,840});
		Lamp({-350,-50,780},0xffe3cc,900,2200);
	}

	const uint32 Skin=Kind==Ruler ? 0x475457 : Kind==Bridge ? 0x376360 : 0x405568;
	const uint32 Stripe=Kind==Ruler ? Copper : Kind==Bridge ? 0xa85337 : 0xd48b37;
	const double Height=Kind==Ruler ? 190. : 192.;
	const double Lip=Kind==Ruler ? 259. : 232.;
	const double Wing=Lab ? 330. : 189.;
	for (double S:{-1.,1.})
	{
		if (Lab) Guard({0,S*990,390},{3050,60,840});
		for (double X:{-944.,479.})
		{
			Guard({X,S*1074,288},{59,1468,576});
			Piece(Block,{X,S*(340+Wing),288},{59,2*Wing,576},Skin);
			Piece(Block,{X-30,S*(340+Wing),121},{8,2*Wing,64},Rust);
			Piece(Pin,{X-34,S*383,289},{67,67,578},Stripe);
			for (double Z:{82.,369.,530.}) Piece(Pin,{X-34,S*383,Z},{78,78,22},Iron);
		}
		// Recessed cast-iron frames and a steam main running through each end.
		Guard({-226,S*361,195},{1436,42,390});
		Piece(Block,{-226,S*367,185},{1436,54,370},Skin);
		Piece(Block,{-226,S*339,100},{1436,6,126},Rust);
		Piece(Pin,{-226,S*368,396},{63,63,1436},Stripe,Axle);
		Piece(Pin,{-226,S*339,341},{17,17,1436},Copper,Axle);
		for (int I=0;I<4;++I)
		{
			const double X=-805+389.*I;
			Piece(Block,{X,345*S,189},{29,30,378},Iron);
			Piece(Pin,{X,368*S,396},{78,78,29},Dark,Axle);
			Piece(Pin,{X,326*S,287},{13,13,12},Edge,Cross);
		}
		const double BeaconX=S<0 ? -571. : 133.;
		Piece(Block,{BeaconX,S*326,335},{72,27,124},Dark);
		Piece(Pin,{BeaconX,S*311,336},{36,36,71},S<0 ? 0xffae44 : 0x9ed7ce,Flat,2.1f);
		for (double Z:{298.,373.}) Piece(Pin,{BeaconX,311*S,Z},{56,56,11},Copper);
		// The exit is flanked by indicator lights, which turn green only after landing.
		Piece(Pin,{435,S*248,Height+63},{32,32,126},Iron);
		Piece(Pin,{435,S*248,Height+116},{47,47,12},Copper);
		Piece(Bulb,{435,S*248,Height+138},{33,33,44},0x97391e,Flat,.35f);
		Piece(Pin,{435,S*248,Height+158},{38,38,9},Dark);
	}
	Status=Group({435,0,Height+2});
	for (double S:{-1.,1.}) Piece(Bulb,{0,S*248,136},{35,35,45},Green,Flat,2.f,Status);
	// A few large broken objects change the silhouette rather than filling the
	// walking surface with props. Keep the sight line from the approach open.
	FindPart(this,TEXT("RallyTire"),{-95,385,479},{-9,0,90},FVector(.63));
	FindPart(this,TEXT("TinCan"),{-663,-527,603},{12,-62,4},FVector(.57));
	FindPart(this,Kind==Bridge ? TEXT("RedFridge") : Kind==Blower ? TEXT("RetroTV") : TEXT("WindupCar"),
		{238,-585,516},{-8,-57,7},FVector(.62));
	Lamp({-543,-180,469},0xffbe73,457,969);
	Lamp({187,168,480},0x89d9d2,402,962);
	Lamp({-215,36,612},0xffdfb6,417,1050);

	// The top of the stack is a weathered three-plank skid. The mesh origin is
	// its upper face, so it can match the same lip as the walking surface.
	Piece(Block,{(Lip+666)*.5,0,(Height-24)*.5},{666-Lip,675,Height-24},Iron);
	FindPart(this,TEXT("Offcut"),{(Lip+666)*.5,0,Height},{0,90,0},{.955,(666-Lip)/353.,.72});
	Piece(Block,{Lip-5,0,Height-33},{11,675,38},Rust);
	for (double S:{-1.,1.})
	{
		Piece(Block,{Lip-12,238*S,Height-68},{9,72,125},Copper);
		Piece(Pin,{Lip-21,238*S,Height-38},{19,19,14},Dark,Axle);
		Piece(Block,{Lip-9,146*S,Height-15},{9,64,12},Gold,Flat,.48f);
	}
	if (Kind==Ruler) MakeRuler();
	else
	{
		// A propped sheet of steel leads up to the lip above a sunken pipe trench.
		Piece(Block,{-384,0,89},{428,672,178},Iron);
		Piece(Block,{-760,0,86},{380,672,17},Skin,FRotator(30,0,0));
		for (double S:{-1.,1.})
		{
			Piece(Block,{-765,S*290,98},{382,15,4},Stripe,FRotator(30,0,0));
			Piece(Block,{-384,S*320,179},{428,26,27},Rust);
		}
		for (int I=-3;I<=3;++I)
			Piece(Block,{-764.+I*42,0,97.+I*24.3},{6,543,3},Edge,FRotator(30,0,0));
		Piece(Block,{31,0,12},{402,679,20},Dark);
		for (int I=0;I<6;++I)
			Piece(Pin,{-117.+I*58,0,35},{38,38,660},I%3==0 ? Rust : Iron,Cross);
		Lamp({30,-150,76},0xe37035,63,371);
		if (Kind==Bridge) MakeDoor();
		else MakeFan();
	}
	ResetPuzzle(true);
}

void ABottomRoom::MakeRuler()
{
	// A brass-bound yardstick balanced on a salvaged drive shaft.
	Ramp=Piece(Block,{-465,0,0},{390,280,14},0x81563b);
	Device=Group({0,0,75});
	Piece(Pin,{0,0,37},{74,74,322},Rust,Cross);
	Piece(Pin,{0,0,37},{46,46,339},Copper,Cross);
	Piece(Pin,{0,0,37},{20,20,351},Dark,Cross);
	Piece(Block,{0,0,-9},{540,280,18},Wood,Flat,.09f,Device);
	Piece(Block,{0,88,.4},{538,103,1.1},0xeab962,Flat,.07f,Device);
	Piece(Block,{0,-96,.6},{536,4,1.4},0x93412c,Flat,.08f,Device);
	for (int I=-12;I<=12;++I)
	{
		const double Line=I%5==0 ? 62. : I%2 ? 23. : 35.;
		Piece(Block,{20.*I,139.-Line*.5,1.3},{I%5==0 ? 6. : 3.,Line,1.3},0x432918,Flat,.025f,Device);
	}
	for (double S:{-1.,1.})
	{
		Piece(Block,{S*260,0,-8},{20,281,20},Copper,Flat,.095f,Device);
		Piece(Pin,{S*230,-61,1},{34,34,3},0x775334,Flat,.03f,Device);
		Piece(Pin,{S*230,-61,3},{20,20,3},0x3c2820,Flat,.03f,Device);
		// The two metal straps of the weight match the brass borders of its seat.
		Piece(Block,{-211+S*48,-67,2},{7,101,4},Gold,Flat,.84f,Device);
		Piece(Block,{-211,-67+S*48,2},{101,7,4},Gold,Flat,.84f,Device);
	}
	Piece(Pin,{0,0,1.5},{46,46,3},Copper,Flat,.08f,Device);
	Piece(Pin,{0,0,3.5},{21,21,3},Dark,Flat,.08f,Device);

	// Riveted cast iron, a lifting boss and a transverse grip at paw height.
	Box=Group({0,0,0});
	Piece(Block,{0,0,30},{79,86,57},0x374853,Flat,.075f,Box);
	Piece(Block,{0,0,5},{82,91,10},Rust,Flat,.08f,Box);
	Piece(Block,{0,0,61},{81,89,8},Iron,Flat,.08f,Box);
	for (double S:{-1.,1.})
	{
		Piece(Block,{0,S*31,33},{82,13,67},Gold,Flat,.4f,Box);
		Piece(Pin,{-42,S*31,19},{8,8,7},Dark,Axle,.05f,Box);
		Piece(Pin,{-43,S*30,52},{11,11,13},Rust,Axle,.1f,Box);
	}
	Piece(Pin,{0,0,67},{37,37,8},Copper,Flat,.31f,Box);
	Piece(Pin,{0,0,74},{22,22,11},Gold,Flat,.33f,Box);
	Piece(Pin,{-47,0,52},{10,10,69},Cream,Cross,.25f,Box);
}

void ABottomRoom::MakeDoor()
{
	FindPart(this,TEXT("Offcut"),{-384,0,192},{0,90,0},{.94,1.21,.25});
	Device=Group({-170,0,192});
	Piece(Pin,{-171,0,177},{31,31,272},Rust,Cross);
	// The positive local Z face is both the front of the upright door and
	// the exposed walking surface when it swings down.
	Piece(Block,{204,0,-24},{407,219,10},Dark,Flat,.07f,Device);
	Piece(Block,{204,0,-12},{408,222,19},0xe3cf9a,Flat,.075f,Device);
	Piece(Block,{204,0,-5},{396,210,10},0xb64736,Flat,.085f,Device);
	Piece(Block,{284,0,.5},{8,207,2},0x5f322d,Flat,.08f,Device);
	Piece(Block,{288,0,1},{3,207,2},Copper,Flat,.1f,Device);
	for (double S:{-1.,1.})
	{
		Piece(Pin,{0,S*86,-15},{35,35,43},Copper,Cross,.18f,Device);
		Piece(Block,{35,S*85,.8},{58,27,4},Iron,Flat,.08f,Device);
		Piece(Pin,{53,S*85,3.4},{12,12,3},Edge,Flat,.1f,Device);
		Piece(Pin,{156+S*45,86,5},{13,13,10},Iron,Flat,.14f,Device);
	}
	Piece(Pin,{156,86,10},{9,9,104},0xe5e3c5,Axle,.24f,Device);
	Piece(Block,{359,66,1},{17,47,3},Cream,Flat,.15f,Device);
	Piece(Block,{359,66,3},{7,37,2},Rust,Flat,.18f,Device);
	// An old sunset postcard, corner magnet and a few chips of missing enamel.
	Piece(Block,{215,-28,1},{75,91,2},Cream,FRotator(0,10,0),.18f,Device);
	Piece(Block,{218,-28,2.3},{57,79,1},Teal,FRotator(0,10,0),.16f,Device);
	Piece(Pin,{226,-48,3.3},{28,28,2},Gold,Flat,.4f,Device);
	Piece(Block,{198,-27,3.7},{12,78,2},Iron,FRotator(0,10,0),.08f,Device);
	Piece(Pin,{247,-19,5},{19,19,7},0x68ccbc,Flat,.22f,Device);
	for (int I=0;I<6;++I)
		Piece(Bulb,{68.+58*I,I%2 ? -101. : 101.,1},{15.+2*I,5.+(I%3)*3,2},I%2 ? Rust : Copper,Flat,.08f,Device);

	// A cuttable rope on a belaying pin. All the fibers share the cut state.
	Cord=Group({-286,-130,192});
	Piece(Pin,{-286,-130,196},{54,54,10},Dark);
	Piece(Pin,{-286,-130,236},{27,27,88},Rust);
	Piece(Pin,{-286,-130,281},{36,36,7},Copper);
	Piece(Pin,{-286,-130,283},{21,21,7},Edge);
	const FVector Knot(0,0,77), Cable(116,26,326);
	const FQuat Winding=FQuat::FindBetweenNormals(FVector::UpVector,Cable.GetSafeNormal());
	Piece(Pin,Knot+Cable*.5,{12,12,Cable.Size()},0xba6025,Winding.Rotator(),.12f,Cord);
	for (int I=0;I<5;++I)
		Piece(Pin,{0,0,60.+I*6},{37,37,6},I%2 ? 0xd8752e : Gold,Flat,.64f,Cord);
	FVector Last=Knot+Winding.RotateVector({6.,0.,0.});
	for (int I=1;I<=18;++I)
	{
		const double Phase=I*(2.*PI/3.);
		const FVector Here=Knot+Cable*(I/18.)+Winding.RotateVector({6.*FMath::Cos(Phase),6.*FMath::Sin(Phase),0});
		const FVector Thread=Here-Last;
		Piece(Pin,(Last+Here)*.5,{8,8,Thread.Size()+3},Gold,
			FQuat::FindBetweenNormals(FVector::UpVector,Thread.GetSafeNormal()).Rotator(),.58f,Cord);
		Last=Here;
	}
	Piece(Pin,{397,-102,4},{23,23,8},Copper,Flat,.15f,Device);
}

void ABottomRoom::MakeFan()
{
	// Sink the motor into the press bed. Only the thin grille projects above
	// the deck, so Pip's paws and any dropped cell rest at the right height.
	Piece(Block,{-384,0,181},{428,660,6},Dark);
	for (double S:{-1.,1.})
		Piece(Block,{-384,S*220,188},{428,212,8},Iron);
	Piece(Block,{-520,0,188},{156,228,8},Iron);
	Piece(Block,{-193,0,188},{46,228,8},Iron);
	Piece(Pin,{-329,0,187},{228,228,10},Copper);
	Piece(Pin,{-329,0,190},{217,217,6},Edge);
	Piece(Pin,{-329,0,192},{205,205,3},Dark);
	Blades=Group({-329,0,195});
	for (int I=0;I<5;++I)
	{
		const FRotator R(0,72.*I,0);
		Piece(Bulb,R.RotateVector(FVector(55,9,0)),{92,52,3},Teal,FRotator(0,72.*I+21.,0),.34f,Blades);
		Piece(Bulb,R.RotateVector(FVector(63,26,1)),{52,8,2},0x97ddd1,FRotator(0,72.*I+15.,0),.23f,Blades);
	}
	Piece(Pin,{-329,0,196},{52,52,6},Iron);
	Piece(Pin,{-329,0,200},{29,29,4},Copper);
	for (int I=-3;I<=3;++I)
		Piece(Pin,{-329+I*26.,0,198},{3,3,2*FMath::Sqrt(11449.-I*I*676.)},Edge,Cross);
	for (double S:{-1.,1.}) Piece(Pin,{-329,S*53,200},{3,3,190},Edge,Axle);

	Air=Group({-260,0,208});
	for (double S:{-1.,1.})
	{
		Arrow({-292,S*134,194},Cream,nullptr);
		Piece(Block,{-331,S*134,193},{31,7,2},Gold,Flat,.4f);
		// These lit streaks rise only while the rotor is powered.
		Piece(Bulb,{-27,S*58,3},{66,4,4},Green,FRotator(25,0,0),1.5f,Air);
		Piece(Bulb,{-6,S*24,21},{49,3,3},Green,FRotator(19,0,0),1.7f,Air);
	}
	Arrow({0,0,0},Green,Air);

	// Insulated feed and return leads come out of the back of the socket.
	for (double S:{-1.,1.})
	{
		const uint32 Jacket=S<0 ? 0xb93228 : Dark;
		const FVector A(-261,159+S*13,215), B(-216,123+S*13,205), C(-248,62+S*13,193);
		auto Lead=[&](FVector StartPoint,FVector EndPoint)
		{
			const FVector Run=EndPoint-StartPoint;
			Piece(Pin,(StartPoint+EndPoint)*.5,{10,10,Run.Size()+5},Jacket,
				FQuat::FindBetweenNormals(FVector::UpVector,Run.GetSafeNormal()).Rotator());
		};
		Lead(A,B);
		Lead(B,C);
	}
	Piece(Block,{-275,181,240},{65,114,96},0x985437);
	Piece(Block,{-275,181,198},{84,129,15},Dark);
	Piece(Block,{-275,181,286},{78,123,8},Copper);
	Piece(Block,{-311,181,251},{10,85,48},Dark);
	Piece(Block,{-324,181,230},{31,88,9},Teal);
	for (double S:{-1.,1.}) Piece(Block,{-322,181+S*35,251},{24,9,43},Gold,Flat,.59f);
	Piece(Block,{-312,196,251},{9,13,4},Cream,Flat,.43f);
	Piece(Block,{-312,196,251},{9,4,13},Cream,Flat,.43f);
	Piece(Block,{-312,166,251},{9,13,4},Cream,Flat,.43f);
	Powered=Group({-302,181,291});
	Piece(Block,{0,0,0},{24,92,8},Green,Flat,1.6f,Powered);

	// Matching gold bands, a dark cap and an asymmetric positive terminal.
	Battery=Group({0,0,0});
	Piece(Pin,{0,0,0},{32,32,58},Gold,Cross,.78f,Battery);
	Piece(Pin,{0,17,0},{33,33,17},Dark,Cross,.1f,Battery);
	Piece(Pin,{0,30,0},{15,15,7},Cream,Cross,.45f,Battery);
	for (double S:{-1.,1.}) Piece(Pin,{0,S*26,0},{34,34,4},Edge,Cross,.2f,Battery);
	for (const FRotator& Face:{Flat,FRotator(-90,0,0)})
	{
		const FVector Pos=Face.RotateVector({-16,-6,0});
		Piece(Block,Pos,{2,5,17},Dark,Face,.05f,Battery);
		Piece(Block,Pos,{2,17,5},Dark,Face,.05f,Battery);
	}
}
