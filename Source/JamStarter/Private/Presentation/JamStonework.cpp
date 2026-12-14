#include "Presentation/JamStonework.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace JamStone
{
	bool IsCampaign(const UObject* Context)
	{
		const FString Map = UGameplayStatics::GetCurrentLevelName(Context, true);
		return Map.Len() == 9 && Map.StartsWith(TEXT("L_Level0")) && Map[8] >= '0' && Map[8] <= '7';
	}

	bool UseCarvedStoneVisuals(const UObject* Context)
	{
		const FString Map = UGameplayStatics::GetCurrentLevelName(Context, true);
		return IsCampaign(Context) || Map == TEXT("L_ArchitecturePrototype") || Map == TEXT("L_LorePrologue");
	}

	static UMaterialInterface* Stone()
	{
		if (UMaterialInterface* Matte = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Stone_MatteLimestone.M_Stone_MatteLimestone")))
		{
			return Matte;
		}
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_FloorSlab.MI_Stone_FloorSlab"));
	}

	static UMaterialInstanceDynamic* Glaze(USceneComponent* Parent, FLinearColor Color, float Glow)
	{
		auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Core/Materials/M_PuzzleBlock_Base.M_PuzzleBlock_Base"));
		if (!Base) return nullptr;
		auto* Mat = UMaterialInstanceDynamic::Create(Base, Parent);
		Mat->SetVectorParameterValue(TEXT("Color"), Color);
		Mat->SetVectorParameterValue(TEXT("HighlightColor"), Color);
		Mat->SetScalarParameterValue(TEXT("HighlightStrength"), Glow);
		return Mat;
	}

	static UInstancedStaticMeshComponent* Layer(USceneComponent* Parent, UMaterialInterface* Mat)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube || !Mat) return nullptr;
		auto* Parts = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner(), NAME_None, RF_Transient);
		Parts->SetupAttachment(Parent);
		Parts->SetUsingAbsoluteScale(true);
		Parts->SetMobility(EComponentMobility::Movable);
		Parts->SetStaticMesh(Cube);
		Parts->SetMaterial(0, Mat);
		Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts->SetGenerateOverlapEvents(false);
		Parts->SetCanEverAffectNavigation(false);
		Parts->SetCastShadow(false);
		Parts->ComponentTags.Add(TEXT("JamStonework"));
		Parts->RegisterComponent();
		return Parts;
	}

	struct FCarving
	{
		TArray<FTransform> Parts;

		void Bar(double X, double Y, double Z, double Width, double Depth, double Height, double Pitch = 0)
		{
			Parts.Emplace(FRotator(Pitch, 0, 0), FVector(X, Y, Z), FVector(Width, Depth, Height) / 100.0);
		}

		void Line(double X0, double Z0, double X1, double Z1, double Y, double Width)
		{
			const double DX = X1 - X0, DZ = Z1 - Z0;
			Bar((X0 + X1) * .5, Y, (Z0 + Z1) * .5, FMath::Sqrt(DX*DX + DZ*DZ) + Width * .32,
				.72, Width, FMath::RadiansToDegrees(FMath::Atan2(DZ, DX)));
		}

		void Frame(double X, double Y, double Z, double W, double H, double T)
		{
			for (int Side : {-1, 1})
			{
				Bar(X, Y, Z + Side * (H - T) * .5, W, .63, T);
				Bar(X + Side * (W - T) * .5, Y, Z, T, .63, H - 2 * T);
			}
		}

		void Apply(UInstancedStaticMeshComponent* LayerMesh) const
		{
			if (LayerMesh && Parts.Num()) LayerMesh->AddInstances(Parts, false, false, false);
		}
	};

	static void Inscribe(FCarving& Glyph, EPuzzleGroup Group, double X, double Y, double Z, double RadiusScale, double StrokeScale = 1.0)
	{
		const double R = 17.5 * RadiusScale;
		const double S = 6.2 * RadiusScale * StrokeScale;
		if (Group == EPuzzleGroup::X)
		{
			Glyph.Line(X - R, Z - R, X + R, Z + R, Y, S);
			Glyph.Line(X - R, Z + R, X + R, Z - R, Y, S);
		}
		else if (Group == EPuzzleGroup::Triangle)
		{
			const double HalfW = R * 1.12;
			const double TopZ = Z + R * 0.96;
			const double BotZ = Z - R * 0.84;
			Glyph.Line(X - HalfW, BotZ, X, TopZ, Y, S);
			Glyph.Line(X + HalfW, BotZ, X, TopZ, Y, S);
			Glyph.Line(X - HalfW - S * 0.15, BotZ, X + HalfW + S * 0.15, BotZ, Y, S);
		}
		else
		{
			constexpr int Segs = 18;
			const double SegLen = (2.0 * UE_DOUBLE_PI * R / Segs) * 1.18;
			for (int I = 0; I < Segs; ++I)
			{
				const double A = I * (2.0 * UE_DOUBLE_PI / Segs);
				Glyph.Bar(X + R * FMath::Cos(A), Y, Z + R * FMath::Sin(A), SegLen, .72, S, 90.0 + FMath::RadiansToDegrees(A));
			}
		}
	}

	bool FArtifact::Build(UStaticMeshComponent* Body, FVector Size, EPuzzleGroup Group, bool bLockable)
	{
		if (!Body)
		{
			return false;
		}
		Dimensions = Size;
		USceneComponent* Anchor = Body->GetAttachParent() ? Body->GetAttachParent() : Body;

		// Sculpted weathered carved stone block kit (modular NX x NZ un-stretched tiling)
		UStaticMesh* CarvedMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/PuzzleBlocks/Meshes/SM_CarvedStoneBlock_100.SM_CarvedStoneBlock_100"));
		UMaterialInterface* CarvedMaster = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/PuzzleBlocks/M_CarvedPuzzleBlock_Master.M_CarvedPuzzleBlock_Master"));
		const TCHAR* RunePath = (Group == EPuzzleGroup::X)
			? TEXT("/Game/Art/PuzzleBlocks/Textures/T_CarvedRune_X.T_CarvedRune_X")
			: (Group == EPuzzleGroup::Triangle
				? TEXT("/Game/Art/PuzzleBlocks/Textures/T_CarvedRune_Triangle.T_CarvedRune_Triangle")
				: TEXT("/Game/Art/PuzzleBlocks/Textures/T_CarvedRune_Circle.T_CarvedRune_Circle"));
		UTexture2D* RuneTex = LoadObject<UTexture2D>(nullptr, RunePath);

		if (CarvedMesh && CarvedMaster && RuneTex)
		{
			UMaterialInstanceDynamic* CarvedMID = UMaterialInstanceDynamic::Create(CarvedMaster, Anchor);
			if (CarvedMID)
			{
				CarvedMID->SetTextureParameterValue(TEXT("RuneTex"), RuneTex);
				CarvedMaterial = CarvedMID;

				auto* Tiles = NewObject<UInstancedStaticMeshComponent>(Anchor->GetOwner(), NAME_None, RF_Transient);
				if (Tiles)
				{
					Tiles->SetupAttachment(Anchor);
					Tiles->SetUsingAbsoluteScale(true);
					Tiles->SetMobility(EComponentMobility::Movable);
					Tiles->SetStaticMesh(CarvedMesh);
					Tiles->SetMaterial(0, CarvedMID);
					Tiles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Tiles->SetGenerateOverlapEvents(false);
					Tiles->SetCanEverAffectNavigation(false);
					Tiles->SetCastShadow(true);
					Tiles->ComponentTags.Add(TEXT("JamStonework"));

					const int32 NX = FMath::Max(1, FMath::RoundToInt(Size.X / 100.0));
					const int32 NZ = FMath::Max(1, FMath::RoundToInt(Size.Z / 100.0));
					const double TileW = Size.X / NX;
					const double TileH = Size.Z / NZ;
					const FVector TileScale(TileW / 100.0, Size.Y / 100.0, TileH / 100.0);

					TArray<FTransform> TileTransforms;
					TileTransforms.Reserve(NX * NZ);
					for (int32 IX = 0; IX < NX; ++IX)
					{
						for (int32 IZ = 0; IZ < NZ; ++IZ)
						{
							const double LocalX = (IX - (NX - 1) * 0.5) * TileW;
							const double LocalZ = (IZ - (NZ - 1) * 0.5) * TileH;
							TileTransforms.Emplace(FQuat::Identity, FVector(LocalX, 0.0, LocalZ), TileScale);
						}
					}
					Tiles->AddInstances(TileTransforms, false, false, false);
					Tiles->RegisterComponent();
					CarvedTiles = Tiles;
					bUseCarvedTiles = true;

					// Hide raw box proxy so sculpted stone blocks render cleanly without z-fighting.
					Body->SetHiddenInGame(true, false);
					Body->SetVisibility(false, false);

					if (bLockable)
					{
						const double Y = Size.Y * 0.5;
						FCarving Gold;
						Gold.Frame(0, Y + 1.25, 0, Size.X - 2, Size.Z - 2, 5.5);
						for (int CornerX : {-1, 1})
						for (int CornerZ : {-1, 1})
						{
							Gold.Bar(CornerX * (Size.X * 0.5 - 10.0), Y + 1.45, CornerZ * (Size.Z * 0.5 - 10.0), 14.0, .85, 5.5);
						}
						Rim = Layer(Anchor, Glaze(Anchor, FLinearColor(1.0f, .70f, .12f), .78f));
						Gold.Apply(Rim.Get());
						if (Rim.IsValid())
						{
							Rim->SetVisibility(false);
						}
					}
					return true;
				}
			}
		}

		// Legacy geometric fallback if sculpted carved kit assets are unavailable
		const double Y = Size.Y * .5;
		const int N = FMath::Max(1, FMath::RoundToInt(Size.X / 100.0));
		FCarving Bezel, Insets, GlyphLight, Gold;
		const double W = Size.X / N;
		const double GlyphScale = FMath::Clamp(FMath::Min(W, Size.Z) / 100.0, 0.56, 1.05);

		for (int I = 0; I < N; ++I)
		{
			const double X = (I - (N - 1) * .5) * W;
			Bezel.Frame(X, Y + .15, 0, W - 4, Size.Z - 4, 2.8);
			Insets.Frame(X, Y + .32, 0, W - 12, Size.Z - 12, 1.4);

			const bool bPlaceGlyph = (N <= 2) || (I == 0) || (I == N - 1) || (I == N / 2);
			if (bPlaceGlyph)
			{
				const double CenterZ = bLockable ? 8.0 : 0.0;
				Inscribe(Insets, Group, X, Y + .65, CenterZ, GlyphScale, 1.42);
				Inscribe(GlyphLight, Group, X, Y + 1.15, CenterZ, GlyphScale, 1.0);
			}

			for (int Side : {-1, 1})
			{
				Bezel.Bar(X, Side * (Y - 7), Size.Z * .5 - .22, W - 6, 4, .65);
			}
		}

		Gold.Frame(0, Y + 1.25, 0, Size.X - 2, Size.Z - 2, 5.5);
		for (int CornerX : {-1, 1})
		for (int CornerZ : {-1, 1})
		{
			Gold.Bar(CornerX * (Size.X * 0.5 - 10.0), Y + 1.45, CornerZ * (Size.Z * 0.5 - 10.0), 14.0, .85, 5.5);
		}

		auto* Dark = Layer(Body, Glaze(Body, FLinearColor(.04f, .05f, .07f), .04f));
		auto* Light = Layer(Body, Glaze(Body, FLinearColor(0.98f, 0.96f, 0.90f), .45f));
		if (!Dark || !Light) return false;
		Insets.Apply(Dark);
		GlyphLight.Apply(Light);
		Bezel.Apply(Layer(Body, Stone()));
		ChannelMaterial = Glaze(Body, FLinearColor::Black, 0);
		Channels = Layer(Body, ChannelMaterial.Get());
		if (bLockable)
		{
			Rim = Layer(Body, Glaze(Body, FLinearColor(1.0f, .70f, .12f), .78f));
			Gold.Apply(Rim.Get());
			Rim->SetVisibility(false);
		}
		return true;
	}

	void FArtifact::SetVisible(bool bVisible)
	{
		if (CarvedTiles.IsValid())
		{
			CarvedTiles->SetVisibility(bVisible, true);
		}
		if (!bVisible && Rim.IsValid())
		{
			Rim->SetVisibility(false, true);
		}
	}

	void FArtifact::SetProperty(
		EPuzzleProperty Property,
		FLinearColor Tint,
		bool bLocked,
		FLinearColor PreviewHighlightColor,
		float PreviewHighlightStrength)
	{
		if (Rim.IsValid()) Rim->SetVisibility(bLocked);

		if (bUseCarvedTiles && CarvedMaterial.IsValid())
		{
			FLinearColor StoneColor(0.24f, 0.26f, 0.30f, 1.0f);
			FLinearColor GlowColor(0.14f, 0.16f, 0.19f, 1.0f);
			float GlowStrength = 0.0f;

			switch (Property)
			{
			case EPuzzleProperty::Blue:
				StoneColor = FLinearColor(0.13f, 0.36f, 0.72f, 1.0f);
				GlowColor = FLinearColor(0.80f, 0.96f, 1.00f, 1.0f);
				GlowStrength = 4.6f;
				break;
			case EPuzzleProperty::Red:
				StoneColor = FLinearColor(0.64f, 0.14f, 0.14f, 1.0f);
				GlowColor = FLinearColor(1.00f, 0.56f, 0.42f, 1.0f);
				GlowStrength = 4.6f;
				break;
			case EPuzzleProperty::Green:
				StoneColor = FLinearColor(0.11f, 0.48f, 0.24f, 1.0f);
				GlowColor = FLinearColor(0.76f, 1.00f, 0.82f, 1.0f);
				GlowStrength = 4.4f;
				break;
			case EPuzzleProperty::Neutral:
			default:
				break;
			}

			CarvedMaterial->SetVectorParameterValue(TEXT("Color"), StoneColor);
			CarvedMaterial->SetVectorParameterValue(TEXT("GlowColor"), GlowColor);
			CarvedMaterial->SetScalarParameterValue(TEXT("GlowStrength"), GlowStrength);
			CarvedMaterial->SetVectorParameterValue(TEXT("HighlightColor"), PreviewHighlightColor);
			CarvedMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), PreviewHighlightStrength);
			LastProperty = Property;
			return;
		}

		if (LastProperty.IsSet() && LastProperty.GetValue() == Property) return;
		if (!Channels.IsValid() || !ChannelMaterial.IsValid()) return;
		LastProperty = Property;
		Channels->ClearInstances();
		const bool bDormant = Property == EPuzzleProperty::Neutral;
		ChannelMaterial->SetVectorParameterValue(TEXT("Color"), bDormant ? FLinearColor(.20f, .22f, .24f) : Tint);
		ChannelMaterial->SetVectorParameterValue(TEXT("HighlightColor"), Tint);
		ChannelMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), bDormant ? 0.f : .72f);

		FCarving Pattern;
		const double Y = Dimensions.Y * .5 + .85;
		const int N = FMath::Max(1, FMath::RoundToInt(Dimensions.X / 100.0));
		const int Rows = FMath::Max(1, FMath::RoundToInt(Dimensions.Z / 100.0));
		const double HalfZ = Dimensions.Z * 0.5;
		for (int I = 0; I < N; ++I)
		for (int R = 0; R < Rows; ++R)
		for (int Side : {-1, 1})
		{
			const double X = (I - (N - 1) * .5) * Dimensions.X / N;
			const double Z = (R - (Rows - 1) * .5) * Dimensions.Z / Rows;
			const double S = Side;
			const double ClampZ = FMath::Min(HalfZ - 8.0, 36.0);
			if (Property == EPuzzleProperty::Red)
			{
				// Distinct fracture/dissolution cracks in corners
				Pattern.Line(X + S * 39, Z + S * (ClampZ - 2), X + S * 26, Z + S * (ClampZ - 14), Y, 3.0);
				Pattern.Line(X + S * 26, Z + S * (ClampZ - 14), X + S * 36, Z + S * (ClampZ - 20), Y, 2.5);
			}
			else if (Property == EPuzzleProperty::Blue)
			{
				// Reinforced top/bottom stability keystone rails
				Pattern.Bar(X, Y, Z + S * ClampZ, 72, .65, 4.5);
				for (int Edge : {-1, 1}) Pattern.Bar(X + Edge * 34, Y, Z + S * (ClampZ - 6.0), 4.5, .65, 11);
			}
			else if (Property == EPuzzleProperty::Green)
			{
				// Clear directional << >> horizontal mobility chevrons along left/right edges
				for (int Edge : {-1, 1})
				{
					Pattern.Line(X + S * 30, Z + Edge * 14, X + S * 41, Z, Y, 3.4);
				}
			}
			else
			{
				Pattern.Bar(X + S * 36, Y, Z, 8, .55, 2.2);
			}
		}
		Pattern.Apply(Channels.Get());
	}

	void DressGate(USceneComponent* Leaf, FVector Size)
	{
		FCarving Frame, Joints;
		const double Y = Size.Y * .5;
		Frame.Frame(0, Y + .3, 0, Size.X - 1, Size.Z - 1, 4.2);
		Joints.Frame(0, Y + .59, 0, Size.X - 10, Size.Z - 11, 1.8);
		for (int I : {-2, -1, 0, 1, 2})
		{
			const double Z = Size.Z * I * .18;
			Frame.Bar(0, Y + .56, Z, Size.X - 8, 1, 4.5);
			Joints.Bar(0, Y + 1.25, Z, 7, .75, 7, 45);
		}
		Frame.Apply(Layer(Leaf, Stone()));
		Joints.Apply(Layer(Leaf, Glaze(Leaf, FLinearColor(.12f, .14f, .16f), .12f)));
	}

	void DressPlate(USceneComponent* Root, FVector Size, EPressurePlateMode Mode)
	{
		FCarving Rails, Indicator;
		for (int Sign : {-1, 1})
		{
			Rails.Bar(Sign * (Size.X * .5 - 3), 0, -0.5, 10, Size.Y + 4, 5.5);
			Rails.Bar(0, Sign * (Size.Y * .5 - 2.5), -0.5, Size.X - 12, 8, 5.5);
			// Glowing perimeter rim bars & end beacons so plates stand out clearly on every stone floor
			Indicator.Bar(Sign * (Size.X * .5 + 1.5), 0, 2.2, 7.0, Size.Y + 6.0, 2.6);
			Indicator.Bar(0, Sign * (Size.Y * .5 + 1.5), 2.2, Size.X + 4.0, 5.0, 2.6);
			const int Count = Mode == EPressurePlateMode::Hold ? 1 : (Mode == EPressurePlateMode::Latch ? 2 : 3);
			for (int I = 0; I < Count; ++I)
			{
				Indicator.Bar(Sign * (Size.X * .5 - 7), (I - (Count - 1) * .5) * 14, 2.8, 9.0, 6.5, 1.4);
			}
		}
		const FLinearColor ModeAccent = (Mode == EPressurePlateMode::Hold)
			? FLinearColor(0.24f, 0.80f, 1.00f)
			: (Mode == EPressurePlateMode::Latch ? FLinearColor(0.26f, 0.96f, 0.60f) : FLinearColor(1.00f, 0.62f, 0.22f));
		Rails.Apply(Layer(Root, Stone()));
		Indicator.Apply(Layer(Root, Glaze(Root, ModeAccent, 1.35f)));
	}
}
