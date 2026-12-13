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

namespace JamStone
{
	struct FChapterLight
	{
		float Pitch, Yaw, Sun, Sky, Warmth, Haze;
		int32 BayWidth, Height, OpenEvery;
	};

	// Sun direction, contrast and the proportion of open bays follow the story beats.
	static constexpr FChapterLight Chapters[] = {
		{-42,-58, 4.0f,2.05f,.32f,.016f, 520,630,4},  // awakening
		{-30,-46, 4.8f,1.72f,.29f,.014f, 480,830,3},  // shaded passages
		{-54,-68, 4.3f,2.08f,.27f,.016f, 560,900,3},  // two levels of machinery
		{-37,-41, 4.9f,1.82f,.46f,.019f, 640,980,2},  // warm gallery over cool vaults
		{-24,-36, 5.1f,1.67f,.49f,.017f, 700,1120,2}, // long shadows
		{-57,-66, 4.6f,2.2f,.26f,.024f, 740,1420,2},  // atrium
		{-32,-59, 4.5f,1.94f,.52f,.017f, 530,930,3},  // workshop
		{-26,-54, 5.2f,2.05f,.63f,.021f, 920,1250,1}  // open terrace
	};

	// Batch by mesh and finish. Mesh bounds normalize imported pivots, never actor collision.
	class FCourse
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		FVector NativeSize, Pivot;
		TArray<FTransform> Pieces;
	public:
		FCourse(USceneComponent* Parent, const TCHAR* Name, const TCHAR* Finish, FLinearColor Tint, float Tiling)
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
			const FString Path = FString::Printf(TEXT("/Game/Art/Materials/MI_Stone_%s.MI_Stone_%s"), Finish, Finish);
			if (auto* Base = LoadObject<UMaterialInterface>(nullptr, *Path))
			{
				auto* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
				Material->SetVectorParameterValue(TEXT("Tint"), Tint);
				Material->SetScalarParameterValue(TEXT("UVScale"), Tiling);
				for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot) Mesh->SetMaterial(Slot, Material);
			}
		}

		bool Ready() const { return Mesh != nullptr; }

		void Place(double X, double Y, double Z, double W, double D, double H)
		{
			if (!Mesh || Y + D*.5 > -98.0 || W <= 0 || D <= 0 || H <= 0) return;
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

	static void LightRoom(UWorld& World, int32 Index, const FChapterLight& C, FVector Exit)
	{
		const FLinearColor Honey = FMath::Lerp(FLinearColor::White, FLinearColor(1.f,.65f,.32f), C.Warmth);
		for (TActorIterator<ADirectionalLight> It(&World); It; ++It)
		{
			auto* Sun = It->FindComponentByClass<UDirectionalLightComponent>();
			if (!Sun) continue;
			Sun->SetMobility(EComponentMobility::Movable);
			Sun->SetWorldRotation(FRotator(C.Pitch, C.Yaw, 0));
			Sun->SetIntensity(C.Sun);
			Sun->SetLightColor(Honey);
		}
		for (TActorIterator<ASkyLight> It(&World); It; ++It)
		{
			auto* Sky = It->GetLightComponent();
			if (!Sky) continue;
			Sky->SetMobility(EComponentMobility::Movable);
			Sky->SetLightColor(FLinearColor(.76f,.87f,1.f));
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
			Fill->SetLightColor(bWarm ? FLinearColor(1,.78f,.51f) : FLinearColor(.55f,.72f,1));
			Fill->SetIntensity(bExitSide ? 165 : 110);
		}
		for (TActorIterator<ARoomCameraActor> It(&World); It; ++It)
		{
			auto& Settings = It->GetCameraComponent()->PostProcessSettings;
			Settings.bOverride_BloomIntensity = Settings.bOverride_MotionBlurAmount = true;
			Settings.bOverride_SceneFringeIntensity = Settings.bOverride_VignetteIntensity = true;
			Settings.BloomIntensity = .18f;
			Settings.MotionBlurAmount = Settings.SceneFringeIntensity = 0;
			Settings.VignetteIntensity = .21f;
			Settings.bOverride_AutoExposureBias = true;
			Settings.AutoExposureBias = -.12f;
		}
		if (auto* Fog = World.SpawnActor<AExponentialHeightFog>())
		{
			auto* Haze = Fog->GetComponent();
			Haze->SetMobility(EComponentMobility::Movable);
			Haze->SetFogDensity(C.Haze);
			Haze->SetFogHeightFalloff(.11f);
			Haze->SetFogMaxOpacity(.38f);
			Haze->SetStartDistance(1710);
			Haze->SetFogInscatteringColor(FLinearColor(.51f,.67f,.79f));
			Haze->SetVolumetricFog(false);
		}
	}

	void DressChamber(UWorld& World)
	{
		if (!IsCampaign(&World) || !FApp::CanEverRender()) return;
		const int32 Index = UGameplayStatics::GetCurrentLevelName(&World,true)[8] - '0';
		const auto& C = Chapters[Index];
		FVector Exit = FVector::ZeroVector;
		for (TActorIterator<ARoomExitActor> It(&World); It; ++It) { Exit = It->GetActorLocation(); break; }

		// Only replace the builder's NoCollision rear screen and recessed back panels.
		// Keep pilasters, lintels, functional walls, stairwell routes and the play lane intact.
		double Left = 0, Right = 0;
		TArray<UStaticMeshComponent*> Backing;
		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			auto* Part = It->GetStaticMeshComponent();
			if (!Part || Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;
			const FVector P = Part->Bounds.Origin, E = Part->Bounds.BoxExtent;
			if (FMath::Abs(P.Y+300) < 1 && FMath::Abs(E.Y-20) < 1 && E.X > 800)
			{
				Left = P.X - E.X;
				Right = P.X + E.X;
				Backing.Add(Part);
			}
			else if (FMath::Abs(P.Y+290) < 1 && FMath::Abs(E.Y-15) < 1 && E.Z > 100)
				Backing.Add(Part);
		}

		auto* Host = World.SpawnActor<AActor>();
		if (!Host) return;
		Host->SetActorEnableCollision(false);
		auto* Root = NewObject<USceneComponent>(Host, NAME_None, RF_Transient);
		Host->SetRootComponent(Root);
		Root->RegisterComponent();
		LightRoom(World, Index, C, Exit);
		if (Right <= Left) return;

		const FLinearColor Ivory(.89f,.82f,.69f), Dust(.65f,.58f,.47f), Shade(.36f,.42f,.48f);
		FCourse Piers(Root,TEXT("Pillar"),TEXT("LimestoneTrim"),Dust,1.6f);
		FCourse Arches(Root,TEXT("Archway"),TEXT("LimestoneTrim"),Ivory,1.8f);
		FCourse Ashlar(Root,TEXT("WallPanel"),TEXT("AshlarWall"),Shade,2.2f);
		FCourse Coping(Root,TEXT("FloorSlab"),TEXT("FloorSlab"),Ivory,1.5f);
		FCourse Rails(Root,TEXT("Balustrade"),TEXT("LimestoneTrim"),Dust,1.15f);
		FCourse Horizon(Root,TEXT("Pillar"),TEXT("AshlarWall"),FLinearColor(.51f,.57f,.61f),3.1f);
		FCourse Trim(Root,TEXT("RecessFrame"),TEXT("LimestoneTrim"),Ivory,1.1f);
		FCourse Portal(Root,TEXT("Doorframe"),TEXT("LimestoneTrim"),FLinearColor(1,.84f,.54f),1);
		if (!Piers.Ready() || !Arches.Ready() || !Ashlar.Ready() || !Coping.Ready()) return;
		const int Bays = FMath::Max(3,FMath::RoundToInt((Right-Left)/C.BayWidth));
		const double W = (Right-Left)/Bays;
		const double H = C.Height;
		for (int I=0; I<=Bays; ++I)
		{
			const double X = Left + I*W;
			Piers.Place(X,-490,H*.5-235,84,104,H+470);
			Coping.Place(X,-490,H-37,132,138,32);
			Piers.Place(X,-550,-790,126,180,820);
			if (I == Bays) break;
			const double Mid = X + W*.5;
			const bool bWindow = (I + Index)%C.OpenEvery == 0 || (Index == 6 && FMath::Abs(Mid-Exit.X)<600);
			Arches.Place(Mid,-545,H*.5,W-22,86,H);
			if (!bWindow)
			{
				for (int J=0; J<3; ++J) Ashlar.Place(Mid,-700,H*(J+.5)/3,W,65,H/3);
				Trim.Place(Mid,-640,H*.58,W*.64,50,H*.53);
				for (int Mark=-1; Mark<=1; ++Mark)
					Coping.Place(Mid+Mark*34,-650,H*.55,11,44,Mark == 0 ? 145 : 87);
			}
			const double Deck = Index == 5 ? 625 : (Index == 0 ? 290 : 405);
			Coping.Place(Mid,-524,Deck,W,135,34);
			if ((I+Index)%3 != 1) Rails.Place(Mid,-485,Deck+64,W-65,38,96);
			Ashlar.Place(Mid,-710,-425,W,110,810);
			Coping.Place(Mid,-475,-43,W,145,32);
			if (Index != 7) Coping.Place(Mid,-492,H,W,132,50);
		}
		// A distant aqueduct opens into isolated, weathered towers toward the final terrace.
		for (int I=-8; I<=8; ++I)
		{
			const double X = (Left+Right)*.5 + I*785;
			const double Z = 280 + ((I+9)*7 + Index*5)%6 * 123;
			const double Y = -2650 - ((I+9)%3)*430;
			Horizon.Place(X,Y,Z-1040,330,410,2080);
			Coping.Place(X,Y,Z,390,460,77);
			if (I%3 != 0) Arches.Place(X+390,-2510,-234,835,160,1120);
			if (I%2 == 0) Horizon.Place(X+87,Y-134,Z+172,107,165,368);
		}
		Portal.Place(Exit.X,-176,Exit.Z+144,210,68,288);
		for (int Sign : {-1,1})
			Piers.Place(Exit.X+Sign*119,-159,Exit.Z+136,30,64,272);
		Coping.Place(Exit.X,-166,Exit.Z+288,277,88,24);

		Piers.Finish(); Arches.Finish(); Ashlar.Finish(); Coping.Finish();
		Rails.Finish(); Horizon.Finish(); Trim.Finish(); Portal.Finish();
		for (auto* Panel : Backing) Panel->SetHiddenInGame(true);
		UE_LOG(LogTemp, Display, TEXT("JamStone chamber %d: %d bays, %d decorative panels replaced"), Index,Bays,Backing.Num());
	}
}

