#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/AnimNodeBase.h"
#include "AnimationRuntime.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "World/PropertyBlock.h"

void FJamCapsuleBotAnimInstanceProxy::Initialize(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::Initialize(InAnimInstance);
	LocomotionTime = 0.0f;
	AirTime = 0.0f;
	DeathTime = 0.0f;
	DeathAnim = nullptr;
	SittingAnim = nullptr;
	StandingAnim = nullptr;
	WaveAnim = nullptr;
	YesAnim = nullptr;
	NoAnim = nullptr;
	DanceAnim = nullptr;
	ThumbsUpAnim = nullptr;
	CinematicPoseOverride = EJamCinematicBotPose::Gameplay;
	CinematicPoseTime = 0.0f;
	CinematicPoseRate = 1.0f;
	bLoopCinematicPose = true;
	SeenResetSerial = 0;
	AirBlendAlpha = 0.0f;
	HoldBlendAlpha = 0.0f;
	AimBlendAlpha = 0.0f;
	LandSquashTime = 0.0f;
	AliveBobTime = 0.0f;
	IdleStandTimer = 0.0f;
	NextIdleFidgetDelay = 3.2f;
	ActiveIdleFidgetTime = 0.0f;
	IdleFidgetBlendAlpha = 0.0f;
	bPlayingIdleFidget = false;
	IdleFidgetKind = 0;
	IdleFidgetCounter = 0;
	bWasInAir = false;
	CachedTriangulationIndex = INDEX_NONE;
	BlendSampleCache.Reset();
}

void FJamCapsuleBotAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

	if (const UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(InAnimInstance))
	{
		LocomotionBlendSpace = BotAnim->LocomotionBlendSpace;
		IdleAnim = BotAnim->IdleSequence;
		WalkAnim = BotAnim->WalkingSequence;
		RunAnim = BotAnim->RunningSequence;
		JumpAnim = BotAnim->JumpSequence;
		WalkJumpAnim = BotAnim->WalkJumpSequence;
		DeathAnim = BotAnim->DeathSequence;
		SittingAnim = BotAnim->SittingSequence;
		StandingAnim = BotAnim->StandingSequence;
		WaveAnim = BotAnim->WaveSequence;
		YesAnim = BotAnim->YesSequence;
		NoAnim = BotAnim->NoSequence;
		DanceAnim = BotAnim->DanceSequence;
		ThumbsUpAnim = BotAnim->ThumbsUpSequence;
		const bool bPoseChanged = (CinematicPoseOverride != BotAnim->CinematicPoseOverride);
		CinematicPoseOverride = BotAnim->CinematicPoseOverride;
		CinematicPoseRate = BotAnim->CinematicPoseRate;
		CinematicPoseStartNormalized = BotAnim->CinematicPoseStartNormalized;
		bLoopCinematicPose = BotAnim->bLoopCinematicPose;
		if (bPoseChanged || SeenResetSerial != BotAnim->CinematicPoseResetSerial)
		{
			SeenResetSerial = BotAnim->CinematicPoseResetSerial;
			bPendingPoseTimeReset = true;
		}

		HorizontalSpeed = BotAnim->HorizontalSpeed;
		SignedVelocityX = BotAnim->SignedVelocityX;
		VerticalVelocityZ = BotAnim->VerticalVelocityZ;
		bIsInAir = BotAnim->bIsInAir;
		bIsFailedOrDead = BotAnim->bIsFailedOrDead;
		bIsHoldingBlock = BotAnim->bIsHoldingBlock;
		bIsPushingBlock = BotAnim->bIsPushingBlock;
		bIsPullingBlock = BotAnim->bIsPullingBlock;
		bIsTraversingWallStairwell = BotAnim->bIsTraversingWallStairwell;
		bIsLaserActive = BotAnim->bIsLaserActive;
		AimPitchDegrees = BotAnim->AimPitchDegrees;
		CosmeticLeanDegrees = BotAnim->CosmeticLeanDegrees;
	}

	const float ClampedDt = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);

	if (CinematicPoseOverride != EJamCinematicBotPose::Gameplay)
	{
		const UAnimSequence* ActiveCineSeq = nullptr;
		switch (CinematicPoseOverride)
		{
		case EJamCinematicBotPose::Sitting: ActiveCineSeq = SittingAnim.Get(); break;
		case EJamCinematicBotPose::Standing: ActiveCineSeq = StandingAnim.Get(); break;
		case EJamCinematicBotPose::Idle: ActiveCineSeq = IdleAnim.Get(); break;
		case EJamCinematicBotPose::Walking: ActiveCineSeq = WalkAnim.Get(); break;
		case EJamCinematicBotPose::Wave: ActiveCineSeq = WaveAnim.Get(); break;
		case EJamCinematicBotPose::Yes: ActiveCineSeq = YesAnim.Get(); break;
		case EJamCinematicBotPose::No: ActiveCineSeq = NoAnim.Get(); break;
		default: break;
		}
		if (!ActiveCineSeq)
		{
			ActiveCineSeq = IdleAnim.Get();
		}
		const float SeqLen = ActiveCineSeq ? FMath::Max(0.05f, ActiveCineSeq->GetPlayLength()) : 1.0f;
		if (bPendingPoseTimeReset)
		{
			CinematicPoseTime = FMath::Clamp(CinematicPoseStartNormalized, 0.0f, 1.0f) * SeqLen;
			bPendingPoseTimeReset = false;
		}
		const float EffectiveRate = FMath::Max(0.0f, CinematicPoseRate);
		if (bLoopCinematicPose)
		{
			CinematicPoseTime = FMath::Fmod(CinematicPoseTime + ClampedDt * EffectiveRate, SeqLen);
		}
		else
		{
			CinematicPoseTime = FMath::Clamp(CinematicPoseTime + ClampedDt * EffectiveRate, 0.0f, SeqLen);
		}
	}

	// Stride rate matching to minimize foot sliding across walk/run speeds
	float RateScale = 1.0f;
	if (HorizontalSpeed > 15.0f)
	{
		RateScale = (HorizontalSpeed > 320.0f)
			? FMath::Clamp(HorizontalSpeed / 400.0f, 0.80f, 1.35f)
			: FMath::Clamp(HorizontalSpeed / 220.0f, 0.65f, 1.40f);
	}

	// Advance locomotion time
	if (bIsHoldingBlock && WalkAnim && IdleAnim && !bIsTraversingWallStairwell)
	{
		// Sample the in-place walk explicitly so the brace only affects the upper body.
		const bool bStep = bIsPushingBlock || bIsPullingBlock;
		const float Length = bStep ? WalkAnim->GetPlayLength() : IdleAnim->GetPlayLength();
		const float Rate = bStep ? HorizontalSpeed / 220.0f * (bIsPullingBlock ? -1.0f : 1.0f) : 1.0f;
		const float Cycle = FMath::Max(0.1f, Length);
		LocomotionTime = FMath::Fmod(LocomotionTime + ClampedDt * Rate, Cycle);
		if (LocomotionTime < 0.0f) LocomotionTime += Cycle;
	}
	else if (LocomotionBlendSpace && LocomotionBlendSpace->GetSamplesFromBlendInput(FVector(HorizontalSpeed, 0.0f, 0.0f), BlendSampleCache, CachedTriangulationIndex, true))
	{
		const float CycleLen = FMath::Max(0.1f, LocomotionBlendSpace->GetAnimationLengthFromSampleData(BlendSampleCache));
		LocomotionTime = FMath::Fmod(LocomotionTime + ClampedDt * RateScale, CycleLen);
	}
	else if (IdleAnim)
	{
		const float CycleLen = FMath::Max(0.1f, (HorizontalSpeed > 320.0f && RunAnim) ? RunAnim->GetPlayLength()
			: ((HorizontalSpeed > 15.0f && WalkAnim) ? WalkAnim->GetPlayLength() : IdleAnim->GetPlayLength()));
		LocomotionTime = FMath::Fmod(LocomotionTime + ClampedDt * RateScale, CycleLen);
	}

	// Track jump & landing transitions
	if (bIsInAir && !bWasInAir)
	{
		AirTime = 0.0f;
	}
	if (!bIsInAir && bWasInAir)
	{
		LandSquashTime = 0.20f;
	}
	bWasInAir = bIsInAir;

	if (bIsInAir)
	{
		const UAnimSequence* ActiveJump = (HorizontalSpeed > 120.0f && WalkJumpAnim) ? WalkJumpAnim.Get() : JumpAnim.Get();
		const float JumpLen = ActiveJump ? FMath::Max(0.1f, ActiveJump->GetPlayLength()) : 0.73f;
		// Hold mid-air falling pose smoothly rather than clamping at static ground-touch frame
		const float MaxAirSample = (VerticalVelocityZ < -35.0f) ? JumpLen * 0.78f : JumpLen * 0.58f;
		AirTime = FMath::Min(AirTime + ClampedDt, MaxAirSample);
	}
	if (LandSquashTime > 0.0f)
	{
		LandSquashTime = FMath::Max(0.0f, LandSquashTime - ClampedDt);
	}

	AirBlendAlpha = FMath::FInterpTo(AirBlendAlpha, bIsInAir ? 1.0f : 0.0f, FMath::Max(ClampedDt, 0.001f), 14.0f);
	HoldBlendAlpha = FMath::FInterpTo(HoldBlendAlpha, bIsHoldingBlock ? 1.0f : 0.0f, FMath::Max(ClampedDt, 0.001f), 12.0f);
	AimBlendAlpha = FMath::FInterpTo(AimBlendAlpha, (bIsLaserActive && !bIsHoldingBlock && !bIsFailedOrDead) ? 1.0f : 0.0f, FMath::Max(ClampedDt, 0.001f), 12.0f);

	AliveBobTime += ClampedDt;
	const bool bCalmIdle = (CinematicPoseOverride == EJamCinematicBotPose::Gameplay)
		&& !bIsFailedOrDead
		&& !bIsInAir
		&& !bIsHoldingBlock
		&& !bIsTraversingWallStairwell
		&& !bIsLaserActive
		&& (HorizontalSpeed < 10.0f);

	if (bCalmIdle)
	{
		if (!bPlayingIdleFidget)
		{
			IdleStandTimer += ClampedDt;
			if (IdleStandTimer >= NextIdleFidgetDelay)
			{
				bPlayingIdleFidget = true;
				ActiveIdleFidgetTime = 0.0f;
				IdleFidgetKind = IdleFidgetCounter % 4;
				++IdleFidgetCounter;
			}
		}
		else
		{
			ActiveIdleFidgetTime += ClampedDt;
			const UAnimSequence* FidgetSeq = nullptr;
			switch (IdleFidgetKind)
			{
			case 0: FidgetSeq = WaveAnim.Get(); break;
			case 1: FidgetSeq = DanceAnim.Get(); break;
			case 2: FidgetSeq = YesAnim.Get(); break;
			case 3: FidgetSeq = ThumbsUpAnim.Get(); break;
			default: break;
			}
			const float MaxClipDuration = FidgetSeq ? FMath::Min(2.8f, FMath::Max(0.6f, FidgetSeq->GetPlayLength())) : 1.5f;
			if (ActiveIdleFidgetTime >= MaxClipDuration)
			{
				bPlayingIdleFidget = false;
				IdleStandTimer = 0.0f;
				NextIdleFidgetDelay = 4.6f;
			}
		}
	}
	else
	{
		bPlayingIdleFidget = false;
		IdleStandTimer = 0.0f;
	}
	IdleFidgetBlendAlpha = FMath::FInterpTo(IdleFidgetBlendAlpha, (bCalmIdle && bPlayingIdleFidget) ? 1.0f : 0.0f, FMath::Max(ClampedDt, 0.001f), bCalmIdle ? 7.0f : 16.0f);

	if (bIsFailedOrDead)
	{
		const float DeathLen = DeathAnim ? FMath::Max(0.1f, DeathAnim->GetPlayLength()) : 0.96f;
		DeathTime = FMath::Min(DeathTime + ClampedDt, DeathLen);
	}
	else
	{
		DeathTime = 0.0f;
	}
}

bool FJamCapsuleBotAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	if (!IdleAnim && !LocomotionBlendSpace)
	{
		return false;
	}

	FAnimationPoseData OutPoseData(Output);

	if (bIsFailedOrDead && DeathAnim)
	{
		DeathAnim->GetAnimationPose(OutPoseData, FAnimExtractContext(static_cast<double>(DeathTime), false));
		return true;
	}

	if (CinematicPoseOverride != EJamCinematicBotPose::Gameplay)
	{
		const UAnimSequence* ActiveCineSeq = nullptr;
		switch (CinematicPoseOverride)
		{
		case EJamCinematicBotPose::Sitting: ActiveCineSeq = SittingAnim.Get(); break;
		case EJamCinematicBotPose::Standing: ActiveCineSeq = StandingAnim.Get(); break;
		case EJamCinematicBotPose::Idle: ActiveCineSeq = IdleAnim.Get(); break;
		case EJamCinematicBotPose::Walking: ActiveCineSeq = WalkAnim.Get(); break;
		case EJamCinematicBotPose::Wave: ActiveCineSeq = WaveAnim.Get(); break;
		case EJamCinematicBotPose::Yes: ActiveCineSeq = YesAnim.Get(); break;
		case EJamCinematicBotPose::No: ActiveCineSeq = NoAnim.Get(); break;
		default: break;
		}
		if (!ActiveCineSeq)
		{
			ActiveCineSeq = IdleAnim.Get();
		}
		if (ActiveCineSeq)
		{
			const double SampleT = bLoopCinematicPose
				? FMath::Fmod(static_cast<double>(CinematicPoseTime), FMath::Max(0.05, static_cast<double>(ActiveCineSeq->GetPlayLength())))
				: FMath::Clamp(static_cast<double>(CinematicPoseTime), 0.0, static_cast<double>(ActiveCineSeq->GetPlayLength()));
			ActiveCineSeq->GetAnimationPose(OutPoseData, FAnimExtractContext(SampleT, false));
			return true;
		}
	}

	// 1. Evaluate ground locomotion pose (BlendSpace1D preferred, Idle/Walk/Run fallback)
	if (bIsHoldingBlock && WalkAnim && IdleAnim && !bIsTraversingWallStairwell)
	{
		const UAnimSequence* Pose = (bIsPushingBlock || bIsPullingBlock) ? WalkAnim.Get() : IdleAnim.Get();
		Pose->GetAnimationPose(OutPoseData, FAnimExtractContext(static_cast<double>(LocomotionTime), false));
	}
	else if (LocomotionBlendSpace && BlendSampleCache.Num() > 0)
	{
		LocomotionBlendSpace->GetAnimationPose(BlendSampleCache, FAnimExtractContext(static_cast<double>(LocomotionTime), false), OutPoseData);
	}
	else if (IdleAnim)
	{
		const UAnimSequence* GroundSeq = IdleAnim.Get();
		if (HorizontalSpeed > 320.0f && RunAnim)
		{
			GroundSeq = RunAnim.Get();
		}
		else if (HorizontalSpeed > 15.0f && WalkAnim)
		{
			GroundSeq = WalkAnim.Get();
		}
		const double SampleT = FMath::Fmod(static_cast<double>(LocomotionTime), FMath::Max(0.1, GroundSeq->GetPlayLength()));
		GroundSeq->GetAnimationPose(OutPoseData, FAnimExtractContext(SampleT, false));
	}

	// 1b. Blend playful idle fidget (Wave / Dance / Yes / ThumbsUp) smoothly when standing still
	if (IdleFidgetBlendAlpha > 0.01f && !bIsInAir && !bIsHoldingBlock)
	{
		const UAnimSequence* FidgetSeq = nullptr;
		switch (IdleFidgetKind)
		{
		case 0: FidgetSeq = WaveAnim.Get(); break;
		case 1: FidgetSeq = DanceAnim.Get(); break;
		case 2: FidgetSeq = YesAnim.Get(); break;
		case 3: FidgetSeq = ThumbsUpAnim.Get(); break;
		default: break;
		}
		if (FidgetSeq)
		{
			const double ClipLen = FMath::Max(0.1, static_cast<double>(FidgetSeq->GetPlayLength()));
			const double FidgetT = FMath::Clamp(static_cast<double>(ActiveIdleFidgetTime), 0.0, ClipLen);
			FPoseContext FidgetPose(Output);
			FAnimationPoseData FidgetPoseData(FidgetPose);
			FidgetSeq->GetAnimationPose(FidgetPoseData, FAnimExtractContext(FidgetT, false));

			FPoseContext BlendedIdlePose(Output);
			FAnimationPoseData BlendedIdleData(BlendedIdlePose);
			FAnimationRuntime::BlendTwoPosesTogether(OutPoseData, FidgetPoseData, 1.0f - IdleFidgetBlendAlpha, BlendedIdleData);
			Output.Pose.CopyBonesFrom(BlendedIdlePose.Pose);
			Output.Curve.CopyFrom(BlendedIdlePose.Curve);
		}
	}

	// 2. Blend Jump / WalkJump pose when airborne
	const UAnimSequence* ActiveJump = (HorizontalSpeed > 120.0f && WalkJumpAnim) ? WalkJumpAnim.Get() : JumpAnim.Get();
	if (ActiveJump && AirBlendAlpha > 0.01f)
	{
		FPoseContext JumpPose(Output);
		FAnimationPoseData JumpPoseData(JumpPose);
		ActiveJump->GetAnimationPose(JumpPoseData, FAnimExtractContext(static_cast<double>(AirTime), false));

		FPoseContext BlendedPose(Output);
		FAnimationPoseData BlendedPoseData(BlendedPose);
		FAnimationRuntime::BlendTwoPosesTogether(OutPoseData, JumpPoseData, 1.0f - AirBlendAlpha, BlendedPoseData);
		Output.Pose.CopyBonesFrom(BlendedPose.Pose);
		Output.Curve.CopyFrom(BlendedPose.Curve);
	}

	// 3. Apply clean component-space procedural layers (landing dip, push/pull brace, right-hand laser aim)
	const FBoneContainer& BC = Output.Pose.GetBoneContainer();
	const FReferenceSkeleton& RefSkel = BC.GetReferenceSkeleton();
	auto FindBone = [&BC, &RefSkel](const FName BoneName) -> FCompactPoseBoneIndex
	{
		const int32 RawIdx = RefSkel.FindBoneIndex(BoneName);
		return (RawIdx != INDEX_NONE) ? BC.MakeCompactPoseIndex(FMeshPoseBoneIndex(RawIdx)) : FCompactPoseBoneIndex(INDEX_NONE);
	};
	auto ComputeCSRot = [&Output, &BC](const FCompactPoseBoneIndex StartIdx) -> FQuat
	{
		FQuat Acc = FQuat::Identity;
		FCompactPoseBoneIndex Cur = StartIdx;
		while (Cur.IsValid())
		{
			Acc = Output.Pose[Cur].GetRotation() * Acc;
			Cur = BC.GetParentBoneIndex(Cur);
		}
		return Acc.GetNormalized();
	};
	auto ApplyMeshPitch = [&Output, &BC, &FindBone, &ComputeCSRot](const FName BoneName, float DegAroundMeshX)
	{
		if (FMath::IsNearlyZero(DegAroundMeshX, 0.05f))
		{
			return;
		}
		const FCompactPoseBoneIndex CIdx = FindBone(BoneName);
		if (!CIdx.IsValid())
		{
			return;
		}
		const FCompactPoseBoneIndex PIdx = BC.GetParentBoneIndex(CIdx);
		const FQuat ParentRot = PIdx.IsValid() ? ComputeCSRot(PIdx) : FQuat::Identity;
		const FQuat CurRot = ComputeCSRot(CIdx);
		const FQuat DeltaQ(FVector::XAxisVector, FMath::DegreesToRadians(DegAroundMeshX));
		const FQuat NewLocal = (ParentRot.Inverse() * DeltaQ * CurRot).GetNormalized();
		Output.Pose[CIdx].SetRotation(NewLocal);
	};

	if (LandSquashTime > 0.0f)
	{
		const float DipAlpha = FMath::Sin((LandSquashTime / 0.20f) * PI);
		const FCompactPoseBoneIndex BodyIdx = FindBone(TEXT("Body"));
		if (BodyIdx.IsValid())
		{
			FVector Loc = Output.Pose[BodyIdx].GetTranslation();
			Loc.Z -= DipAlpha * 5.5f;
			Output.Pose[BodyIdx].SetTranslation(Loc);
		}
		ApplyMeshPitch(TEXT("Head"), DipAlpha * 7.5f);
	}
	else if (!bIsInAir && !bIsHoldingBlock && !bIsLaserActive && !bPlayingIdleFidget && HorizontalSpeed < 15.0f)
	{
		// Gentle playful breathing bob + curious head tilt while waiting calmly
		const float BreathBob = FMath::Sin(AliveBobTime * 2.4f) * 1.15f;
		const FCompactPoseBoneIndex BodyIdx = FindBone(TEXT("Body"));
		if (BodyIdx.IsValid())
		{
			FVector Loc = Output.Pose[BodyIdx].GetTranslation();
			Loc.Z += BreathBob;
			Output.Pose[BodyIdx].SetTranslation(Loc);
		}
		const float CuriousHeadPitch = FMath::Sin(AliveBobTime * 1.45f) * 6.5f;
		ApplyMeshPitch(TEXT("Head"), CuriousHeadPitch);
	}

	if (!FMath::IsNearlyZero(CosmeticLeanDegrees, 0.05f))
	{
		ApplyMeshPitch(TEXT("Abdomen"), -CosmeticLeanDegrees * 0.45f);
		ApplyMeshPitch(TEXT("Torso"), -CosmeticLeanDegrees * 0.55f);
	}

	if (HoldBlendAlpha > 0.01f)
	{
		ApplyMeshPitch(TEXT("UpperArm_L"), 58.0f * HoldBlendAlpha);
		ApplyMeshPitch(TEXT("LowerArm_L"), 14.0f * HoldBlendAlpha);
		ApplyMeshPitch(TEXT("UpperArm_R"), 58.0f * HoldBlendAlpha);
		ApplyMeshPitch(TEXT("LowerArm_R"), 14.0f * HoldBlendAlpha);
	}
	else if (AimBlendAlpha > 0.01f)
	{
		ApplyMeshPitch(TEXT("UpperArm_R"), AimBlendAlpha * (26.0f + AimPitchDegrees * 0.55f));
		ApplyMeshPitch(TEXT("LowerArm_R"), AimBlendAlpha * (8.0f + AimPitchDegrees * 0.20f));
		ApplyMeshPitch(TEXT("Head"), AimBlendAlpha * FMath::Clamp(AimPitchDegrees * 0.25f, -10.0f, 14.0f));
	}

	return true;
}

void UJamCapsuleBotAnimInstance::EnsureDefaultAnimationsLoaded()
{
	if (!LocomotionBlendSpace)
	{
		LocomotionBlendSpace = LoadObject<UBlendSpace>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/BS_CapsuleBot_Locomotion.BS_CapsuleBot_Locomotion"));
	}
	if (!IdleSequence)
	{
		IdleSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotIdle.SK_CapsuleBotIdle"));
	}
	if (!WalkingSequence)
	{
		WalkingSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotWalking.SK_CapsuleBotWalking"));
	}
	if (!RunningSequence)
	{
		RunningSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotRunning.SK_CapsuleBotRunning"));
	}
	if (!JumpSequence)
	{
		JumpSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotJump.SK_CapsuleBotJump"));
	}
	if (!WalkJumpSequence)
	{
		WalkJumpSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotWalkJump.SK_CapsuleBotWalkJump"));
	}
	if (!DeathSequence)
	{
		DeathSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotDeath.SK_CapsuleBotDeath"));
	}
	if (!SittingSequence)
	{
		SittingSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotSitting.SK_CapsuleBotSitting"));
	}
	if (!StandingSequence)
	{
		StandingSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotStanding.SK_CapsuleBotStanding"));
	}
	if (!WaveSequence)
	{
		WaveSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotWave.SK_CapsuleBotWave"));
	}
	if (!YesSequence)
	{
		YesSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotYes.SK_CapsuleBotYes"));
	}
	if (!NoSequence)
	{
		NoSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotNo.SK_CapsuleBotNo"));
	}
	if (!DanceSequence)
	{
		DanceSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotDance.SK_CapsuleBotDance"));
	}
	if (!ThumbsUpSequence)
	{
		ThumbsUpSequence = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotThumbsUp.SK_CapsuleBotThumbsUp"));
	}
}

void UJamCapsuleBotAnimInstance::SetCinematicPoseOverride(EJamCinematicBotPose InPose, float InPlayRate, bool bInLoop, bool bResetTime, float InStartNormalized)
{
	CinematicPoseOverride = InPose;
	CinematicPoseRate = FMath::Max(0.0f, InPlayRate);
	CinematicPoseStartNormalized = FMath::Clamp(InStartNormalized, 0.0f, 1.0f);
	bLoopCinematicPose = bInLoop;
	if (bResetTime)
	{
		++CinematicPoseResetSerial;
	}
}

void UJamCapsuleBotAnimInstance::ClearCinematicPoseOverride()
{
	CinematicPoseOverride = EJamCinematicBotPose::Gameplay;
	CinematicPoseRate = 1.0f;
	CinematicPoseStartNormalized = 0.0f;
	bLoopCinematicPose = true;
	++CinematicPoseResetSerial;
}

FAnimInstanceProxy* UJamCapsuleBotAnimInstance::CreateAnimInstanceProxy()
{
	EnsureDefaultAnimationsLoaded();
	return new FJamCapsuleBotAnimInstanceProxy(this);
}

void UJamCapsuleBotAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}

void UJamCapsuleBotAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	EnsureDefaultAnimationsLoaded();
	HorizontalSpeed = 0.0f;
	SignedVelocityX = 0.0f;
	VerticalVelocityZ = 0.0f;
	bIsMoving = false;
	bIsInAir = false;
	bIsHoldingBlock = false;
	bIsPushingBlock = false;
	bIsPullingBlock = false;
	bIsLaserActive = false;
	AimPitchDegrees = 0.0f;
	CosmeticLeanDegrees = 0.0f;
	TargetFacingYaw = -90.0f;
	CinematicPoseOverride = EJamCinematicBotPose::Gameplay;
	CinematicPoseRate = 1.0f;
	bLoopCinematicPose = true;
}

void UJamCapsuleBotAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (CinematicPoseOverride != EJamCinematicBotPose::Gameplay)
	{
		bIsMoving = (CinematicPoseOverride == EJamCinematicBotPose::Walking);
		HorizontalSpeed = bIsMoving ? 180.0f : 0.0f;
		return;
	}

	AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(TryGetPawnOwner());
	if (!PuzzleChar)
	{
		return;
	}

	const FVector Vel = PuzzleChar->GetVelocity();
	SignedVelocityX = Vel.X;
	VerticalVelocityZ = Vel.Z;

	const UCharacterMovementComponent* MoveComp = PuzzleChar->GetCharacterMovement();
	bIsTraversingWallStairwell = PuzzleChar->IsTraversingWallStairwell();
	HorizontalSpeed = bIsTraversingWallStairwell ? Vel.Size() : FMath::Abs(Vel.X);
	bIsMoving = HorizontalSpeed > 12.0f;
	bIsInAir = MoveComp && MoveComp->IsFalling() && !bIsTraversingWallStairwell;

	if (const UWorld* World = PuzzleChar->GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				bIsFailedOrDead = RunSub->IsRoomFailed();
			}
		}
	}

	bIsHoldingBlock = false;
	bIsPushingBlock = false;
	bIsPullingBlock = false;
	bIsLaserActive = false;
	float DesiredAimPitch = 0.0f;

	if (const UManipulationComponent* Manip = PuzzleChar->GetManipulationComponent())
	{
		if (const APropertyBlock* Held = Manip->GetHeldBlock())
		{
			bIsHoldingBlock = true;
			if (!bIsTraversingWallStairwell)
			{
				SignedVelocityX = Manip->GetGrabTravelSpeed();
				HorizontalSpeed = FMath::Abs(SignedVelocityX);
				bIsMoving = HorizontalSpeed > 8.0f;
			}
			const float DeltaX = Held->GetActorLocation().X - PuzzleChar->GetActorLocation().X;
			if (FMath::Abs(DeltaX) > 1.0f)
			{
				TargetFacingYaw = (DeltaX >= 0.0f) ? -90.0f : 90.0f;
				if (FMath::Abs(SignedVelocityX) > 8.0f)
				{
					const bool bMovingTowardBlock = (SignedVelocityX * DeltaX) > 0.0f;
					bIsPushingBlock = bMovingTowardBlock;
					bIsPullingBlock = !bMovingTowardBlock;
				}
			}
		}
		else if (!Manip->IsManipulationLocked() && !bIsFailedOrDead && !bIsTraversingWallStairwell && Manip->GetTargetBlock() != nullptr)
		{
			const FVector EndPt = Manip->GetLastLaserEndPoint();
			const FVector Delta = EndPt - Manip->GetManipulationOrigin();
			if (Delta.SizeSquared() > 25.0f)
			{
				const float FacingSignX = (TargetFacingYaw < 0.0f) ? 1.0f : -1.0f;
				if (Delta.X * FacingSignX >= -12.0f)
				{
					bIsLaserActive = true;
					const float Horiz = FMath::Max(18.0f, FMath::Abs(Delta.X));
					DesiredAimPitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Delta.Z, Horiz)), -45.0f, 55.0f);
				}
			}
		}
	}

	if (!bIsHoldingBlock && FMath::Abs(SignedVelocityX) > 15.0f)
	{
		TargetFacingYaw = (SignedVelocityX >= 0.0f) ? -90.0f : 90.0f;
	}

	const float SafeDt = FMath::Max(DeltaSeconds, 0.001f);
	AimPitchDegrees = FMath::FInterpTo(AimPitchDegrees, DesiredAimPitch, SafeDt, 14.0f);

	float DesiredLean = 0.0f;
	if (bIsPushingBlock)
	{
		DesiredLean = 10.0f;
	}
	else if (bIsPullingBlock)
	{
		DesiredLean = -8.0f;
	}
	else if (bIsMoving && !bIsInAir)
	{
		DesiredLean = FMath::Clamp((HorizontalSpeed / 600.0f) * 5.0f, 0.0f, 5.0f);
	}
	CosmeticLeanDegrees = FMath::FInterpTo(CosmeticLeanDegrees, DesiredLean, SafeDt, 10.0f);
}
