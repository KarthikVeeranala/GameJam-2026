#include "Cinematics/JamCinematicDirectorActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "UObject/ConstructorHelpers.h"

AJamCinematicBotActor::AJamCinematicBotActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BotMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BotMesh"));
	BotMesh->SetupAttachment(SceneRoot);
	BotMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BotMesh->SetCastShadow(true);
	BotMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	BotMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	BotMesh->SetRelativeScale3D(FVector(0.95f));
	BotMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	BotMesh->SetAnimInstanceClass(UJamCapsuleBotAnimInstance::StaticClass());

	static ConstructorHelpers::FObjectFinderOptional<USkeletalMesh> DefaultBotMesh(TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBot.SK_CapsuleBot"));
	if (DefaultBotMesh.Succeeded())
	{
		BotMesh->SetSkeletalMesh(DefaultBotMesh.Get());
	}
}

void AJamCinematicBotActor::BeginPlay()
{
	Super::BeginPlay();
	EnsureVisualAssetsConfigured();
}

void AJamCinematicBotActor::EnsureVisualAssetsConfigured()
{
	if (!BotMesh)
	{
		return;
	}
	if (!BotMesh->GetSkeletalMeshAsset())
	{
		if (USkeletalMesh* LoadedMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBot.SK_CapsuleBot")))
		{
			BotMesh->SetSkeletalMesh(LoadedMesh);
		}
	}
	if (!BotMesh->GetAnimInstance())
	{
		BotMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		BotMesh->SetAnimInstanceClass(UJamCapsuleBotAnimInstance::StaticClass());
		BotMesh->InitAnim(true);
	}
}

void AJamCinematicBotActor::SetCinematicPose(EJamCinematicBotPose InPose, float PlayRate, bool bLoop, bool bResetTime)
{
	EnsureVisualAssetsConfigured();
	if (!BotMesh)
	{
		return;
	}
	if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(BotMesh->GetAnimInstance()))
	{
		BotAnim->SetCinematicPoseOverride(InPose, PlayRate, bLoop, bResetTime);
	}
}

void AJamCinematicBotActor::SetMeshFacingYaw(float YawDegrees)
{
	if (BotMesh)
	{
		BotMesh->SetRelativeRotation(FRotator(0.0f, YawDegrees, 0.0f));
	}
}

AJamCinematicDirectorActor::AJamCinematicDirectorActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

void AJamCinematicDirectorActor::BeginPlayback(APlayerController* TargetPC, ULevelSequence* OptionalSequence, bool bAllowCameraBlend)
{
	BoundController = TargetPC;
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!CinematicCameraActor)
	{
		FActorSpawnParameters CamParams;
		CamParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CamParams.ObjectFlags |= RF_Transient;
		CinematicCameraActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), GetActorLocation(), GetActorRotation(), CamParams);
		if (CinematicCameraActor)
		{
			if (UCameraComponent* CamComp = CinematicCameraActor->GetCameraComponent())
			{
				CamComp->SetProjectionMode(ECameraProjectionMode::Perspective);
				CamComp->SetFieldOfView(45.0f);
				CamComp->SetConstraintAspectRatio(true);
				CamComp->SetAspectRatio(1.777778f);
			}
		}
	}

	if (TargetPC && CinematicCameraActor && bAllowCameraBlend)
	{
		TargetPC->SetViewTarget(CinematicCameraActor);
	}

	if (OptionalSequence && !SequencePlayer)
	{
		FMovieSceneSequencePlaybackSettings Settings;
		Settings.bAutoPlay = false;
		Settings.bPauseAtEnd = true;
		ALevelSequenceActor* OutSeqActor = nullptr;
		SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(World, OptionalSequence, Settings, OutSeqActor);
		SequenceActor = OutSeqActor;
		if (SequencePlayer)
		{
			SequencePlayer->Play();
		}
	}
}

void AJamCinematicDirectorActor::SetCameraPose(const FVector& WorldLocation, const FRotator& WorldRotation, float FieldOfView)
{
	if (CinematicCameraActor)
	{
		CinematicCameraActor->SetActorLocationAndRotation(WorldLocation, WorldRotation);
		if (UCameraComponent* CamComp = CinematicCameraActor->GetCameraComponent())
		{
			CamComp->SetFieldOfView(FMath::Clamp(FieldOfView, 20.0f, 95.0f));
		}
	}
}

void AJamCinematicDirectorActor::EndPlayback(AActor* RestoreViewTarget, float BlendSeconds, bool bDestroyCamera)
{
	if (SequencePlayer)
	{
		SequencePlayer->Stop();
		SequencePlayer = nullptr;
	}
	if (SequenceActor && IsValid(SequenceActor))
	{
		SequenceActor->Destroy();
		SequenceActor = nullptr;
	}

	APlayerController* PC = BoundController.Get();
	if (PC && RestoreViewTarget && IsValid(RestoreViewTarget))
	{
		if (BlendSeconds > 0.02f)
		{
			FViewTargetTransitionParams TransitionParams;
			TransitionParams.BlendTime = BlendSeconds;
			TransitionParams.BlendFunction = EViewTargetBlendFunction::VTBlend_Cubic;
			PC->SetViewTarget(RestoreViewTarget, TransitionParams);
		}
		else
		{
			PC->SetViewTarget(RestoreViewTarget);
		}
	}

	if (bDestroyCamera && CinematicCameraActor && IsValid(CinematicCameraActor))
	{
		CinematicCameraActor->Destroy();
		CinematicCameraActor = nullptr;
	}
}

void AJamCinematicDirectorActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndPlayback(nullptr, 0.0f, true);
	Super::EndPlay(EndPlayReason);
}
