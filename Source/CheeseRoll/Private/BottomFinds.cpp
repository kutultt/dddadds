#include "BottomFinds.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ABottomFinds::ABottomFinds()
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mist(
		TEXT("/Engine/Engine_MI_Shaders/M_Shader_SimpleTranslucent.M_Shader_SimpleTranslucent"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Thin=Mist.Object;
	Plane=Quad.Object;
}

UMaterialInstanceDynamic* ABottomFinds::MistMaterial(bool Marble)
{
	if (!Marble)
	{
		auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Meadow/M_SoftMote.M_SoftMote"));
		if (!Base) return nullptr;
		auto* Mist=UMaterialInstanceDynamic::Create(Base,this);
		Mist->SetVectorParameterValue(TEXT("Ink"),FLinearColor(.92f,.54f,.16f));
		Mist->SetScalarParameterValue(TEXT("Strength"),.12f);
		return Mist;
	}
	if (!Thin) return nullptr;
	constexpr int Side=4;
	TArray<FColor> Pixels;
	Pixels.Init(FColor(69,208,222,66),Side*Side);
	const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));
	auto* Texture=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,Bytes);
	if (!Texture) return nullptr;
	Texture->SRGB=true;
	Texture->UpdateResource();
	auto* Mat=UMaterialInstanceDynamic::Create(Thin,this);
	Mat->SetTextureParameterValue(TEXT("Diffuse"),Texture);
	return Mat;
}

void ABottomFinds::Model(int32 Id,USceneComponent* Parent)
{
	const FRotator Flat=FRotator::ZeroRotator;
	const uint32 Brass=0xf9b44e, Ivory=0xffeabc, Shade=0x7a4127;
	auto Add=[&](int32 Type,FVector P,FVector Size,uint32 Color,FRotator Angle=FRotator::ZeroRotator,float Glow=.22f)
	{
		return Piece(Type,P,Size,Color,Angle,Glow,Parent);
	};
	switch (Id)
	{
	case 0: // Button with two crossed strands through four recessed eyelets.
		Add(1,{0,0,1},{51,51,8},0xae3130);
		Add(1,{0,0,5},{48,48,3},0xff805a);
		Add(1,{0,0,6},{39,39,2},0xb12d37);
		for (double X:{-8.,8.}) for(double Y:{-8.,8.})
		{
			Add(1,{X,Y,7},{9,9,1.3},0x642126);
			Add(1,{X,Y,7.7},{6,6,1.3},0x251928);
		}
		for (double S:{-1.,1.}) Add(2,{0,0,9.+S},{26,3.5,3.5},Ivory,FRotator(0,45*S,0));
		break;
	case 1: // Scalloped postal stamp with a sunset over the mountains.
		Add(0,{0,0,0},{42,55,2},Ivory);
		for (double S:{-1.,1.})
		{
			for (int K=-4;K<=4;++K) Add(1,{20*S,K*6.,0},{6,6,2},Ivory);
			for (int K=-3;K<=3;++K) Add(1,{K*6.,26*S,0},{6,6,2},Ivory);
		}
		Add(0,{0,0,1.3},{36,48,1},0x22405e);
		Add(0,{0,0,2},{33,45,1},0x309495);
		Add(1,{5,-8,2.9},{16,16,1},0xffbd46,Flat,.5f);
		Add(0,{-4,0,3.5},{17,17,1},0x175473,FRotator(0,45,0));
		Add(0,{-6,-9,4},{14,14,1},0x214261,FRotator(0,45,0));
		Add(0,{-12,0,5},{5,44,1},Ivory);
		for(int K=0;K<3;++K) Add(0,{K*3.+4,14,4},{1,19,1},0x1f2d40,FRotator(0,12,0));
		break;
	case 2: // An embossed brass coin with a five-pointed star.
		Add(1,{0,0,0},{48,48,7},Shade);
		Add(1,{0,0,3},{49,49,2},0xfed57f);
		Add(1,{0,0,4},{44,44,1},0xaf652d);
		Add(1,{0,0,5},{39,39,1},Brass);
		Add(1,{0,0,6},{33,33,1},0xb3732a);
		for(int K=0;K<5;++K)
		{
			const FRotator Q(0,K*72.,0);
			Add(2,Q.RotateVector({6,0,7}),{19,7,2},Ivory,Q,.37f);
		}
		break;
	case 3: // Coloured ribbon in the centre of a glass marble.
		Add(2,{0,0,0},{24,24,24},0x145775);
		for(int K=0;K<10;++K)
		{
			const FRotator Q(0,K*24.,0);
			Add(2,Q.RotateVector({10,0,K*2.-9}),{8,10,6},K<6?0x4dfde8:0xffb537,Q,.58f);
		}
		if (auto* Glass=MistMaterial(true)) Add(2,{0,0,0},{41,41,41},0x51e0d5)->SetMaterial(0,Glass);
		Add(2,{-11,-8,14},{8,7,5},0xe2fffb,Flat,2.2f);
		Add(2,{-16,-2,12},{3,3,3},Ivory,Flat,2.f);
		break;
	case 4: // Old warded key with a hollow bow and stepped teeth.
		for (int K=0;K<12;++K)
		{
			const FRotator Q(0,K*30.,0);
			Add(0,FVector(0,-18,1)+Q.RotateVector({12,0,0}),{6,8,6},Brass,Q);
		}
		Add(1,{0,14,1},{7,7,43},Brass,FRotator(0,0,90));
		for (double Y:{-4.,2.,21.}) Add(1,{0,Y,1},{11,11,3},Ivory,FRotator(0,0,90));
		Add(0,{-5,26,1},{11,6,6},Brass);
		Add(0,{-7,33,1},{16,5,6},Brass);
		break;
	}
}

void ABottomFinds::Install(FVector Position,int32 Id)
{
	if (Id<0 || Id>=5 || Memories[Id].Item.IsValid()) return;
	auto& Find=Memories[Id];
	Find.Position=Position;
	const double Heights[]={13,13,14,21,9};
	auto* Item=Group(Position+FVector(0,0,Heights[Id]));
	Find.Item=Item;
	Item->SetRelativeRotation(FRotator(Id==3 ? 0. : Id==4 ? 11. : 23.,14*Id-23.,0));
	Model(Id,Item);
	auto* Spark=Group(Position+FVector(0,0,67));
	Find.Spark=Spark;
	for(double A:{0.,90.})
		Piece(2,{0,0,0},{3,3,20},0xffb638,FRotator(0,0,A),3.2f,Spark);
	Piece(2,{7,0,0},{3,3,12},0xffda70,FRotator(90,0,0),2.6f,Spark);
	Piece(2,{0,-11,9},{4,4,4},0xffb333,FRotator::ZeroRotator,2.f,Spark);
	Find.Halo=Lamp(Position+FVector(0,0,72),0xffb657,12.f,195.f);
	Find.Halo->SetVisibility(false);
	Spark->SetVisibility(false,true);
}

int32 ABottomFinds::Check(float Dt,FVector Pip,uint8 Mask)
{
	Clock=FMath::Fmod(Clock+Dt,20.f*PI);
	if (Age<2.f) Advance(Dt);
	int32 Found=-1;
	for (int32 Id=0;Id<5;++Id)
	{
		auto& Find=Memories[Id];
		if (!Find.Item.IsValid()) continue;
		const double D=FVector::DistSquared2D(Pip,Find.Position);
		bool Hidden=(Mask & (1<<Id))!=0;
		if (!Hidden && Found<0 && D<FMath::Square(93.) && FMath::Abs(Pip.Z-Find.Position.Z)<132.)
		{
			const FCollisionQueryParams Params(SCENE_QUERY_STAT(CollectMemory),false,this);
			if (!GetWorld()->LineTraceTestByChannel(Pip,Find.Position+FVector(0,0,25),ECC_Visibility,Params))
			{
				Found=Id;
				Hidden=true;
			}
		}
		if (Find.Hidden!=Hidden)
		{
			Find.Item->SetVisibility(!Hidden,true);
			Find.Hidden=Hidden;
		}
		const bool Near=!Hidden && D<FMath::Square(940.);
		if (Find.Near!=Near)
		{
			Find.Spark->SetVisibility(Near,true);
			Find.Halo->SetVisibility(Near);
			Find.Near=Near;
		}
		if (!Near) continue;
		const float T=Clock*2.6f+Id;
		Find.Spark->SetRelativeLocationAndRotation(Find.Position+FVector(0,0,65.+6.*FMath::Sin(T)),FRotator(0,T*32.,0));
		Find.Spark->SetRelativeScale3D(FVector(.8+.33*FMath::Sin(T*2.f)));
	}
	return Found;
}

void ABottomFinds::Sniff(FVector From,FVector To)
{
	if (Puffs.IsEmpty() && Motes.IsEmpty())
	{
		// Allocate once. A second press reuses these particles instead of spawning a trail actor.
		if (auto* Mist=MistMaterial(false))
		{
			for (int I=0;Plane && I<20;++I)
			{
				auto* Quad=Piece(0,From,{1,1,1},0xffb946);
				Quad->SetStaticMesh(Plane);
				Quad->SetMaterial(0,Mist);
				Quad->SetCastShadow(false);
				Puffs.Add(Quad);
			}
		}
		for (int I=0;I<17;++I)
		{
			auto* Dot=Piece(2,From,{1,1,1},I%3 ? 0xffaa33 : 0xffde85,FRotator::ZeroRotator,2.4f);
			Dot->SetCastShadow(false);
			Motes.Add(Dot);
		}
	}
	Nose=From;
	Reach=To-From;
	Reach.Z=FMath::Clamp(Reach.Z,-21.,125.);
	Reach=Reach.GetClampedToMaxSize(653.);
	Across=FVector::CrossProduct(FVector::UpVector,Reach.GetSafeNormal2D());
	Age=0;
	Advance(0.f);
}

void ABottomFinds::Advance(float Dt)
{
	Age+=Dt;
	const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
	const FVector Eye=Camera ? Camera->GetCameraLocation() : Nose-Reach;
	auto Move=[&](UStaticMeshComponent* Part,int32 Index,int32 Count,bool Smoke)
	{
		const float Start=(Smoke ? .48f : .57f)*Index/Count;
		const float T=(Age-Start)/(2.f-Start);
		const bool Show=T>=0.f && T<1.f;
		if (Part->IsVisible()!=Show) Part->SetVisibility(Show);
		if (!Show) return;
		const float U=FMath::Min(1.f,T*1.26f)*(1.f-.58f*Index/Count);
		const double Wobble=FMath::Sin(13.*U-3.*Age)+.43*FMath::Sin(25.*U+Age*4.);
		const double Scatter=Smoke ? 0. : 21.*FMath::Sin(Index*13.1);
		const double Side=U*(Wobble*33.+Scatter);
		const double Height=U*(54.+31.*FMath::Sin(9.*U+Age*3.)+Scatter)+44.*T*T;
		const FVector At=Nose+Reach*U+Across*Side+FVector(0,0,Height);
		const float Fade=FMath::SmoothStep(0.f,.105f,T)*(1.f-FMath::SmoothStep(.56f,1.f,T));
		const double Diameter=FMath::Max(.01,Fade*(Smoke ? 32.+30.*T : 3.5+(Index%4)));
		const FRotator View=(Eye-At).Rotation();
		Part->SetRelativeTransform(FTransform(FRotator(View.Pitch-90.,View.Yaw,0),At,FVector(.01*Diameter)));
	};
	for (int32 I=0;I<Puffs.Num();++I) Move(Puffs[I],I,Puffs.Num(),true);
	for (int32 I=0;I<Motes.Num();++I) Move(Motes[I],I,Motes.Num(),false);
}
