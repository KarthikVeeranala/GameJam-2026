#include "Presentation/JamStonework.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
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

	static UMaterialInterface* Stone()
	{
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Stone_LimestoneTrim.MI_Stone_LimestoneTrim"));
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
			Bar((X0 + X1) * .5, Y, (Z0 + Z1) * .5, FMath::Sqrt(DX*DX + DZ*DZ) + Width * .28,
				.48, Width, FMath::RadiansToDegrees(FMath::Atan2(DZ, DX)));
		}

		void Frame(double X, double Y, double Z, double W, double H, double T)
		{
			for (int Side : {-1, 1})
			{
				Bar(X, Y, Z + Side * (H-T)*.5, W, .63, T);
				Bar(X + Side * (W-T)*.5, Y, Z, T, .63, H - 2*T);
			}
		}

		void Apply(UInstancedStaticMeshComponent* LayerMesh) const
		{
			if (LayerMesh && Parts.Num()) LayerMesh->AddInstances(Parts, false, false, false);
		}
	};

	static void Inscribe(FCarving& Glyph, EPuzzleGroup Group, double X, double Y, double Z)
	{
		if (Group == EPuzzleGroup::X)
		{
			Glyph.Line(X-13, Z-13, X+13, Z+13, Y, 5.5);
			Glyph.Line(X-13, Z+13, X+13, Z-13, Y, 5.5);
		}
		else if (Group == EPuzzleGroup::Triangle)
		{
			Glyph.Line(X-16, Z-12, X, Z+16, Y, 4.7);
			Glyph.Line(X+16, Z-12, X, Z+16, Y, 4.7);
			Glyph.Line(X-17, Z-12, X+17, Z-12, Y, 4.7);
		}
		else
		{
			for (int I=0; I<20; ++I)
			{
				const double A = I * UE_DOUBLE_PI / 10.0;
				Glyph.Bar(X+14*FMath::Cos(A), Y, Z+14*FMath::Sin(A), 5.35, .5, 4.6, 90+18*I);
			}
		}
	}

	bool FArtifact::Build(UStaticMeshComponent* Body, FVector Size, EPuzzleGroup Group, bool bLockable)
	{
		Dimensions = Size;
		const double Y = Size.Y*.5;
		const int N = FMath::Max(1, FMath::RoundToInt(Size.X / 100.0));
		FCarving Bezel, Insets, Gold;
		const double W = Size.X / N;
		for (int I = 0; I < N; ++I)
		{
			const double X = (I - (N-1)*.5)*W;
			Bezel.Frame(X, Y+.13, 0, W-5, Size.Z-5, 3.2);
			Insets.Frame(X, Y+.35, 0, W-13, Size.Z-13, 1.65);
			// Each span has its own stone joint. Repeat the seal at intervals on bridges.
			if (N <= 2 || I == 0 || I == N-1 || I == N/2)
			{
				const double Z = bLockable ? 8.0 : 0.0;
				Insets.Bar(X, Y+.42, Z, 47, .72, 47, 45);
				Bezel.Bar(X, Y+.87, Z, 42, .46, 42, 45);
				Insets.Bar(X, Y+1.21, Z, 38, .42, 38, 45);
				// Group identity uses the block's proven TextRender signature layer.
			}
			else
			{
				Insets.Bar(X, Y+.46, 0, 12, .75, 12, 45);
				Bezel.Bar(X, Y+.96, 0, 6, .52, 6, 45);
			}
			for (int Side : {-1,1})
			{
				Bezel.Bar(X, Side*(Y-7), Size.Z*.5-.22, W-6, 4, .68);
				Gold.Bar(X+Side*(W*.5-9), Y+1.15, 0, 5, .8, 21);
			}
		}
		Gold.Frame(0, Y+1.05, 0, Size.X-3, Size.Z-3, 4);
		auto* Dark = Layer(Body, Glaze(Body, FLinearColor(.032f,.042f,.052f), .08f));
		auto* Light = Layer(Body, Glaze(Body, FLinearColor(1.f,.91f,.69f), .64f));
		if (!Dark || !Light) return false;
		Insets.Apply(Dark);
		Bezel.Apply(Layer(Body, Stone()));
		ChannelMaterial = Glaze(Body, FLinearColor::Black, 0);
		Channels = Layer(Body, ChannelMaterial.Get());
		if (bLockable)
		{
			Rim = Layer(Body, Glaze(Body, FLinearColor(1.f,.53f,.075f), .68f));
			Gold.Apply(Rim.Get());
		}
		return true;
	}

	void FArtifact::SetProperty(EPuzzleProperty Property, FLinearColor Tint, bool bLocked)
	{
		if (Rim.IsValid()) Rim->SetVisibility(bLocked);
		if (LastProperty.IsSet() && LastProperty.GetValue() == Property) return;
		if (!Channels.IsValid() || !ChannelMaterial.IsValid()) return;
		LastProperty = Property;
		Channels->ClearInstances();
		const bool bDormant = Property == EPuzzleProperty::Neutral;
		ChannelMaterial->SetVectorParameterValue(TEXT("Color"), bDormant ? FLinearColor(.12f,.12f,.13f) : Tint);
		ChannelMaterial->SetVectorParameterValue(TEXT("HighlightColor"), Tint);
		ChannelMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), bDormant ? 0.f : .85f);
		FCarving Pattern;
		const double Y = Dimensions.Y*.5+.8;
		const int N = FMath::Max(1, FMath::RoundToInt(Dimensions.X / 100.0));
		const int Rows = FMath::Max(1, FMath::RoundToInt(Dimensions.Z / 100.0));
		for (int I=0; I<N; ++I)
		for (int R=0; R<Rows; ++R)
		for (int Side : {-1,1})
		{
			const double X = (I - (N-1)*.5) * Dimensions.X/N;
			const double Z = (R - (Rows-1)*.5) * Dimensions.Z/Rows;
			const double S = Side;
			if (Property == EPuzzleProperty::Red)
			{
				Pattern.Line(X+S*41,Z+S*37,X+S*27,Z+S*22,Y,3.1);
				Pattern.Line(X+S*27,Z+S*22,X+S*37,Z+S*17,Y,2.7);
				Pattern.Line(X+S*37,Z+S*17,X+S*30,Z-S*4,Y,2.2);
				Pattern.Line(X+S*27,Z+S*22,X+S*9,Z+S*35,Y,1.7);
			}
			else if (Property == EPuzzleProperty::Blue)
			{
				Pattern.Bar(X,Y,Z+S*36,72,.6,4);
				for (int Edge : {-1,1}) Pattern.Bar(X+Edge*34,Y,Z+S*28,4,.6,14);
			}
			else if (Property == EPuzzleProperty::Green)
			{
				for (int Offset : {0,8})
				for (int Edge : {-1,1})
					Pattern.Line(X+S*(31-Offset),Z+Edge*18,X+S*(41-Offset),Z,Y,3.2);
			}
			else Pattern.Bar(X+S*34,Y,Z,12,.55,2);
		}
		Pattern.Apply(Channels.Get());
	}

	void DressGate(USceneComponent* Leaf, FVector Size)
	{
		FCarving Frame, Joints;
		const double Y = Size.Y*.5;
		Frame.Frame(0,Y+.3,0,Size.X-1,Size.Z-1,4);
		Joints.Frame(0,Y+.59,0,Size.X-10,Size.Z-11,1.6);
		for (int I : {-2,-1,0,1,2})
		{
			const double Z = Size.Z*I*.18;
			Frame.Bar(0,Y+.56,Z,Size.X-8,1,5);
			Joints.Bar(0,Y+1.3,Z,8,.75,8,45);
		}
		Frame.Apply(Layer(Leaf, Stone()));
		Joints.Apply(Layer(Leaf, Glaze(Leaf,FLinearColor(.065f,.055f,.045f),.1f)));
	}

	void DressPlate(USceneComponent* Root, FVector Size, EPressurePlateMode Mode)
	{
		FCarving Rails, Indicator;
		for (int Sign : {-1,1})
		{
			Rails.Bar(Sign*(Size.X*.5-4),0,-1,8,Size.Y,4);
			Rails.Bar(0,Sign*(Size.Y*.5-3),-1,Size.X-16,6,4);
			// Physical mode marks remain legible with zero saturation.
			const int Count = Mode == EPressurePlateMode::Hold ? 1 : (Mode == EPressurePlateMode::Latch ? 2 : 3);
			for (int I=0; I<Count; ++I)
				Indicator.Bar(Sign*(Size.X*.5-4), (I-(Count-1)*.5)*13, 1.2, 7, 5, .65);
		}
		Rails.Apply(Layer(Root,Stone()));
		Indicator.Apply(Layer(Root,Glaze(Root,FLinearColor(.14f,.12f,.08f),.06f)));
	}
}

