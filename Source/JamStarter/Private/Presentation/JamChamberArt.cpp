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
		FLinearColor FogColor;
		FLinearColor SkyColor;
	};

	// Chapter-wide daylight, mist, and architectural cadence for all 8 chambers (L00-L07).
	static constexpr FChapterLight Chapters[] = {
		{-38, -56, 3.85f, 2.55f, 0.28f, 0.011f, 760,  680, 2, FLinearColor(0.76f, 0.84f, 0.90f), FLinearColor(0.80f, 0.89f, 1.00f)}, // L00: quiet morning awakening
		{-31, -47, 4.15f, 2.35f, 0.24f, 0.012f, 740,  820, 2, FLinearColor(0.70f, 0.80f, 0.90f), FLinearColor(0.76f, 0.87f, 1.00f)}, // L01: shaded gallery & sealed passage
		{-44, -60, 4.10f, 2.50f, 0.22f, 0.012f, 800,  880, 2, FLinearColor(0.72f, 0.81f, 0.89f), FLinearColor(0.78f, 0.88f, 1.00f)}, // L02: dual-level mechanism sanctuary
		{-36, -44, 4.35f, 2.60f, 0.34f, 0.013f, 840,  960, 1, FLinearColor(0.76f, 0.83f, 0.90f), FLinearColor(0.82f, 0.90f, 1.00f)}, // L03: airy sunlit gallery over cool court
		{-27, -38, 4.45f, 2.40f, 0.38f, 0.013f, 860, 1040, 2, FLinearColor(0.77f, 0.82f, 0.88f), FLinearColor(0.80f, 0.88f, 0.98f)}, // L04: calm permanence & long shadows
		{-46, -62, 4.20f, 2.65f, 0.26f, 0.014f, 900, 1220, 1, FLinearColor(0.73f, 0.82f, 0.91f), FLinearColor(0.80f, 0.89f, 1.00f)}, // L05: tall open atrium
		{-33, -54, 4.25f, 2.55f, 0.42f, 0.012f, 820,  920, 1, FLinearColor(0.80f, 0.84f, 0.88f), FLinearColor(0.84f, 0.90f, 0.98f)}, // L06: sunlit workshop & terrace
		{-25, -50, 4.65f, 2.65f, 0.52f, 0.014f, 980, 1180, 1, FLinearColor(0.85f, 0.83f, 0.80f), FLinearColor(0.88f, 0.91f, 0.98f)}  // L07: golden open sanctuary horizon
	};

	// Preserves textured masonry detail while keeping foreground geometry calm and distinct from recessed background planes.
	class FCourse
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		FVector NativeSize = FVector::OneVector;
		FVector Pivot = FVector::ZeroVector;
		TArray<FTransform> Pieces;
	public:
		FCourse(USceneComponent* Parent, const TCHAR* AssetPath, const TCHAR* MaterialPath, FLinearColor Tint, float UVScale)
		{
			auto* Source = LoadObject<UStaticMesh>(nullptr, AssetPath);
			if (!Source) return;
			const FBox Box = Source->GetBoundingBox();
			NativeSize = Box.GetSize();
			Pivot = Box.GetCenter();
			if (NativeSize.GetMin() < 0.01) return;

			Mesh = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner(), NAME_None, RF_Transient);
			Mesh->SetupAttachment(Parent);
			Mesh->SetStaticMesh(Source);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->SetCanEverAffectNavigation(false);
			Mesh->SetCastShadow(false);
			Mesh->ComponentTags.Add(TEXT("JamStonework"));

			if (MaterialPath && MaterialPath[0] != TEXT('\0'))
			{
				if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
				{
					auto* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
					Material->SetVectorParameterValue(TEXT("Tint"), Tint);
					Material->SetScalarParameterValue(TEXT("UVScale"), UVScale);
					Material->SetScalarParameterValue(TEXT("WorldTileSize"), FMath::Max(160.0f, UVScale * 90.0f));
					Material->SetScalarParameterValue(TEXT("GrainStrength"), 0.28f);
					for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
					{
						Mesh->SetMaterial(Slot, Material);
					}
				}
			}
		}

		bool Ready() const { return Mesh != nullptr; }

		void Place(double X, double Y, double Z, double W, double D, double H, double YawDeg = 0.0)
		{
			if (!Mesh || Y + D * 0.5 > -150.0 || W <= 0.0 || D <= 0.0 || H <= 0.0) return;
			const FVector Scale = FVector(W, D, H) / NativeSize;
			const FQuat Rot = FRotator(0.0, YawDeg, 0.0).Quaternion();
			const FVector Offset = Rot.RotateVector(Pivot * Scale);
			Pieces.Emplace(Rot, FVector(X, Y, Z) - Offset, Scale);
		}

		void PlaceUniformCentered(const FVector& TargetCenter, double UniformScale, double YawDeg = 0.0)
		{
			if (!Mesh || UniformScale <= 0.0) return;
			const FVector Scale(UniformScale, UniformScale, UniformScale);
			const FQuat Rot = FRotator(0.0, YawDeg, 0.0).Quaternion();
			const FVector Offset = Rot.RotateVector(Pivot * Scale);
			Pieces.Emplace(Rot, TargetCenter - Offset, Scale);
		}

		void Finish()
		{
			if (!Mesh || Pieces.IsEmpty()) return;
			Mesh->AddInstances(Pieces, false, false, false);
			Mesh->RegisterComponent();
		}
	};

	static void TuneAuthoredStoneMaterials(UWorld& World)
	{
		UMaterialInterface* AshlarWall = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_AshlarWall.MI_Stone_AshlarWall"));
		UMaterialInterface* FloorSlab = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_FloorSlab.MI_Stone_FloorSlab"));
		UMaterialInterface* LimestoneTrim = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_LimestoneTrim.MI_Stone_LimestoneTrim"));
		UMaterialInterface* StairTread = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_StairTread.MI_Stone_StairTread"));

		auto MakeMID = [&](UMaterialInterface* Parent, FLinearColor Tint, float UVScale) -> UMaterialInstanceDynamic*
		{
			if (!Parent) return nullptr;
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, &World);
			MID->SetVectorParameterValue(TEXT("Tint"), Tint);
			MID->SetScalarParameterValue(TEXT("UVScale"), UVScale);
			return MID;
		};

		UMaterialInterface* MatteStone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone"));

		// Foreground play lane keeps crisp warm cut stone; stretched slabs switch cleanly to world-aligned stone (zero brown UV streaks!).
		UMaterialInstanceDynamic* ForegroundFloorMID = MakeMID(FloorSlab, FLinearColor(0.95f, 0.91f, 0.84f), 1.6f);
		UMaterialInstanceDynamic* ForegroundWallMID = MakeMID(AshlarWall, FLinearColor(0.88f, 0.85f, 0.79f), 2.0f);
		UMaterialInstanceDynamic* ForegroundTrimMID = MakeMID(MatteStone ? MatteStone : FloorSlab, FLinearColor(0.90f, 0.86f, 0.78f), 2.0f);
		UMaterialInstanceDynamic* ForegroundStairMID = MakeMID(StairTread ? StairTread : FloorSlab, FLinearColor(0.95f, 0.91f, 0.83f), 1.5f);

		UMaterialInstanceDynamic* RearAshlarMID = MakeMID(AshlarWall, FLinearColor(0.62f, 0.66f, 0.72f), 2.1f);
		UMaterialInstanceDynamic* RearTrimMID = MakeMID(MatteStone ? MatteStone : FloorSlab, FLinearColor(0.76f, 0.77f, 0.80f), 2.2f);
		UMaterialInstanceDynamic* RearFloorMID = MakeMID(FloorSlab, FLinearColor(0.74f, 0.75f, 0.78f), 1.9f);

		for (UMaterialInstanceDynamic* TriMID : { ForegroundTrimMID, RearTrimMID })
		{
			if (TriMID && MatteStone)
			{
				TriMID->SetScalarParameterValue(TEXT("WorldTileSize"), 210.0f);
				TriMID->SetScalarParameterValue(TEXT("GrainStrength"), 0.32f);
				TriMID->SetScalarParameterValue(TEXT("RoughnessVal"), 0.88f);
			}
		}

		auto ApplyBalancedStone = [&](UStaticMeshComponent* Comp, bool bIsRearDecor)
		{
			if (!Comp || !Comp->GetStaticMesh()) return;
			const FVector Ext = Comp->Bounds.BoxExtent;
			const bool bStretchedMesh = (Ext.X / FMath::Max(1.0, Ext.Z) > 3.2) || (Ext.Z / FMath::Max(1.0, Ext.X) > 3.2);
			const int32 NumMats = Comp->GetNumMaterials();
			for (int32 Slot = 0; Slot < NumMats; ++Slot)
			{
				const UMaterialInterface* Existing = Comp->GetMaterial(Slot);
				if (!Existing) continue;
				const FString MatName = Existing->GetName();
				if (MatName.Contains(TEXT("FloorSlab")))
				{
					Comp->SetMaterial(Slot, bStretchedMesh ? (bIsRearDecor ? RearTrimMID : ForegroundTrimMID) : (bIsRearDecor ? RearFloorMID : ForegroundFloorMID));
				}
				else if (MatName.Contains(TEXT("StairTread")))
				{
					Comp->SetMaterial(Slot, ForegroundStairMID);
				}
				else if (MatName.Contains(TEXT("LimestoneTrim")))
				{
					Comp->SetMaterial(Slot, bIsRearDecor ? RearTrimMID : ForegroundTrimMID);
				}
				else if (MatName.Contains(TEXT("AshlarWall")))
				{
					Comp->SetMaterial(Slot, bStretchedMesh ? (bIsRearDecor ? RearTrimMID : ForegroundTrimMID) : (bIsRearDecor ? RearAshlarMID : ForegroundWallMID));
				}
			}
		};

		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			UStaticMeshComponent* Comp = It->GetStaticMeshComponent();
			if (!Comp) continue;
			const bool bIsRearDecor = (Comp->GetCollisionEnabled() == ECollisionEnabled::NoCollision) && (Comp->Bounds.Origin.Y <= -120.0);
			ApplyBalancedStone(Comp, bIsRearDecor);
		}
		for (TActorIterator<AWallStairwellActor> It(&World); It; ++It)
		{
			TArray<UStaticMeshComponent*> Meshes;
			It->GetComponents<UStaticMeshComponent>(Meshes);
			for (UStaticMeshComponent* Comp : Meshes)
			{
				ApplyBalancedStone(Comp, true);
			}
		}
	}

	static void LightRoom(UWorld& World, int32 Index, const FChapterLight& C, FVector Exit)
	{
		const FLinearColor Sunlight = FMath::Lerp(FLinearColor(0.99f, 0.96f, 0.90f), FLinearColor(1.0f, 0.87f, 0.68f), C.Warmth);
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
			Sky->SetLightColor(C.SkyColor);
			Sky->SetIntensity(C.Sky);
			Sky->RecaptureSky();
		}
		for (TActorIterator<APointLight> It(&World); It; ++It)
		{
			auto* Fill = It->FindComponentByClass<UPointLightComponent>();
			if (!Fill) continue;
			Fill->SetMobility(EComponentMobility::Movable);
			const bool bExitSide = FMath::Abs(It->GetActorLocation().X - Exit.X) < 1050.0;
			const bool bWarm = Index == 6 || Index == 7 || (bExitSide && Index != 3);
			Fill->SetLightColor(bWarm ? FLinearColor(1.0f, 0.87f, 0.68f) : FLinearColor(0.68f, 0.82f, 0.98f));
			Fill->SetIntensity(bExitSide ? 130.0f : 90.0f);
		}
		for (TActorIterator<ARoomCameraActor> It(&World); It; ++It)
		{
			auto& Settings = It->GetCameraComponent()->PostProcessSettings;
			Settings.bOverride_BloomIntensity = Settings.bOverride_MotionBlurAmount = true;
			Settings.bOverride_SceneFringeIntensity = Settings.bOverride_VignetteIntensity = true;
			Settings.BloomIntensity = 0.14f;
			Settings.MotionBlurAmount = Settings.SceneFringeIntensity = 0.0f;
			Settings.VignetteIntensity = 0.14f;
			Settings.bOverride_AutoExposureBias = true;
			Settings.AutoExposureBias = 0.04f;
		}
		if (auto* Fog = World.SpawnActor<AExponentialHeightFog>())
		{
			auto* Haze = Fog->GetComponent();
			Haze->SetMobility(EComponentMobility::Movable);
			Haze->SetFogDensity(C.Haze);
			Haze->SetFogHeightFalloff(0.08f);
			Haze->SetFogMaxOpacity(0.46f);
			Haze->SetStartDistance(980.0f);
			Haze->SetFogInscatteringColor(C.FogColor);
			Haze->SetVolumetricFog(false);
		}
	}

	static void PopulateExternalLicensedRuins(USceneComponent* Root, int32 Index, double Left, double Right)
	{
		const double Span = Right - Left;
		const double CenterX = (Left + Right) * 0.5;
		const double FloorBaseZ = -340.0;

		// Grounded stone sanctuary terrace below the external ruins so nothing floats in open sky
		FCourse SanctuaryTerrace(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab.SM_Arch_FloorSlab"), TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone"), FLinearColor(0.68f, 0.72f, 0.78f), 3.2f);
		if (SanctuaryTerrace.Ready())
		{
			SanctuaryTerrace.Place(CenterX, -2200.0, FloorBaseZ - 260.0, Span + 5200.0, 2800.0, 520.0);
			SanctuaryTerrace.Finish();
		}

		// Directly imported CC0 / CC-BY Poly Pizza ruins & temples behind open chamber bays (NoCollision, Y <= -1100).
		FCourse TempleProphecy(Root, TEXT("/Game/Art/Environment/BackgroundRuins/TempleOfProphecy/SM_Bg_TempleOfProphecy.SM_Bg_TempleOfProphecy"), nullptr, FLinearColor::White, 1.0f);
		FCourse GreekTemple(Root, TEXT("/Game/Art/Environment/BackgroundRuins/GreekTemple/SM_Bg_GreekTemple.SM_Bg_GreekTemple"), nullptr, FLinearColor::White, 1.0f);
		FCourse RuinsArch(Root, TEXT("/Game/Art/Environment/BackgroundRuins/RuinsArch/SM_Bg_RuinsArch.SM_Bg_RuinsArch"), nullptr, FLinearColor::White, 1.0f);

		FCourse ModArchRound(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Arch_Round_RoundColumn.Arch_Round_RoundColumn"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModArchGothic(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Arch_Gothic_RoundColumn.Arch_Gothic_RoundColumn"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModArchBroken(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_ArchRound_Overgrown_Broken.Wall_ArchRound_Overgrown_Broken"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModColumnTall(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Column_Round.Column_Round"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModWallBroken(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_Broken.Wall_Broken"), nullptr, FLinearColor::White, 1.0f);

		// Mid-distance ruined colonnade & overgrown arches visible beyond the chamber arches (Y = -1150..-1550)
		const int32 RuinCount = FMath::Max(4, FMath::RoundToInt(Span / 620.0));
		for (int32 i = 0; i <= RuinCount; ++i)
		{
			const double Alpha = (RuinCount > 0) ? (double)i / (double)RuinCount : 0.5;
			const double X = Left - 520.0 + Alpha * (Span + 1040.0);
			const double DepthY = -1240.0 - ((i + Index) % 3) * 190.0;
			const double ArchZ = FloorBaseZ + 280.0 + ((i * 2 + Index) % 3) * 45.0;

			if ((i + Index) % 3 == 0 && RuinsArch.Ready())
			{
				RuinsArch.PlaceUniformCentered(FVector(X, DepthY, ArchZ + 40.0), 1.75, ((i % 2) == 0 ? 0.0 : 180.0));
			}
			else if ((i + Index) % 3 == 1 && ModArchBroken.Ready())
			{
				ModArchBroken.PlaceUniformCentered(FVector(X, DepthY - 60.0, ArchZ + 30.0), 1.65, 0.0);
			}
			else if (ModArchRound.Ready())
			{
				ModArchRound.PlaceUniformCentered(FVector(X, DepthY, ArchZ + 30.0), 1.68, 0.0);
			}

			if (ModColumnTall.Ready() && (i % 2 == 0))
			{
				ModColumnTall.PlaceUniformCentered(FVector(X + 185.0, DepthY + 120.0, ArchZ + 70.0), 1.75, (double)(i * 35));
			}
			if (ModWallBroken.Ready())
			{
				ModWallBroken.PlaceUniformCentered(FVector(X - 110.0, DepthY - 40.0, FloorBaseZ + 180.0), 2.15, 0.0);
			}
		}

		// Distant monolithic ruined temples framing the outer sanctuary horizon (Y = -2250..-3000)
		if (Index >= 1)
		{
			const int32 HeroCount = (Span > 2600.0) ? 4 : 2;
			for (int32 h = 0; h < HeroCount; ++h)
			{
				const double OffsetFrac = (double)(h + 0.5) / (double)HeroCount;
				const double HeroX = (Left - 400.0) + OffsetFrac * (Span + 800.0);
				const double HeroY = -2350.0 - ((h + Index) % 2) * 450.0;
				const double HeroZ = FloorBaseZ + ((Index >= 6) ? 620.0 : 520.0);
				const double Yaw = (h % 2 == 0) ? -10.0 : 12.0;

				if ((h + Index) % 2 == 0 && TempleProphecy.Ready())
				{
					TempleProphecy.PlaceUniformCentered(FVector(HeroX, HeroY, HeroZ), 6.2, Yaw);
				}
				else if (GreekTemple.Ready())
				{
					GreekTemple.PlaceUniformCentered(FVector(HeroX, HeroY, HeroZ - 40.0), 22.0, Yaw);
				}
				else if (ModArchGothic.Ready())
				{
					ModArchGothic.PlaceUniformCentered(FVector(HeroX, HeroY, HeroZ), 2.8, Yaw);
				}
			}
		}

		TempleProphecy.Finish();
		GreekTemple.Finish();
		RuinsArch.Finish();
		ModArchRound.Finish();
		ModArchGothic.Finish();
		ModArchBroken.Finish();
		ModColumnTall.Finish();
		ModWallBroken.Finish();
	}

	void DressChamber(UWorld& World)
	{
		if (!IsCampaign(&World) || !FApp::CanEverRender()) return;
		const int32 Index = FMath::Clamp(UGameplayStatics::GetCurrentLevelName(&World, true)[8] - '0', 0, 7);
		const auto& C = Chapters[Index];
		FVector Exit = FVector::ZeroVector;
		for (TActorIterator<ARoomExitActor> It(&World); It; ++It) { Exit = It->GetActorLocation(); break; }

		// Preserve all authored stone masonry materials & interior assets; gently refine value hierarchy.
		TuneAuthoredStoneMaterials(World);

		double Left = 0.0, Right = 0.0;
		bool bHasSpan = false;
		TArray<UStaticMeshComponent*> SolidBackScreens;
		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			auto* Part = It->GetStaticMeshComponent();
			if (!Part || !Part->GetStaticMesh()) continue;
			const FVector P = Part->Bounds.Origin, E = Part->Bounds.BoxExtent;
			if (FMath::Abs(P.Y + 300.0) < 120.0 && E.X > 600.0)
			{
				Left = bHasSpan ? FMath::Min(Left, P.X - E.X) : (P.X - E.X);
				Right = bHasSpan ? FMath::Max(Right, P.X + E.X) : (P.X + E.X);
				bHasSpan = true;
			}
			if (Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;

			// Only hide the flat spanning solid back-wall billboard so open bays reveal the external Poly Pizza ruins,
			// while KEEPING all interior pillars, arches, balustrades, and recessed alcoves visible!
			const FString MeshName = Part->GetStaticMesh()->GetName();
			if ((MeshName.Contains(TEXT("WallPanel")) || MeshName.Contains(TEXT("Cube")))
				&& P.Y <= -120.0 && E.X > 600.0 && E.Y <= 45.0 && E.Z > 150.0)
			{
				SolidBackScreens.Add(Part);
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

		const FLinearColor WarmStone(0.84f, 0.80f, 0.72f);
		const FLinearColor ShadedStone(0.60f, 0.64f, 0.70f);
		const FLinearColor CopingIvory(0.90f, 0.87f, 0.80f);

		FCourse Piers(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Pillar.SM_Arch_Pillar"), TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone"), WarmStone, 2.2f);
		FCourse Arches(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Archway.SM_Arch_Archway"), TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone"), CopingIvory, 2.2f);
		FCourse Ashlar(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_WallPanel.SM_Arch_WallPanel"), TEXT("/Game/Art/Materials/MI_Stone_AshlarWall.MI_Stone_AshlarWall"), ShadedStone, 2.3f);
		FCourse Coping(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab.SM_Arch_FloorSlab"), TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone"), CopingIvory, 2.0f);
		FCourse Portal(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Doorframe.SM_Arch_Doorframe"), TEXT("/Game/Art/Materials/MI_Stone_FloorSlab.MI_Stone_FloorSlab"), FLinearColor(0.98f, 0.88f, 0.68f), 1.4f);

		if (Piers.Ready() && Arches.Ready() && Ashlar.Ready() && Coping.Ready())
		{
			const int Bays = FMath::Max(2, FMath::RoundToInt((Right - Left) / C.BayWidth));
			const double W = (Right - Left) / Bays;
			const double H = C.Height;
			for (int I = 0; I <= Bays; ++I)
			{
				const double X = Left + I * W;
				const double PierBottom = -420.0;
				const double PierHeight = (H - PierBottom);
				Piers.Place(X, -620, PierBottom + PierHeight * 0.5, 82, 98, PierHeight);
				Coping.Place(X, -620, H - 24, 124, 128, 28);
				if (I == Bays) break;

				const double Mid = X + W * 0.5;
				const bool bOpenSky = (I > 0 && I < Bays - 1 && (I % C.OpenEvery == 0 || Index >= 2));
				if (bOpenSky)
				{
					Arches.Place(Mid, -640, H * 0.52, W - 36, 74, H * 0.92);
				}
				else
				{
					Ashlar.Place(Mid, -700, H * 0.5, W, 64, H);
				}
				Ashlar.Place(Mid, -710, -425, W, 96, 810);
				Coping.Place(Mid, -610, -24, W, 120, 28);
				if (Index != 7)
				{
					Coping.Place(Mid, -620, H, W, 118, 42);
				}
			}

			Portal.Place(Exit.X, -170, Exit.Z + 144, 210, 62, 288);
			Coping.Place(Exit.X, -166, Exit.Z + 288, 260, 82, 22);

			Piers.Finish();
			Arches.Finish();
			Ashlar.Finish();
			Coping.Finish();
			Portal.Finish();
		}

		// Populate real free licensed Poly Pizza ruins/temples behind the open chamber colonnades
		PopulateExternalLicensedRuins(Root, Index, Left, Right);

		// Only hide the flat opaque back-wall plane in chambers where open colonnades reveal the external ruins
		if (Index >= 1)
		{
			for (auto* Panel : SolidBackScreens)
			{
				Panel->SetHiddenInGame(true);
			}
		}

		UE_LOG(LogTemp, Display, TEXT("JamStone chamber %d: preserved interior craft, %d back-screens opened to external ruins"),
			Index, (Index >= 1 ? SolidBackScreens.Num() : 0));
	}
}
