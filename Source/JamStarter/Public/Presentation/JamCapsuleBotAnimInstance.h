#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamCapsuleBotAnimInstance.generated.h"

class UAnimSequence;
class UBlendSpace;

/**
 * Thread-safe animation proxy for SK_CapsuleBot.
 * Evaluates BS_CapsuleBot_Locomotion (or Idle/Walk/Run fallback), Jump/WalkJump airborne poses,
 * Death pose on room failure, and subtle cosmetic push/pull lean without altering capsule physics.
 */
USTRUCT()
struct JAMSTARTER_API FJamCapsuleBotAnimInstanceProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

public:
	FJamCapsuleBotAnimInstanceProxy() = default;
	explicit FJamCapsuleBotAnimInstanceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	UPROPERTY(Transient)
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> RunAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> JumpAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WalkJumpAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> DeathAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> SittingAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> StandingAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WaveAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> YesAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> NoAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> DanceAnim;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ThumbsUpAnim;

	EJamCinematicBotPose CinematicPoseOverride = EJamCinematicBotPose::Gameplay;
	float CinematicPoseTime = 0.0f;
	float CinematicPoseRate = 1.0f;
	float CinematicPoseStartNormalized = 0.0f;
	bool bLoopCinematicPose = true;
	bool bPendingPoseTimeReset = false;
	uint64 SeenResetSerial = 0;

	float HorizontalSpeed = 0.0f;
	float SignedVelocityX = 0.0f;
	float VerticalVelocityZ = 0.0f;
	bool bIsInAir = false;
	bool bWasInAir = false;
	bool bIsFailedOrDead = false;
	bool bIsHoldingBlock = false;
	bool bIsPushingBlock = false;
	bool bIsPullingBlock = false;
	bool bIsTraversingWallStairwell = false;
	bool bIsLaserActive = false;
	float AimPitchDegrees = 0.0f;
	float CosmeticLeanDegrees = 0.0f;

	float LocomotionTime = 0.0f;
	float AirTime = 0.0f;
	float DeathTime = 0.0f;
	float AirBlendAlpha = 0.0f;
	float HoldBlendAlpha = 0.0f;
	float AimBlendAlpha = 0.0f;
	float LandSquashTime = 0.0f;
	float AliveBobTime = 0.0f;
	float IdleStandTimer = 0.0f;
	float NextIdleFidgetDelay = 3.2f;
	float ActiveIdleFidgetTime = 0.0f;
	float IdleFidgetBlendAlpha = 0.0f;
	bool bPlayingIdleFidget = false;
	int32 IdleFidgetKind = 0;
	int32 IdleFidgetCounter = 0;

	TArray<FBlendSampleData> BlendSampleCache;
	int32 CachedTriangulationIndex = INDEX_NONE;
};

/**
 * Native AnimInstance for SK_CapsuleBot.
 * Reads authoritative movement, airborne, stairwell, and Green push/pull states from
 * AJamPuzzleCharacter and computes cosmetic locomotion/lean variables without altering physics.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamCapsuleBotAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> IdleSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> WalkingSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> RunningSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> JumpSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> WalkJumpSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets")
	TObjectPtr<UAnimSequence> DeathSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|Cinematics")
	TObjectPtr<UAnimSequence> SittingSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|Cinematics")
	TObjectPtr<UAnimSequence> StandingSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|Cinematics")
	TObjectPtr<UAnimSequence> WaveSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|Cinematics")
	TObjectPtr<UAnimSequence> YesSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|Cinematics")
	TObjectPtr<UAnimSequence> NoSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|IdleFidgets")
	TObjectPtr<UAnimSequence> DanceSequence;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CapsuleBot|Assets|IdleFidgets")
	TObjectPtr<UAnimSequence> ThumbsUpSequence;

	UFUNCTION(BlueprintCallable, Category = "CapsuleBot|Cinematics")
	void SetCinematicPoseOverride(EJamCinematicBotPose InPose, float InPlayRate = 1.0f, bool bInLoop = true, bool bResetTime = true, float InStartNormalized = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "CapsuleBot|Cinematics")
	void ClearCinematicPoseOverride();

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Cinematics")
	EJamCinematicBotPose CinematicPoseOverride = EJamCinematicBotPose::Gameplay;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Cinematics")
	float CinematicPoseRate = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Cinematics")
	float CinematicPoseStartNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Cinematics")
	bool bLoopCinematicPose = true;

	uint64 CinematicPoseResetSerial = 0;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Locomotion")
	float HorizontalSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Locomotion")
	float SignedVelocityX = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Locomotion")
	float VerticalVelocityZ = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Locomotion")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Locomotion")
	bool bIsInAir = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Interaction")
	bool bIsHoldingBlock = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Interaction")
	bool bIsPushingBlock = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Interaction")
	bool bIsPullingBlock = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Interaction")
	bool bIsTraversingWallStairwell = false;

	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|State")
	bool bIsFailedOrDead = false;

	/** Subtle cosmetic torso/body lean angle (degrees) for acceleration and Green push/pull effort. */
	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Procedural")
	float CosmeticLeanDegrees = 0.0f;

	/** True when non-grabbing laser aiming is active. */
	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Procedural")
	bool bIsLaserActive = false;

	/** Target elevation angle in degrees (-45..+55) when aiming laser in facing hemisphere. */
	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Procedural")
	float AimPitchDegrees = 0.0f;

	/** Smoothly interpolated character mesh facing yaw (-90 = +X right, +90 = -X left). */
	UPROPERTY(BlueprintReadOnly, Category = "CapsuleBot|Procedural")
	float TargetFacingYaw = -90.0f;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	void EnsureDefaultAnimationsLoaded();
};
