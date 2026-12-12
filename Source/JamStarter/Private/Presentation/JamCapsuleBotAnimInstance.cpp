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
	AirBlendAlpha = 0.0f;
	LandSquashTime = 0.0f;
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

		HorizontalSpeed = BotAnim->HorizontalSpeed;
		bIsInAir = BotAnim->bIsInAir;
		bIsFailedOrDead = BotAnim->bIsFailedOrDead;
		bIsPushingOrPulling = BotAnim->bIsPushingBlock || BotAnim->bIsPullingBlock;
		CosmeticLeanDegrees = BotAnim->CosmeticLeanDegrees;
	}

	const float ClampedDt = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);

	// Advance locomotion time
	if (LocomotionBlendSpace && LocomotionBlendSpace->GetSamplesFromBlendInput(FVector(HorizontalSpeed, 0.0f, 0.0f), BlendSampleCache, CachedTriangulationIndex, true))
	{
		const float CycleLen = FMath::Max(0.1f, LocomotionBlendSpace->GetAnimationLengthFromSampleData(BlendSampleCache));
		LocomotionTime = FMath::Fmod(LocomotionTime + ClampedDt, CycleLen);
	}
	else if (IdleAnim)
	{
		const float CycleLen = FMath::Max(0.1f, (HorizontalSpeed > 320.0f && RunAnim) ? RunAnim->GetPlayLength()
			: ((HorizontalSpeed > 15.0f && WalkAnim) ? WalkAnim->GetPlayLength() : IdleAnim->GetPlayLength()));
		LocomotionTime = FMath::Fmod(LocomotionTime + ClampedDt, CycleLen);
	}

	// Track jump & landing transitions
	if (bIsInAir && !bWasInAir)
	{
		AirTime = 0.0f;
	}
	if (!bIsInAir && bWasInAir)
	{
		LandSquashTime = 0.18f;
	}
	bWasInAir = bIsInAir;

	if (bIsInAir)
	{
		const UAnimSequence* ActiveJump = (HorizontalSpeed > 120.0f && WalkJumpAnim) ? WalkJumpAnim.Get() : JumpAnim.Get();
		const float JumpLen = ActiveJump ? FMath::Max(0.1f, ActiveJump->GetPlayLength()) : 0.73f;
		AirTime = FMath::Min(AirTime + ClampedDt, JumpLen);
	}
	if (LandSquashTime > 0.0f)
	{
		LandSquashTime = FMath::Max(0.0f, LandSquashTime - ClampedDt);
	}

	AirBlendAlpha = FMath::FInterpTo(AirBlendAlpha, bIsInAir ? 1.0f : 0.0f, FMath::Max(ClampedDt, 0.001f), 14.0f);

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

	// 1. Evaluate ground locomotion pose (BlendSpace1D preferred, Idle/Walk/Run fallback)
	if (LocomotionBlendSpace && BlendSampleCache.Num() > 0)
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

	// 3. Apply subtle cosmetic forward/back lean & landing dip on root bone without affecting physics capsule
	if (Output.Pose.GetNumBones() > 0)
	{
		const FCompactPoseBoneIndex RootIdx(0);
		FTransform RootXf = Output.Pose[RootIdx];
		float PitchDeg = CosmeticLeanDegrees;
		if (LandSquashTime > 0.0f)
		{
			const float DipAlpha = FMath::Sin((LandSquashTime / 0.18f) * PI);
			PitchDeg += DipAlpha * 5.0f;
			FVector Scale = RootXf.GetScale3D();
			Scale.Z *= (1.0f - DipAlpha * 0.06f);
			RootXf.SetScale3D(Scale);
		}
		if (!FMath::IsNearlyZero(PitchDeg, 0.05f))
		{
			const FQuat LeanQuat(FRotator(0.0f, 0.0f, PitchDeg));
			RootXf.SetRotation(RootXf.GetRotation() * LeanQuat);
		}
		Output.Pose[RootIdx] = RootXf;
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
	bIsTraversingWallStairwell = false;
	bIsFailedOrDead = false;
	CosmeticLeanDegrees = 0.0f;
	TargetFacingYaw = 0.0f;
}

void UJamCapsuleBotAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(TryGetPawnOwner());
	if (!PuzzleChar)
	{
		return;
	}

	const FVector Vel = PuzzleChar->GetVelocity();
	SignedVelocityX = Vel.X;
	HorizontalSpeed = FMath::Abs(Vel.X);
	VerticalVelocityZ = Vel.Z;
	bIsMoving = HorizontalSpeed > 12.0f;

	const UCharacterMovementComponent* MoveComp = PuzzleChar->GetCharacterMovement();
	bIsTraversingWallStairwell = PuzzleChar->IsTraversingWallStairwell();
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

	if (const UManipulationComponent* Manip = PuzzleChar->GetManipulationComponent())
	{
		if (const APropertyBlock* Held = Manip->GetHeldBlock())
		{
			bIsHoldingBlock = true;
			const float DeltaX = Held->GetActorLocation().X - PuzzleChar->GetActorLocation().X;
			if (FMath::Abs(DeltaX) > 1.0f)
			{
				TargetFacingYaw = (DeltaX >= 0.0f) ? 0.0f : 180.0f;
				if (FMath::Abs(SignedVelocityX) > 8.0f)
				{
					const bool bMovingTowardBlock = (SignedVelocityX * DeltaX) > 0.0f;
					bIsPushingBlock = bMovingTowardBlock;
					bIsPullingBlock = !bMovingTowardBlock;
				}
			}
		}
	}

	if (!bIsHoldingBlock && FMath::Abs(SignedVelocityX) > 15.0f)
	{
		TargetFacingYaw = (SignedVelocityX >= 0.0f) ? 0.0f : 180.0f;
	}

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
	CosmeticLeanDegrees = FMath::FInterpTo(CosmeticLeanDegrees, DesiredLean, FMath::Max(DeltaSeconds, 0.001f), 10.0f);
}
