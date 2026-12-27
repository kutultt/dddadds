#include "Anim/MouseGait.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

void FMouseGait::Bind(UPoseableMeshComponent& Mesh)
{
	const auto& Ref = Mesh.GetSkinnedAsset()->GetRefSkeleton();
	Rest = Ref.GetRefBonePose();
	for (int32 I = 0; I < Rest.Num(); ++I)
	{
		const int32 Parent = Ref.GetParentIndex(I);
		if (Parent != INDEX_NONE) Rest[I] *= Rest[Parent];
	}
	// Cache indices by name, independent of the FBX export order.
	auto Bone = [&](FName Name)
	{
		const int32 I = Mesh.GetBoneIndex(Name);
		if (!ensureMsgf(I != INDEX_NONE, TEXT("Rider rig is missing %s"), *Name.ToString()))
		{
			Rest.Reset();
		}
		return I;
	};
	Pelvis = Bone("Pelvis");
	Chest = Bone("Chest");
	Head = Bone("Head");
	Sides[0] = {Bone("Thigh_A"), Bone("Shin_A"), Bone("Paw_A"), Bone("Arm_A"), Bone("Forearm_A"), Bone("Ear_A")};
	Sides[1] = {Bone("Thigh_B"), Bone("Shin_B"), Bone("Paw_B"), Bone("Arm_B"), Bone("Forearm_B"), Bone("Ear_B")};
	Tail[0] = Bone("Tail1");
	Tail[1] = Bone("Tail2");
	Tail[2] = Bone("Tail3");
}

void FMouseGait::Reset()
{
	Phase = Effort = Air = Crouch = 0.f;
	FlightTime = RecoveryTime = Impact = LastVertical = 0.f;
	Task = ETask::Free;
	Brace = Chew = Carry = 0.f;
	SetActing(0, 0.f, false);
	IdleSeconds = Scent = Groom = 0.f;
}

void FMouseGait::SetPuzzlePose(bool bWeight, bool bChewing, bool bCarrying)
{
	Task = bWeight ? ETask::Weight : bChewing ? ETask::Gnaw : bCarrying ? ETask::Battery : ETask::Free;
}

void FMouseGait::PlaceHand(const FSide& Side, float Sign, const FVector& TargetPalm, float Grip)
{
	if (Grip <= 0.f) return;

	// The rig ends at the forearm. Use the centre of the palm from rider.py
	// as a virtual end joint. Fingertips continue another four centimetres.
	const FVector Upper = Rest[Side.Forearm].GetLocation() - Rest[Side.Arm].GetLocation();
	const FVector Lower = FVector(6.5, 28.9 * Sign, 42.8) - Rest[Side.Forearm].GetLocation();
	const FVector Shoulder = Pose[Side.Arm].GetLocation();
	const FVector ToPalm = TargetPalm - Shoulder;
	const FVector Axis = ToPalm.GetSafeNormal();
	const double Length = FMath::Clamp(ToPalm.Size(), FMath::Abs(Upper.Size()-Lower.Size()) + .01, Upper.Size()+Lower.Size() - .01);
	const double Along = (Upper.SizeSquared() - Lower.SizeSquared() + Length*Length) / (2. * Length);
	const double Bend = FMath::Sqrt(FMath::Max(0., Upper.SizeSquared() - Along*Along));
	const FVector Pole = FVector::VectorPlaneProject(FVector(0., Sign, -.78), Axis).GetSafeNormal();
	const FVector Elbow = Axis * Along + Pole * Bend;

	// Blend rotations only, then rebuild the elbow from the shoulder. This
	// keeps both bone lengths intact through transitions and body sway.
	auto Aim = [&](int32 Bone, const FVector& From, const FVector& To)
	{
		const FQuat Target = FQuat::FindBetweenVectors(From, To) * Rest[Bone].GetRotation();
		Pose[Bone].SetRotation(FQuat::Slerp(Pose[Bone].GetRotation(), Target, FMath::Min(1.f, Grip)));
	};
	Aim(Side.Arm, Upper, Elbow);
	Aim(Side.Forearm, Lower, Axis * Length - Elbow);
	const FQuat Delta = Pose[Side.Arm].GetRotation() * Rest[Side.Arm].GetRotation().Inverse();
	Pose[Side.Forearm].SetLocation(Shoulder + Delta.RotateVector(Upper));
}

void FMouseGait::SolveLeg(const FSide& Side, const FVector& Hip, const FVector& Ankle, const FQuat& FootRotation)
{
	const FVector Upper = Rest[Side.Shin].GetLocation() - Rest[Side.Thigh].GetLocation();
	const FVector Lower = Rest[Side.Paw].GetLocation() - Rest[Side.Shin].GetLocation();
	const FVector Axis = (Ankle - Hip).GetSafeNormal();
	const double Distance = FMath::Max(1., FVector::Distance(Ankle, Hip));
	// Intersection of the two bone-length spheres, with the knee pointing forward.
	const double Along = (Upper.SizeSquared() - Lower.SizeSquared() + Distance*Distance) / (2. * Distance);
	const double Bend = FMath::Sqrt(FMath::Max(0., Upper.SizeSquared() - Along*Along));
	const FVector Pole = FVector::VectorPlaneProject(FVector::ForwardVector, Axis).GetSafeNormal();
	const FVector Knee = Hip + Along * Axis + Bend * Pole;

	auto SetJoint = [&](int32 I, const FVector& Location, const FQuat& Rotation)
	{
		Pose[I].SetLocation(Location);
		Pose[I].SetRotation((Rotation * Rest[I].GetRotation()).GetNormalized());
	};
	SetJoint(Side.Thigh, Hip, FQuat::FindBetweenVectors(Upper, Knee - Hip));
	SetJoint(Side.Shin, Knee, FQuat::FindBetweenVectors(Lower, Ankle - Knee));
	SetJoint(Side.Paw, Ankle, FootRotation);
}

void FMouseGait::Update(UPoseableMeshComponent& Mesh, float Dt, float Travel, const FVector& Velocity,
	bool bGrounded, float Charge, float StandHeight, float Tilt, float PitchLean, bool bWalking, float LieDown)
{
	if (Rest.IsEmpty() || Mesh.BoneSpaceTransforms.Num() != Rest.Num()) return;

	const float Resting = FMath::Clamp(LieDown, 0.f, 1.f);
	if (!bWalking || Resting > 0.f)
	{
		Task = ETask::Free;
		Brace = Chew = Carry = 0.f;
	}
	else
	{
		Brace = FMath::FInterpConstantTo(Brace, Task == ETask::Weight ? 1.f : 0.f, Dt, 6.f);
		Chew = FMath::FInterpConstantTo(Chew, Task == ETask::Gnaw ? 1.f : 0.f, Dt, 6.f);
		Carry = FMath::FInterpConstantTo(Carry, Task == ETask::Battery ? 1.f : 0.f, Dt, 6.f);
	}
	const float Speed = FMath::Abs(Travel) * (1.f - Resting);
	const float Rise = FMath::Clamp(float(Velocity.Z) / 650.f, -1.f, 1.f);
	if (bGrounded)
	{
		if (FlightTime > .14f)
		{
			Impact = FMath::Clamp(-LastVertical / 690.f, 0.f, 1.f);
			RecoveryTime = 0.f;
		}
		FlightTime = 0.f;
	}
	else
	{
		FlightTime += Dt;
	}
	LastVertical = float(Velocity.Z);
	RecoveryTime = FMath::Min(.29f, RecoveryTime + Dt);
	const float Absorb = Impact * FMath::Sin(PI * RecoveryTime / .29f) * (1.f - RecoveryTime / .29f);
	const float Push = FMath::Sin(PI * FMath::Min(1.f, FlightTime / .24f)) * FMath::Max(0.f, Rise);
	// Precharging in the air prepares the legs just before touchdown. Only
	// a planted mouse can pull its body all the way down over the hind paws.
	const float Load = FMath::SmoothStep(.02f, 1.f, Charge) * (bGrounded ? 1.f : .21f * FMath::Max(0.f,-Rise));
	const float Blend = 1.f - FMath::Exp(-16.f * Dt);
	Effort = FMath::Lerp(Effort, FMath::SmoothStep(2.f, 135.f, Speed), Blend);
	Air = FMath::Lerp(Air, bGrounded ? 0.f : 1.f, Blend);
	Crouch = FMath::Lerp(Crouch, Load, 1.f-FMath::Exp(-(Load < Crouch ? 28.f : 15.f)*Dt));
	Time = FMath::Fmod(Time + Dt, 20.f * PI);
	// Run backwards when the wheel reverses. Limit the cadence at sprint speed.
	const float CyclesPerSec = Travel / ((bWalking ? 42.f : 61.f) + .19f * Speed);
	Phase = FMath::Fmod(Phase + 2.f * PI * Dt * CyclesPerSec * (1.f - Air), 2.f * PI);

	const float Run = Effort * (1.f - Air);
	const float Stance = FMath::Sin(Phase);
	const float Reach = FMath::Cos(Phase);
	const float Bob = Run * (2.f * Stance * Stance - 1.f);
	const float Breath = FMath::Sin(3.f * Time) * (1.f - Run);
	const float Turn = FMath::Clamp(float(Velocity.Y) / 435.f, -1.f, 1.f);
	const float Forward = FMath::Clamp(Travel / 230.f, -1.f, 1.f);
	const float Shift = Run * Stance;
	// Lower the pelvis first. SolveLeg keeps the soles on the ground/rim and
	// swings the knees forward. The hind legs extend in the first 120 ms of flight.
	const float Compression = FMath::Min(1.f, Crouch + .66f * Absorb);
	const float Squat = 3.7f * Run + (10.3f - 3.5f * Run) * Compression + 2.f * Air - 3.1f * Push;
	// The cutscene clock drives the accents. Keep ordinary locomotion as the
	// base layer, including the actual ground contact during the chase.
	const int32 Beat = bWalking ? ActingBeat : 0;
	const float T = ActingTime;
	auto Window=[](float Seconds, float Start, float In, float Out, float End)
	{
		return FMath::SmoothStep(Start,In,Seconds)*(1.f-FMath::SmoothStep(Out,End,Seconds));
	};
	const bool Free = Beat==4 && Task==ETask::Free && Brace+Carry+Chew<.01f;
	const bool AtRest = Free && !bScent && bGrounded && Speed<2.f;
	IdleSeconds = AtRest ? IdleSeconds+Dt : 0.f;
	const float IdlePhase = FMath::Fmod(IdleSeconds,13.5f);
	Groom = FMath::FInterpConstantTo(Groom,Window(IdlePhase,7.f,7.43f,9.2f,9.68f),Dt,6.f);
	Scent = FMath::FInterpTo(Scent,Free && bScent ? 1.f : 0.f,Dt,13.f);
	const float Sniff = Free ? Scent : 0.f;
	const float Scrub = Beat==3 ? Window(T,4.55f,5.23f,6.37f,6.92f) : Free ? Groom : 0.f;
	const float Check = Beat==1 ? Window(T,0.f,.44f,1.2f,1.86f) : 0.f;
	const float Stumble = Beat==1 ? Window(T,7.73f,7.98f,8.08f,8.57f) : 0.f;
	const float Dive = Beat==1 ? FMath::SmoothStep(13.64f,14.75f,T) :
		Beat==2 ? 1.f-FMath::SmoothStep(.39f,1.12f,T) : 0.f;
	const float Paddle = Beat==2 ? Window(T,.47f,1.12f,4.95f,5.76f) : 0.f;
	const float Tuck = Beat==2 ? FMath::SmoothStep(4.98f,5.86f,T) : 0.f;
	const float Stir = Beat==3 ? Window(T,.44f,1.58f,2.48f,3.9f) : 0.f;
	const float Sit = Beat==3 ? Window(T,2.2f,3.41f,4.17f,5.26f) : 0.f;
	const float Panic = 13.f*T+1.45f*FMath::Sin(2.2f*T);
	const float BreathIn = Sniff*FMath::Sin(22.f*Time);
	float Glance = 0.f;
	if (Beat==1) Glance = Check*(1.f-1.63f*FMath::SmoothStep(.43f,.95f,T));
	if (Beat==2) Glance = Paddle*.61f*FMath::Sin(4.6f*T);
	if (Beat==3) Glance = .47f*Stir*FMath::Sin(3.1f*T) + Window(T,6.54f,7.03f,7.42f,7.94f)
		- Window(T,7.46f,8.11f,8.73f,9.39f);
	if (Beat==4) Glance = Window(IdlePhase,9.4f,10.f,10.36f,10.84f)-.72f*Window(IdlePhase,10.44f,11.16f,11.49f,12.04f);
	const float Duck = 3.f*Stumble+4.f*Sit+1.85f*Scrub+2.6f*Tuck;
	const float Bow = -12.f*Stumble-14.f*Dive-22.f*Tuck-12.f*Sit-8.f*Scrub+5.f*Check
		+ Paddle*6.f*FMath::Sin(Panic*.52f)-3.f*Sniff;
	const float Nose = 12.f*Sniff+3.6f*BreathIn+7.f*Check-5.f*Dive-13.f*Tuck-12.f*Scrub
		+ Stir*(7.f+6.f*FMath::Sin(5.f*T))+7.f*Paddle*FMath::Cos(Panic*.36f);
	const FVector Hips(-3.4f * Compression + 2.8f * PitchLean + 2.f*Dive, 1.65f * Shift + 3.f * Tilt + 2.f*Stumble,
		1.25f * Bob - Squat + .3f * Breath - Duck);

	Pose = Rest;
	auto Pivot = [&](int32 I, const FRotator& Angle, const FTransform& ParentDelta)
	{
		const FVector Origin = Rest[I].GetLocation();
		const FQuat Q = Angle.Quaternion();
		const FTransform Delta = FTransform(Q, Origin - Q.RotateVector(Origin)) * ParentDelta;
		Pose[I] = Rest[I] * Delta;
		return Delta;
	};
	const FTransform HipsDelta(Hips);
	Pose[Pelvis] = Rest[Pelvis] * HipsDelta;
	const float Bite = Chew * FMath::Sin(28.f * Time);
	const float Lean = -6.f * Forward * Run - 19.f * Compression + 5.f * Air * Rise - 20.f * PitchLean
		- 17.f * Brace - 6.f * Chew - 1.8f * Bite + 2.f * Carry;
	const float Scan = bWalking ? (1.f-Resting) * (1.f-.7f*Effort)*FMath::Sin(1.4f*Time) * (1.f-Chew-Brace) : 0.f;
	const FTransform Back = Pivot(Chest,
		FRotator(Lean + .8f * Breath + Bow, -5.f * Run * Reach+8.f*Glance,
			5.f * Turn - 2.f * Shift + 23.f * Tilt + 14.f*Stumble+8.f*Paddle*FMath::Sin(Panic)), HipsDelta);
	const FTransform Look = Pivot(Head,
		FRotator(-.62f * Lean + 1.8f * Bob + .7f * Breath - 9.f * Resting + 9.f * Brace + 11.f * Carry - 5.f * Bite + Nose,
			4.f * Run * Reach + 18.f * Scan*(Beat>=1 && Beat<=3 ? 0.f : 1.f-Scrub) + 27.f*Glance,
			-2.f * Turn + Shift - 7.f * Tilt + 6.f * Scan + 9.f*Glance + 4.f*Scrub*FMath::Cos(10.f*Time)), Back);

	const FVector Center = -FVector::UpVector * StandHeight;
	for (const FSide& Side : Sides)
	{
		const float Sign = FMath::Sign(Rest[Side.Paw].GetLocation().Y);
		// Opposite half-cycles. A planted sole follows the curvature of the rim.
		// The returning foot clears it, toe first, then levels out before planting.
		const float Swing = FMath::Max(0.f, -Sign * Stance);
		const float Lift = (bWalking ? 6.8f : 8.8f) * Run * Swing * Swing * (1.f - .43f * Crouch);
		const float Stride = -Sign * (Run * Reach * 11.f * (1.f - .32f*Crouch) + 5.f * Air);
		const FQuat Arc = bWalking ? FQuat::Identity : FQuat(FVector::RightVector, Stride / FMath::Max(1.f, StandHeight));
		const FQuat Toe = FRotator(Lift * (1.4f * Sign * Reach - .5f) - 8.f * Air - 12.f * Push, 0.f, 0.f).Quaternion();
		const FVector RestAnkle = Rest[Side.Paw].GetLocation();
		const FVector Planted = bWalking ? RestAnkle + FVector::ForwardVector*Stride
			: Center + Arc.RotateVector(RestAnkle - Center);
		FVector Ankle = Planted + FVector::UpVector * (Lift + Air * (2.2f + .9f * Sign + 1.2f * Rise));
		const FVector Hip = Rest[Side.Thigh].GetLocation()+Hips;
		FQuat Foot = Toe*Arc;
		if (Beat>=1 && Beat<=4)
		{
			const float Kick = Paddle*Sign*FMath::Sin(Panic-.54f);
			Ankle.X += 8.f*Kick-6.f*Dive+9.f*Tuck+4.f*Stir*Sign*FMath::Cos(T*5.4f);
			Ankle.Y += Sign*(3.f*Paddle+2.f*Stir);
			Ankle.Z += 7.f*Paddle+5.f*Sign*Paddle*FMath::Cos(Panic)+10.f*Tuck+3.f*Dive+2.f*Stir;
			Foot = FRotator(19.f*Kick-19.f*Tuck+9.f*Sign*Stir,8.f*Sign*Paddle,0).Quaternion()*Foot;
			// A release from the ledge can ask for a longer stride than the rig has.
			const double ReachLimit=FVector::Distance(Rest[Side.Thigh].GetLocation(),Rest[Side.Shin].GetLocation())
				+FVector::Distance(Rest[Side.Shin].GetLocation(),Rest[Side.Paw].GetLocation())-.01;
			Ankle=Hip+(Ankle-Hip).GetClampedToMaxSize(ReachLimit);
		}
		SolveLeg(Side, Hip, Ankle, Foot);

		// Opposite arm leads each step. A slight delay at the elbow softens the reversal.
		// Let the hands spread for balance on takeoff, then reach forward for landing.
		const float Idle = (1.f - Effort) * (1.f - Air);
		const float Balance = Idle * FMath::Sin(2.6f * Time + Sign * 1.3f);
		const float Drive = Run * FMath::Cos(Phase - .16f);
		const float Follow = Run * FMath::Cos(Phase - .58f);
		const float Spread = (bWalking ? -13.f : 4.f) + 4.f * Balance + 5.f * Run + 23.f * Air + 11.f * Push;
		const float LiftArm = Spread + 7.f * Sign * Drive + 6.f * Sign * Turn + 16.f * FMath::Abs(Tilt) + 17.f * Sign * Tilt;
		const float ElbowBend = 7.f + 12.f * Run + 7.f * Crouch + Air * (9.f - 6.f * Rise);
		const FTransform Arm = Pivot(Side.Arm,
			FRotator(0.f, -24.f * Drive + 3.f * Balance + Sign * (21.f * Compression - 11.f * Push - 16.f * PitchLean), -Sign * LiftArm), Back);
		Pivot(Side.Forearm, FRotator(6.f * Run + 3.f * Air, -Sign * ElbowBend - 7.f * Follow,
			-Sign * (Air * (8.f + 6.f * Rise) + 2.f * Balance)), Arm);
		const float Grip=Brace+Carry;
		if (Grip>0.f)
		{
			const FVector Handle(26., 13. * Sign, 53.);
			const FVector Cradle(18., 16. * Sign, 41.5);
			PlaceHand(Side, Sign, FMath::Lerp(Handle, Cradle, Carry / Grip), Grip);
		}
		else if (Scrub>0.f)
		{
			// One paw combs the whiskers while the other returns under the chin.
			const float Stroke=Sign*FMath::Sin(10.f*Time);
			const FVector Paw=Look.TransformPosition({20.+1.5*Stroke, Sign*(11.+4.*Stroke),69.+3.8*Sign*FMath::Cos(10.f*Time)});
			PlaceHand(Side,Sign,Paw,Scrub);
		}
		else if (Beat==1 || Beat==2 || Beat==3)
		{
			const float Point = Dive+.78f*Stumble;
			const float Hug = Tuck+.75f*Stir+.55f*Sit;
			const float Hands = Point+Paddle+Hug;
			if (Hands>0.f)
			{
				const FVector Ahead(23., Sign*(11.+6.*Stumble),56.+Sign*(4.+5.*Stumble));
				const FVector Sweep(12.+11.*Sign*FMath::Cos(Panic), Sign*(23.+4.*FMath::Sin(Panic)),54.+Sign*18.*FMath::Sin(Panic));
				const FVector Fold(15.+Stir*Sign*FMath::Sin(5.*T)*5., Sign*(7.+3.*Stir),49.+10.*Tuck+Sign*3.*Stir);
				PlaceHand(Side,Sign,Back.TransformPosition((Ahead*Point+Sweep*Paddle+Fold*Hug)/Hands), Hands);
			}
		}
		const float Twitch = 8.f*BreathIn+Stir*15.f*FMath::Sin(7.2f*T+Sign)+8.f*Paddle*FMath::Sin(Panic-.34f*Sign);
		const float FoldEar = 21.f*Dive+15.f*Stumble+23.f*Tuck+8.f*Scrub+7.f*Check;
		const float Flick = FMath::Pow(FMath::Max(0.f, FMath::Sin(2.1f*Time+Sign*.37f)), 20.f);
		Pivot(Side.Ear, FRotator(2.6f * Bob + 9.f * Compression - 10.f * Push + FoldEar + Twitch, 5.f*Glance,
			Sign * (2.f * Bob + 4.f * Air + Breath - 6.f * Flick + 7.f * Absorb + .65f*Twitch)), Look);
	}

	const float Swish = 4.f * FMath::Sin(3.5f * Time) + 6.f * Shift - 6.f * Turn + 9.f * Tilt
		+ 17.f*Paddle*FMath::Sin(Panic*.57f) + 14.f*Glance + 10.f*Stir*FMath::Cos(T*5.f);
	const float TailLift = -10.f * Run - 18.f * Air - 2.f * Bob - 14.f * Compression - 6.f * PitchLean
		- 15.f*Dive - 22.f*Tuck - 14.f*Stumble - 9.f*Scrub - 6.f*Sniff;
	const FTransform Base = Pivot(Tail[0], FRotator(TailLift + 49.f * Resting, Swish - 52.f * Resting, 0.f), HipsDelta);
	const FTransform Middle = Pivot(Tail[1], FRotator(-4.f * Run, Swish + 3.f * Breath, 0.f), Base);
	Pivot(Tail[2], FRotator(4.f * Breath, 5.f * FMath::Sin(3.5f * Time - 1.f), 0.f), Middle);

	if (Resting > 0.f)
	{
		// Recline the whole pose during the opening. The actor origin remains
		// on the ground, so one parameter can blend directly into the walk cycle.
		const FTransform Recline(FRotator(86.f*Resting,-7.f*Resting,17.f*Resting),
			FVector(34.f*Resting,0.,16.f*Resting*Resting));
		for (FTransform& BonePose : Pose) BonePose *= Recline;
	}

	// Convert the completed pose to parent space once, before updating all followers.
	const auto& Ref = Mesh.GetSkinnedAsset()->GetRefSkeleton();
	for (int32 I = 0; I < Pose.Num(); ++I)
	{
		const int32 Parent = Ref.GetParentIndex(I);
		Mesh.BoneSpaceTransforms[I] = Parent == INDEX_NONE ? Pose[I] : Pose[I].GetRelativeTransform(Pose[Parent]);
	}
	Mesh.RefreshBoneTransforms();
}
