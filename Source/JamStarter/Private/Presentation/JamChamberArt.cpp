#include "Presentation/JamStonework.h"
#include "Misc/App.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/WallStairwellActor.h"

namespace JamStone
{
	struct FChapterLight
	{
		float Pitch, Yaw, Sun, Sky, Warmth, Haze;
		int32 BayWidth, Height, OpenEvery;
	};

	// Spacious open-air architectural rhythm & soft sunlit/cool-shadow balance per chamber beat.
	static constexpr FChapterLight Chapters[] = {
		{-38,-56, 3.80f,2.65f,.22f,.010f, 820, 680,1}, // L00: quiet morning awakening
		{-32,-48, 4.10f,2.45f,.20f,.011f, 760, 820,2}, // L01: calm shaded gallery & sealed passage
		{-44,-60, 4.00f,2.60f,.18f,.011f, 840, 880,1}, // L02: dual-level sanctuary
		{-36,-44, 4.20f,2.65f,.28f,.012f, 880, 960,1}, // L03: airy sunlit gallery over cool court
		{-28,-38, 4.30f,2.40f,.32f,.012f, 900,1040,2}, // L04: calm permanence & long shadows
		{-46,-62, 4.05f,2.75f,.20f,.014f, 940,1220,1}, // L05: tall open atrium
		{-34,-54, 4.10f,2.60f,.36f,.011f, 840, 920,1}, // L06: warm sunlit workshop & terrace
		{-26,-50, 4.50f,2.70f,.44f,.013f,1020,1180,1}  // L07: expansive golden open horizon
	};

	static UMaterialInterface* LoadWorldAlignedStoneBase()
	{
		if (UMaterialInterface* Matte = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone")))
		{
			return Matte;
		}
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_FloorSlab.MI_Stone_FloorSlab"));
	}

	// Batch by mesh and clean world-projected matte limestone finish. Never touches actor collision.
	class FCourse
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		FVector NativeSize, Pivot;
		TArray<FTransform> Pieces;
	public:
		FCourse(USceneComponent* Parent, const TCHAR* Name, const TCHAR* Finish, FLinearColor Tint, float WorldTileCm)
		{
			const FString Asset = FString::Printf(TEXT("/Game/Art/Environment/Meshes/SM_Arch_%s.SM_Arch_%s"), Name, Name);
			auto* Source = LoadObject<UStaticMesh>(nullptr, *Asset);
			if (!Source) return;
			const FBox Box = Source->GetBoundingBox();
			NativeSize = Box.GetSize();
			Pivot = Box.GetCenter();
			if (NativeSize.GetMin() < .01) return;
			Mesh = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner(), NAME_None, RF_Transient);
			Mesh->SetupAttachment(Parent);
			Mesh->SetStaticMesh(Source);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->SetCanEverAffectNavigation(false);
			Mesh->SetCastShadow(false);
			Mesh->ComponentTags.Add(TEXT("JamStonework"));
			UMaterialInterface* Base = (FCString::Strcmp(Finish, TEXT("AshlarWall")) == 0)
				? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_AshlarWall.MI_Stone_AshlarWall"))
				: LoadWorldAlignedStoneBase();
			if (Base)
			{
				auto* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
				Material->SetVectorParameterValue(TEXT("Tint"), Tint);
				Material->SetScalarParameterValue(TEXT("WorldTileSize"), WorldTileCm);
				Material->SetScalarParameterValue(TEXT("UVScale"), FMath::Clamp(WorldTileCm / 70.0f, 1.5f, 5.5f));
				for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot) Mesh->SetMaterial(Slot, Material);
			}
		}

		bool Ready() const { return Mesh != nullptr; }

		void Place(double X, double Y, double Z, double W, double D, double H)
		{
			if (!Mesh || Y + D*.5 > -150.0 || W <= 0 || D <= 0 || H <= 0) return;
			const FVector Scale = FVector(W,D,H) / NativeSize;
			Pieces.Emplace(FQuat::Identity, FVector(X,Y,Z) - Pivot*Scale, Scale);
		}

		void Finish()
		{
			if (!Mesh || Pieces.IsEmpty()) return;
			Mesh->AddInstances(Pieces, false, false, false);
			Mesh->RegisterComponent();
		}
	};

	static void HarmonizeStaticArchitectureMaterials(UWorld& World)
	{
		UMaterialInterface* MatteLimestone = LoadWorldAlignedStoneBase();
		UMaterialInterface* AshlarWall = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_AshlarWall.MI_Stone_AshlarWall"));
		if (!MatteLimestone)
		{
			return;
		}

		UMaterialInstanceDynamic* WalkableLimestoneMID = UMaterialInstanceDynamic::Create(MatteLimestone, &World);
		WalkableLimestoneMID->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.92f, 0.90f, 0.86f));
		WalkableLimestoneMID->SetScalarParameterValue(TEXT("WorldTileSize"), 240.0f);
		WalkableLimestoneMID->SetScalarParameterValue(TEXT("GrainStrength"), 0.22f);
		WalkableLimestoneMID->SetScalarParameterValue(TEXT("RoughnessVal"), 0.90f);

		UMaterialInstanceDynamic* MuteTrimMID = UMaterialInstanceDynamic::Create(MatteLimestone, &World);
		MuteTrimMID->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.87f, 0.87f, 0.85f));
		MuteTrimMID->SetScalarParameterValue(TEXT("WorldTileSize"), 220.0f);
		MuteTrimMID->SetScalarParameterValue(TEXT("GrainStrength"), 0.16f);
		MuteTrimMID->SetScalarParameterValue(TEXT("RoughnessVal"), 0.92f);

		UMaterialInstanceDynamic* SoftAshlarMID = AshlarWall ? UMaterialInstanceDynamic::Create(AshlarWall, &World) : MuteTrimMID;
		if (AshlarWall && SoftAshlarMID)
		{
			SoftAshlarMID->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.82f, 0.84f, 0.86f));
			SoftAshlarMID->SetScalarParameterValue(TEXT("UVScale"), 3.6f);
		}

		auto ApplyCleanStoneSlots = [&](UStaticMeshComponent* Comp, bool bTreatAsDecor)
		{
			if (!Comp || !Comp->GetStaticMesh()) return;
			const int32 NumMats = Comp->GetNumMaterials();
			for (int32 Slot = 0; Slot < NumMats; ++Slot)
			{
				const UMaterialInterface* Existing = Comp->GetMaterial(Slot);
				if (!Existing) continue;
				const FString MatName = Existing->GetName();
				if (MatName.Contains(TEXT("LimestoneTrim")) || MatName.Contains(TEXT("FloorSlab")) || MatName.Contains(TEXT("StairTread")))
				{
					Comp->SetMaterial(Slot, bTreatAsDecor ? MuteTrimMID : WalkableLimestoneMID);
				}
				else if (MatName.Contains(TEXT("AshlarWall")))
				{
					const FVector Scale3D = Comp->GetComponentScale();
					const bool bStretchedBrick = (Scale3D.Z < 0.01f) || (Scale3D.X / Scale3D.Z > 2.6f) || (Scale3D.Z / FMath::Max(0.01f, Scale3D.X) > 2.6f);
					Comp->SetMaterial(Slot, bStretchedBrick ? MuteTrimMID : SoftAshlarMID);
				}
			}
		};

		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
			ApplyCleanStoneSlots(Comp, Comp && Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		}
		for (TActorIterator<AWallStairwellActor> It(&World); It; ++It)
		{
			TArray<UStaticMeshComponent*> Meshes;
			It->GetComponents<UStaticMeshComponent>(Meshes);
			for (UStaticMeshComponent* Comp : Meshes)
			{
				ApplyCleanStoneSlots(Comp, true);
			}
		}
	}

	static void LightRoom(UWorld& World, int32 Index, const FChapterLight& C, FVector Exit)
	{
		const FLinearColor Sunlight = FMath::Lerp(FLinearColor(0.98f, 0.97f, 0.94f), FLinearColor(1.0f, 0.90f, 0.76f), C.Warmth);
		for (TActorIterator<ADirectionalLight> It(&World); It; ++It)
		{
			auto* Sun = It->FindComponentByClass<UDirectionalLightComponent>();
			if (!Sun) continue;
			Sun->SetMobility(EComponentMobility::Movable);
			Sun->SetWorldRotation(FRotator(C.Pitch, C.Yaw, 0));
			Sun->SetIntensity(C.Sun);
			Sun->SetLightColor(Sunlight);
		}
		for (TActorIterator<ASkyLight> It(&World); It; ++It)
		{
			auto* Sky = It->GetLightComponent();
			if (!Sky) continue;
			Sky->SetMobility(EComponentMobility::Movable);
			Sky->SetLightColor(FLinearColor(0.79f, 0.89f, 1.0f));
			Sky->SetIntensity(C.Sky);
			Sky->RecaptureSky();
		}
		for (TActorIterator<APointLight> It(&World); It; ++It)
		{
			auto* Fill = It->FindComponentByClass<UPointLightComponent>();
			if (!Fill) continue;
			Fill->SetMobility(EComponentMobility::Movable);
			const bool bExitSide = FMath::Abs(It->GetActorLocation().X - Exit.X) < 1050;
			const bool bWarm = Index == 6 || (bExitSide && Index != 3);
			Fill->SetLightColor(bWarm ? FLinearColor(1.0f, 0.90f, 0.74f) : FLinearColor(0.74f, 0.85f, 0.98f));
			Fill->SetIntensity(bExitSide ? 115.0f : 85.0f);
		}
		for (TActorIterator<ARoomCameraActor> It(&World); It; ++It)
		{
			auto& Settings = It->GetCameraComponent()->PostProcessSettings;
			Settings.bOverride_BloomIntensity = Settings.bOverride_MotionBlurAmount = true;
			Settings.bOverride_SceneFringeIntensity = Settings.bOverride_VignetteIntensity = true;
			Settings.BloomIntensity = 0.11f;
			Settings.MotionBlurAmount = Settings.SceneFringeIntensity = 0.0f;
			Settings.VignetteIntensity = 0.12f;
			Settings.bOverride_AutoExposureBias = true;
			Settings.AutoExposureBias = 0.08f;
		}
		if (auto* Fog = World.SpawnActor<AExponentialHeightFog>())
		{
			auto* Haze = Fog->GetComponent();
			Haze->SetMobility(EComponentMobility::Movable);
			Haze->SetFogDensity(C.Haze);
			Haze->SetFogHeightFalloff(0.085f);
			Haze->SetFogMaxOpacity(0.45f);
			Haze->SetStartDistance(1100.0f);
			Haze->SetFogInscatteringColor(FLinearColor(0.74f, 0.83f, 0.92f));
			Haze->SetVolumetricFog(false);
		}
	}

	void DressChamber(UWorld& World)
	{
		if (!IsCampaign(&World) || !FApp::CanEverRender()) return;
		const int32 Index = UGameplayStatics::GetCurrentLevelName(&World, true)[8] - '0';
		const auto& C = Chapters[FMath::Clamp(Index, 0, 7)];
		FVector Exit = FVector::ZeroVector;
		for (TActorIterator<ARoomExitActor> It(&World); It; ++It) { Exit = It->GetActorLocation(); break; }

		HarmonizeStaticArchitectureMaterials(World);

		double Left = 0.0, Right = 0.0;
		bool bHasSpan = false;
		TArray<UStaticMeshComponent*> Backing;
		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			auto* Part = It->GetStaticMeshComponent();
			if (!Part || !Part->GetStaticMesh()) continue;
			const FVector P = Part->Bounds.Origin, E = Part->Bounds.BoxExtent;
			if (FMath::Abs(P.Y + 300.0) < 40.0 && E.X > 600.0)
			{
				Left = bHasSpan ? FMath::Min(Left, P.X - E.X) : (P.X - E.X);
				Right = bHasSpan ? FMath::Max(Right, P.X + E.X) : (P.X + E.X);
				bHasSpan = true;
			}
			if (Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;

			const FString MeshName = Part->GetStaticMesh()->GetName();
			const bool bIsRearClutter = (P.Y <= -205.0) &&
				(MeshName.Contains(TEXT("WallPanel")) ||
				 MeshName.Contains(TEXT("RecessFrame")) ||
				 MeshName.Contains(TEXT("Balustrade")) ||
				 MeshName.Contains(TEXT("Pillar")) ||
				 MeshName.Contains(TEXT("Archway")));
			if (bIsRearClutter)
			{
				Backing.Add(Part);
			}
		}

		auto* Host = World.SpawnActor<AActor>();
		if (!Host) return;
		Host->SetActorEnableCollision(false);
		auto* Root = NewObject<USceneComponent>(Host, NAME_None, RF_Transient);
		Host->SetRootComponent(Root);
		Root->RegisterComponent();
		LightRoom(World, Index, C, Exit);
		if (Right <= Left) return;

		const FLinearColor Ivory(0.93f, 0.92f, 0.89f);
		const FLinearColor CoolStone(0.85f, 0.87f, 0.90f);
		const FLinearColor PlinthShade(0.76f, 0.79f, 0.83f);
		const FLinearColor HorizonMist(0.78f, 0.84f, 0.90f);

		FCourse Piers(Root, TEXT("Pillar"), TEXT("MatteLimestone"), CoolStone, 240.0f);
		FCourse Arches(Root, TEXT("Archway"), TEXT("MatteLimestone"), Ivory, 240.0f);
		FCourse Ashlar(Root, TEXT("WallPanel"), TEXT("AshlarWall"), PlinthShade, 260.0f);
		FCourse Coping(Root, TEXT("FloorSlab"), TEXT("MatteLimestone"), Ivory, 240.0f);
		FCourse Horizon(Root, TEXT("Pillar"), TEXT("MatteLimestone"), HorizonMist, 320.0f);
		FCourse HorizonArch(Root, TEXT("Archway"), TEXT("MatteLimestone"), HorizonMist, 320.0f);
		FCourse Portal(Root, TEXT("Doorframe"), TEXT("MatteLimestone"), FLinearColor(0.98f, 0.90f, 0.72f), 200.0f);
		if (!Piers.Ready() || !Arches.Ready() || !Ashlar.Ready() || !Coping.Ready()) return;

		const int Bays = FMath::Max(2, FMath::RoundToInt((Right - Left) / C.BayWidth));
		const double W = (Right - Left) / Bays;
		const double H = C.Height;
		for (int I = 0; I <= Bays; ++I)
		{
			const double X = Left + I * W;
			const double PierBottom = -420.0;
			const double PierHeight = (H - PierBottom);
			Piers.Place(X, -640, PierBottom + PierHeight * 0.5, 76, 92, PierHeight);
			Coping.Place(X, -640, H - 24, 118, 124, 28);
			if (I == Bays) break;

			const double Mid = X + W * 0.5;
			const bool bOpenSky = (I > 0 && I < Bays - 1 && (I % C.OpenEvery == 0 || Index != 1));
			if (bOpenSky)
			{
				Arches.Place(Mid, -660, H * 0.52, W - 36, 72, H * 0.92);
			}
			else
			{
				Ashlar.Place(Mid, -720, H * 0.5, W, 64, H);
			}
			Ashlar.Place(Mid, -730, -425, W, 96, 810);
			Coping.Place(Mid, -630, -24, W, 118, 28);
			if (Index != 7)
			{
				Coping.Place(Mid, -640, H, W, 116, 42);
			}
		}

		// Keep Chamber 00 intimate and enclosed; place grounded distant aqueduct silhouettes in Chambers 02–07
		if (Index >= 2)
		{
			for (int I = -3; I <= 3; ++I)
			{
				const double X = (Left + Right) * 0.5 + I * 1450.0;
				const double ZTop = 260.0 + ((I + 4) * 3 + Index) % 3 * 120.0;
				const double Y = -2950.0 - (FMath::Abs(I) % 2) * 420.0;
				const double PillarHeight = 980.0;
				Horizon.Place(X, Y, ZTop - PillarHeight * 0.5, 290, 360, PillarHeight);
				if (I < 3 && I % 2 != 0)
				{
					HorizonArch.Place(X + 725.0, Y - 60.0, ZTop - 360.0, 1180, 160, 720);
				}
			}
		}

		Portal.Place(Exit.X, -170, Exit.Z + 144, 210, 62, 288);
		Coping.Place(Exit.X, -166, Exit.Z + 288, 260, 82, 22);

		Piers.Finish();
		Arches.Finish();
		Ashlar.Finish();
		Coping.Finish();
		Horizon.Finish();
		HorizonArch.Finish();
		Portal.Finish();

		for (auto* Panel : Backing)
		{
			Panel->SetHiddenInGame(true);
		}
		UE_LOG(LogTemp, Display, TEXT("JamStone calm chamber %d: %d spacious bays, hid %d cluttered backing panels"), Index, Bays, Backing.Num());
	}
}
