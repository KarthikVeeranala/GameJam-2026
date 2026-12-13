#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamCinematicDirectorActor.generated.h"

class ACameraActor;
class ALevelSequenceActor;
class APlayerController;
class UJamCapsuleBotAnimInstance;
class ULevelSequence;
class ULevelSequencePlayer;
class USkeletalMeshComponent;

/**
 * Lightweight standalone CapsuleBot visual actor used in dedicated cinematic maps
 * (such as L_EndingTerrace) without spawning puzzle gameplay or HUD pollution.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamCinematicBotActor : public AActor
{
	GENERATED_BODY()

public:
	AJamCinematicBotActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cinematic")
	TObjectPtr<USkeletalMeshComponent> BotMesh;

	/** Overrides the skeletal animation pose cleanly using CapsuleBot's shared native AnimInstance. */
	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetCinematicPose(EJamCinematicBotPose InPose, float PlayRate = 1.0f, bool bLoop = true, bool bResetTime = true);

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void SetMeshFacingYaw(float YawDegrees);

protected:
	virtual void BeginPlay() override;
	void EnsureVisualAssetsConfigured();
};

/**
 * Transient world-local cinematic camera and Sequencer coordinator spawned by UJamCinematicSubsystem.
 * Keeps authored puzzle levels clean while executing LevelSequence tracks and smooth camera framing.
 */
UCLASS(NotPlaceable)
class JAMSTARTER_API AJamCinematicDirectorActor : public AActor
{
	GENERATED_BODY()

public:
	AJamCinematicDirectorActor();

	/** Initializes a dedicated side-safe ACameraActor and optional LevelSequence playback. */
	void BeginPlayback(APlayerController* TargetPC, ULevelSequence* OptionalSequence, bool bAllowCameraBlend);

	/** Updates the active cinematic camera transform and horizontal FOV smoothly. */
	void SetCameraPose(const FVector& WorldLocation, const FRotator& WorldRotation, float FieldOfView = 45.0f);

	/** Cleanly stops Sequencer playback, blends camera back to gameplay view target, and clears spawned helpers. */
	void EndPlayback(AActor* RestoreViewTarget, float BlendSeconds, bool bDestroyCamera);

	ACameraActor* GetCameraActor() const { return CinematicCameraActor; }
	ULevelSequencePlayer* GetSequencePlayer() const { return SequencePlayer; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> CinematicCameraActor;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> SequencePlayer;

	TWeakObjectPtr<APlayerController> BoundController;
};
