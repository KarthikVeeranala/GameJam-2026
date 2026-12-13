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
		FCourse(USceneComponent* Parent, const TCHAR* AssetPath, const TCHAR* MaterialPath, FLinearColor Tint, float TileSizeCm, bool bReplaceOnlyDarkStoneSlots = false)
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
			Mesh->bDisallowNanite = true;
			Mesh->ComponentTags.Add(TEXT("JamStonework"));

			if (MaterialPath && MaterialPath[0] != TEXT('\0'))
			{
				if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
				{
					auto* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
					Material->SetVectorParameterValue(TEXT("Tint"), Tint);
					Material->SetScalarParameterValue(TEXT("UVScale"), TileSizeCm / 120.0f);
					Material->SetScalarParameterValue(TEXT("WorldTileSize"), FMath::Max(90.0f, TileSizeCm));
					Material->SetScalarParameterValue(TEXT("RoughnessAdd"), 0.08f);
					for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
					{
						if (bReplaceOnlyDarkStoneSlots)
						{
							const UMaterialInterface* Existing = Mesh->GetMaterial(Slot);
							const FString ExistingName = Existing ? Existing->GetName() : FString();
							if (ExistingName.Contains(TEXT("Green")) || ExistingName.Contains(TEXT("Leaf")) || ExistingName.Contains(TEXT("Leaves"))
								|| ExistingName.Contains(TEXT("Bark")) || ExistingName.Contains(TEXT("Fire")) || ExistingName.Contains(TEXT("Gold")))
							{
								continue;
							}
						}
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

	static void TuneAuthoredStoneMaterials(UWorld& World, int32 ChapterIndex)
	{
		UMaterialInterface* WorldBricks = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks"));
		UMaterialInterface* WorldTiles = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles"));
		UMaterialInterface* WorldTravertine = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"));
		UMaterialInterface* AshlarWall = WorldBricks ? WorldBricks : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_AshlarWall.MI_Stone_AshlarWall"));
		UMaterialInterface* FloorSlab = WorldTiles ? WorldTiles : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_FloorSlab.MI_Stone_FloorSlab"));
		UMaterialInterface* LimestoneTrim = WorldTravertine ? WorldTravertine : FloorSlab;
		UMaterialInterface* StairTread = WorldTravertine ? WorldTravertine : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_StairTread.MI_Stone_StairTread"));

		auto MakeWorldMID = [&](UMaterialInterface* Parent, FLinearColor Tint, float WorldTileSizeCm, float RoughnessAdd) -> UMaterialInstanceDynamic*
		{
			if (!Parent) return nullptr;
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, &World);
			MID->SetVectorParameterValue(TEXT("Tint"), Tint);
			MID->SetScalarParameterValue(TEXT("WorldTileSize"), WorldTileSizeCm);
			MID->SetScalarParameterValue(TEXT("RoughnessAdd"), RoughnessAdd);
			MID->SetScalarParameterValue(TEXT("UVScale"), 1.6f);
			return MID;
		};

		// Gentle warm architectural palette shift per chapter (never flat white blocks!).
		const float WarmT = (ChapterIndex == 0 || ChapterIndex == 3 || ChapterIndex >= 6) ? 1.0f : 0.55f;
		const FLinearColor FloorTint = FMath::Lerp(FLinearColor(0.96f, 0.88f, 0.74f), FLinearColor(1.06f, 0.94f, 0.76f), WarmT);
		const FLinearColor WallTint = FMath::Lerp(FLinearColor(0.90f, 0.84f, 0.74f), FLinearColor(1.02f, 0.92f, 0.76f), WarmT);
		const FLinearColor TrimTint = FMath::Lerp(FLinearColor(1.02f, 0.92f, 0.74f), FLinearColor(1.12f, 0.98f, 0.76f), WarmT);
		const FLinearColor StairTint = FMath::Lerp(FLinearColor(0.96f, 0.86f, 0.70f), FLinearColor(1.06f, 0.92f, 0.72f), WarmT);

		UMaterialInstanceDynamic* ForegroundFloorMID = MakeWorldMID(LimestoneTrim, FloorTint, 170.0f, 0.06f);
		UMaterialInstanceDynamic* ForegroundWallMID = MakeWorldMID(AshlarWall, WallTint, 195.0f, 0.08f);
		UMaterialInstanceDynamic* ForegroundTrimMID = MakeWorldMID(LimestoneTrim, TrimTint, 165.0f, 0.06f);
		UMaterialInstanceDynamic* ForegroundStairMID = MakeWorldMID(StairTread, StairTint, 150.0f, 0.05f);

		UMaterialInstanceDynamic* RearAshlarMID = MakeWorldMID(AshlarWall, FLinearColor(0.76f, 0.72f, 0.65f), 210.0f, 0.10f);
		UMaterialInstanceDynamic* RearTrimMID = MakeWorldMID(FloorSlab, FLinearColor(0.88f, 0.82f, 0.72f), 185.0f, 0.08f);
		UMaterialInstanceDynamic* RearFloorMID = MakeWorldMID(AshlarWall, FLinearColor(0.82f, 0.76f, 0.67f), 205.0f, 0.08f);

		auto ApplyBalancedStone = [&](UStaticMeshComponent* Comp, bool bIsRearDecor)
		{
			if (!Comp || !Comp->GetStaticMesh()) return;
			const int32 NumMats = Comp->GetNumMaterials();
			for (int32 Slot = 0; Slot < NumMats; ++Slot)
			{
				const UMaterialInterface* Existing = Comp->GetMaterial(Slot);
				if (!Existing) continue;
				const FString MatName = Existing->GetName();
				if (MatName.Contains(TEXT("FloorSlab")) || MatName.Contains(TEXT("MatteLimestone")))
				{
					Comp->SetMaterial(Slot, bIsRearDecor ? RearFloorMID : ForegroundFloorMID);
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
					Comp->SetMaterial(Slot, bIsRearDecor ? RearAshlarMID : ForegroundWallMID);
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
			Fill->SetCastShadows(false);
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
			Haze->SetFogDensity(C.Haze * 0.72f);
			Haze->SetFogHeightFalloff(0.08f);
			Haze->SetFogMaxOpacity(0.28f);
			Haze->SetStartDistance(1950.0f);
			Haze->SetFogInscatteringColor(C.FogColor);
			Haze->SetVolumetricFog(false);
		}
	}

	static void SpawnSanctuaryVistaBackdrop(UWorld& World, USceneComponent* Root, int32 Index, double CenterX, double Span)
	{
		UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* VistaMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Bg_SanctuaryVista.M_Bg_SanctuaryVista"));
		if (!PlaneMesh || !VistaMat) return;

		auto* VistaComp = NewObject<UStaticMeshComponent>(Root->GetOwner(), NAME_None, RF_Transient);
		VistaComp->SetupAttachment(Root);
		VistaComp->SetStaticMesh(PlaneMesh);
		VistaComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		VistaComp->SetGenerateOverlapEvents(false);
		VistaComp->SetCanEverAffectNavigation(false);
		VistaComp->SetCastShadow(false);

		UMaterialInstanceDynamic* VistaMID = UMaterialInstanceDynamic::Create(VistaMat, VistaComp);
		const FLinearColor HorizonTint = (Index >= 6)
			? FLinearColor(1.00f, 0.92f, 0.78f, 1.0f)
			: FLinearColor(0.95f, 0.94f, 0.92f, 1.0f);
		VistaMID->SetVectorParameterValue(TEXT("Tint"), HorizonTint);
		VistaMID->SetScalarParameterValue(TEXT("Brightness"), 1.02f);
		VistaComp->SetMaterial(0, VistaMID);

		const double VistaWidth = FMath::Max(11800.0, Span + 8400.0);
		const double VistaHeight = VistaWidth * 0.5625; // preserve 16:9 aspect
		VistaComp->SetRelativeLocation(FVector(CenterX, -5600.0, 950.0));
		VistaComp->SetRelativeRotation(FRotator(0.0, 0.0, 90.0));
		VistaComp->SetRelativeScale3D(FVector(VistaWidth / 100.0, VistaHeight / 100.0, 1.0));
		VistaComp->RegisterComponent();
	}

	static void PopulateExternalLicensedRuins(UWorld& World, USceneComponent* Root, int32 Index, double Left, double Right)
	{
		const double Span = Right - Left;
		const double CenterX = (Left + Right) * 0.5;
		const double FloorBaseZ = -340.0;

		SpawnSanctuaryVistaBackdrop(World, Root, Index, CenterX, Span);

		// Textured cut-stone sanctuary garden terrace + stone parapet wall so outer courtyard ruins sit naturally in a sculpted temple court
		FCourse SanctuaryTerrace(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab.SM_Arch_FloorSlab"), TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles"), FLinearColor(0.76f, 0.73f, 0.66f), 260.0f);
		FCourse TerraceWall(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_WallPanel.SM_Arch_WallPanel"), TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks"), FLinearColor(0.66f, 0.65f, 0.60f), 250.0f);
		FCourse TerraceCoping(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Balustrade.SM_Arch_Balustrade"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.88f, 0.81f, 0.69f), 220.0f);
		if (SanctuaryTerrace.Ready())
		{
			SanctuaryTerrace.Place(CenterX, -2050.0, FloorBaseZ - 260.0, Span + 6400.0, 2900.0, 520.0);
			SanctuaryTerrace.Finish();
		}
		if (TerraceWall.Ready() && TerraceCoping.Ready())
		{
			const double RimStart = Left - 2100.0;
			const double RimEnd = Right + 2100.0;
			const int32 Segs = FMath::Max(6, FMath::RoundToInt((RimEnd - RimStart) / 680.0));
			const double SegW = (RimEnd - RimStart) / Segs;
			for (int32 s = 0; s < Segs; ++s)
			{
				const double SegX = RimStart + (s + 0.5) * SegW;
				TerraceWall.Place(SegX, -1580.0, FloorBaseZ - 40.0, SegW, 75.0, 120.0);
				TerraceCoping.Place(SegX, -1580.0, FloorBaseZ + 62.0, SegW, 60.0, 88.0);
			}
			TerraceWall.Finish();
			TerraceCoping.Finish();
		}

		// Warmly restyled Poly Pizza sandstone ruins + preserved foliage/trees/torches (NoCollision, Y <= -980)
		FCourse TempleProphecy(Root, TEXT("/Game/Art/Environment/BackgroundRuins/TempleOfProphecy/SM_Bg_TempleOfProphecy.SM_Bg_TempleOfProphecy"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.90f, 0.82f, 0.69f), 240.0f, true);
		FCourse GreekTemple(Root, TEXT("/Game/Art/Environment/BackgroundRuins/GreekTemple/SM_Bg_GreekTemple.SM_Bg_GreekTemple"), TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles"), FLinearColor(0.92f, 0.84f, 0.72f), 210.0f, true);
		FCourse RuinsArch(Root, TEXT("/Game/Art/Environment/BackgroundRuins/RuinsArch/SM_Bg_RuinsArch.SM_Bg_RuinsArch"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.86f, 0.77f, 0.65f), 220.0f, true);
		FCourse ModArchRound(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Arch_Round_RoundColumn.Arch_Round_RoundColumn"), TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles"), FLinearColor(0.88f, 0.80f, 0.67f), 210.0f, true);
		FCourse ModArchBroken(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_ArchRound_Overgrown_Broken.Wall_ArchRound_Overgrown_Broken"), TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks"), FLinearColor(0.85f, 0.79f, 0.68f), 210.0f, true);
		FCourse ModColumnTall(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Column_Round.Column_Round"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.94f, 0.85f, 0.72f), 190.0f, true);
		FCourse ModWallBroken(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_Broken.Wall_Broken"), TEXT("/Game/Art/Materials/MI_Ruin_Terracotta.MI_Ruin_Terracotta"), FLinearColor(0.84f, 0.66f, 0.54f), 220.0f, true);
		FCourse ModStatueFox(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Statue_Fox.Statue_Fox"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.95f, 0.88f, 0.74f), 160.0f, true);
		FCourse ModTree1(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Tree_1.Tree_1"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModBush(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Bush_Large.Bush_Large"), nullptr, FLinearColor::White, 1.0f);
		FCourse ModTorch(Root, TEXT("/Game/Art/Environment/BackgroundRuins/ModularRuins/Torch.Torch"), nullptr, FLinearColor::White, 1.0f);

		// Interior wall-mounted glowing torches & subtle warm sconces along back colonnade (adds depth, warmth & color!)
		const int32 TorchBays = FMath::Max(2, FMath::RoundToInt(Span / 920.0));
		for (int32 t = 0; t < TorchBays; ++t)
		{
			const double TX = Left + (t + 0.5) * (Span / TorchBays);
			const double TZ = 190.0 + ((t % 2) * 140.0);
			if (ModTorch.Ready())
			{
				ModTorch.PlaceUniformCentered(FVector(TX, -560.0, TZ), 1.35, 0.0);
			}
			if (auto* Sconce = World.SpawnActor<APointLight>(FVector(TX, -460.0, TZ + 40.0), FRotator::ZeroRotator))
			{
				Sconce->SetActorEnableCollision(false);
				if (UPointLightComponent* PL = Sconce->FindComponentByClass<UPointLightComponent>())
				{
					PL->SetMobility(EComponentMobility::Movable);
					PL->SetCastShadows(false);
					PL->SetLightColor(FLinearColor(1.0f, 0.74f, 0.38f));
					PL->SetIntensity(360.0f);
					PL->SetAttenuationRadius(680.0f);
				}
			}
		}

		// Left & Right flanking sanctuary garden wings only (do NOT place 3D ruins directly behind chamber design [Left-180..Right+180]).
		const double SpanExtLeft = Left - 980.0;
		const double SpanExtRight = Right + 980.0;
		const int32 CourtyardCount = FMath::Max(6, FMath::RoundToInt((SpanExtRight - SpanExtLeft) / 620.0));
		for (int32 i = 0; i <= CourtyardCount; ++i)
		{
			const double Alpha = (double)i / (double)CourtyardCount;
			const double X = SpanExtLeft + Alpha * (SpanExtRight - SpanExtLeft);
			if (X >= Left - 180.0 && X <= Right + 180.0)
			{
				continue;
			}
			const double DepthY = -1260.0 - ((i + Index) % 3) * 160.0;
			const double ArchZ = FloorBaseZ + 220.0 + ((i + Index) % 2) * 40.0;

			if ((i + Index) % 3 == 0 && RuinsArch.Ready())
			{
				RuinsArch.PlaceUniformCentered(FVector(X, DepthY, ArchZ + 60.0), 1.55, (i % 2 == 0) ? 0.0 : 180.0);
			}
			else if ((i + Index) % 3 == 1 && ModArchBroken.Ready())
			{
				ModArchBroken.PlaceUniformCentered(FVector(X, DepthY - 40.0, ArchZ + 35.0), 1.48, 0.0);
			}
			else if (ModArchRound.Ready())
			{
				ModArchRound.PlaceUniformCentered(FVector(X, DepthY, ArchZ + 25.0), 1.50, 0.0);
			}

			if (ModColumnTall.Ready() && (i % 2 == 0))
			{
				ModColumnTall.PlaceUniformCentered(FVector(X + 190.0, DepthY + 110.0, FloorBaseZ + 240.0), 1.60, (double)(i * 30));
			}
			if (ModWallBroken.Ready() && (i % 2 == 1))
			{
				ModWallBroken.PlaceUniformCentered(FVector(X - 130.0, DepthY - 30.0, FloorBaseZ + 120.0), 1.85, 0.0);
			}
			if (ModTree1.Ready() && (i % 2 == 0))
			{
				ModTree1.PlaceUniformCentered(FVector(X - 160.0, DepthY + 180.0, FloorBaseZ + 170.0), 1.35 + (i % 3) * 0.12, (double)(i * 45));
			}
			if (ModBush.Ready())
			{
				ModBush.PlaceUniformCentered(FVector(X + 110.0, DepthY + 150.0, FloorBaseZ + 65.0), 1.20, (double)(i * 25));
			}
		}

		// Sentinel fox statues & terracotta wing colonnades on outer sanctuary edges
		if (ModStatueFox.Ready())
		{
			ModStatueFox.PlaceUniformCentered(FVector(Left - 380.0, -1080.0, FloorBaseZ + 220.0), 1.05, 18.0);
			ModStatueFox.PlaceUniformCentered(FVector(Right + 380.0, -1080.0, FloorBaseZ + 220.0), 1.05, -18.0);
		}

		// Flanking elevated distant temples (strictly outside chamber X span so chamber backdrop stays clean)
		const int32 HeroCount = 4;
		for (int32 h = 0; h < HeroCount; ++h)
		{
			const bool bLeftWing = (h < 2);
			const double HeroX = bLeftWing
				? (Left - 520.0 - (h % 2) * 620.0)
				: (Right + 520.0 + (h % 2) * 620.0);
			const double HeroY = -2450.0 - ((h + Index) % 2) * 380.0;
			const double HeroZ = FloorBaseZ + ((Index >= 6) ? 540.0 : 420.0);
			const double Yaw = (h % 2 == 0) ? -12.0 : 14.0;

			if ((h + Index) % 2 == 0 && TempleProphecy.Ready())
			{
				TempleProphecy.PlaceUniformCentered(FVector(HeroX, HeroY, HeroZ), 5.4, Yaw);
			}
			else if (GreekTemple.Ready())
			{
				GreekTemple.PlaceUniformCentered(FVector(HeroX, HeroY, HeroZ - 30.0), 20.0, Yaw);
			}
		}

		TempleProphecy.Finish();
		GreekTemple.Finish();
		RuinsArch.Finish();
		ModArchRound.Finish();
		ModArchBroken.Finish();
		ModColumnTall.Finish();
		ModWallBroken.Finish();
		ModStatueFox.Finish();
		ModTree1.Finish();
		ModBush.Finish();
		ModTorch.Finish();
	}

	void DressChamber(UWorld& World)
	{
		if (!IsCampaign(&World) || !FApp::CanEverRender()) return;
		const int32 Index = FMath::Clamp(UGameplayStatics::GetCurrentLevelName(&World, true)[8] - '0', 0, 7);
		const auto& C = Chapters[Index];
		FVector Exit = FVector::ZeroVector;
		for (TActorIterator<ARoomExitActor> It(&World); It; ++It) { Exit = It->GetActorLocation(); break; }

		// Preserve all authored stone masonry materials & interior assets; apply crisp world-projected stonework.
		TuneAuthoredStoneMaterials(World, Index);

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

			// Hide wide flat back-wall backdrop billboards so sculpted arches & external sanctuary courtyard shine through cleanly.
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

		const FLinearColor WarmStone(0.92f, 0.84f, 0.70f);
		const FLinearColor ShadedStone(0.66f, 0.65f, 0.62f);
		const FLinearColor CopingIvory(0.94f, 0.87f, 0.74f);

		FCourse Piers(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Pillar.SM_Arch_Pillar"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), WarmStone, 210.0f);
		FCourse Arches(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Archway.SM_Arch_Archway"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), CopingIvory, 200.0f);
		FCourse Ashlar(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_WallPanel.SM_Arch_WallPanel"), TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks"), ShadedStone, 250.0f);
		FCourse Coping(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab.SM_Arch_FloorSlab"), TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles"), CopingIvory, 200.0f);
		FCourse Portal(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_Doorframe.SM_Arch_Doorframe"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(0.98f, 0.86f, 0.62f), 170.0f);
		FCourse FrameGoldRim(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab.SM_Arch_FloorSlab"), TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine"), FLinearColor(1.24f, 0.94f, 0.44f), 160.0f);
		FCourse FrameOuterPier(Root, TEXT("/Game/Art/Environment/Meshes/SM_Arch_WallPanel.SM_Arch_WallPanel"), TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks"), FLinearColor(0.42f, 0.39f, 0.36f), 200.0f);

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
				const bool bBlindArchBay = (I > 0 && I < Bays - 1 && (I % C.OpenEvery == 0 || Index >= 2)) || (Index <= 1 && I == Bays / 2);
				// Always keep calm carved masonry behind the chamber so background assets never clutter puzzle design
				Ashlar.Place(Mid, -700, H * 0.5, W, 64, H + 60.0);
				if (bBlindArchBay)
				{
					Arches.Place(Mid, -640, H * 0.52, W - 36, 74, H * 0.92);
				}
				Ashlar.Place(Mid, -710, -400, W, 96, 860);
				Coping.Place(Mid, -610, -24, W, 120, 28);
				if (Index != 7)
				{
					Coping.Place(Mid, -620, H, W, 118, 42);
				}
			}

			// Sculpted architectural proscenium frame separating each chamber crisply from the outer background
			const double FrameBottomZ = -560.0;
			const double FrameTopZ = H + 56.0;
			const double FrameHeight = FrameTopZ - FrameBottomZ;
			const double FrameCenterZ = (FrameBottomZ + FrameTopZ) * 0.5;
			const double FrameCenterX = (Left + Right) * 0.5;
			const double FrameWidth = (Right - Left) + 196.0;

			if (FrameOuterPier.Ready())
			{
				FrameOuterPier.Place(Left - 54.0, -255.0, FrameCenterZ, 96.0, 200.0, FrameHeight);
				FrameOuterPier.Place(Right + 54.0, -255.0, FrameCenterZ, 96.0, 200.0, FrameHeight);
				FrameOuterPier.Place(FrameCenterX, -255.0, FrameTopZ + 22.0, FrameWidth, 210.0, 68.0);
				FrameOuterPier.Finish();
			}
			if (FrameGoldRim.Ready())
			{
				FrameGoldRim.Place(Left - 12.0, -172.0, FrameCenterZ, 24.0, 36.0, FrameHeight - 16.0);
				FrameGoldRim.Place(Right + 12.0, -172.0, FrameCenterZ, 24.0, 36.0, FrameHeight - 16.0);
				FrameGoldRim.Place(FrameCenterX, -172.0, FrameTopZ - 6.0, FrameWidth - 140.0, 40.0, 24.0);
				FrameGoldRim.Finish();
			}

			Portal.Place(Exit.X, -170, Exit.Z + 144, 210, 62, 288);
			Coping.Place(Exit.X, -166, Exit.Z + 288, 260, 82, 22);

			Piers.Finish();
			Arches.Finish();
			Ashlar.Finish();
			Coping.Finish();
			Portal.Finish();
		}

		// Populate flanking Poly Pizza ruins & painted SanctuaryVista around the outside of the chamber borders
		PopulateExternalLicensedRuins(World, Root, Index, Left, Right);

		UE_LOG(LogTemp, Display, TEXT("JamStone chamber %d: proscenium border framed, rear clutter removed (%d internal back-screens preserved)"),
			Index, SolidBackScreens.Num());
	}
}
