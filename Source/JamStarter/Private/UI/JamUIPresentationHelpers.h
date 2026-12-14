#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamPuzzleTypes.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Slate/SlateBrushAsset.h"
#include "Sound/SoundBase.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

namespace JamUIPresentationHelpers
{
	inline void ApplyBorderPresentation(
		UBorder* OuterBorder,
		UBorder* InnerBorder,
		USlateBrushAsset* OuterBrushAsset,
		USlateBrushAsset* InnerBrushAsset,
		UTexture2D* CustomTexture,
		const FMargin& NineSliceMargin,
		bool bUseOverrideBrush,
		const FSlateBrush& OverrideBrush,
		float PanelOpacity,
		const FMargin& ContentPadding)
	{
		if (OuterBorder)
		{
			if (bUseOverrideBrush && OverrideBrush.DrawAs != ESlateBrushDrawType::NoDrawType)
			{
				OuterBorder->SetBrush(OverrideBrush);
			}
			else if (CustomTexture)
			{
				FSlateBrush TexBrush;
				if (OuterBrushAsset)
				{
					TexBrush = OuterBrushAsset->Brush;
				}
				TexBrush.SetResourceObject(CustomTexture);
				const bool bHasNineSlice =
					NineSliceMargin.Left > 0.0f || NineSliceMargin.Top > 0.0f ||
					NineSliceMargin.Right > 0.0f || NineSliceMargin.Bottom > 0.0f;
				TexBrush.DrawAs = bHasNineSlice ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
				TexBrush.Margin = NineSliceMargin;
				TexBrush.TintColor = FSlateColor(FLinearColor::White);
				OuterBorder->SetBrush(TexBrush);
			}
			else if (OuterBrushAsset)
			{
				OuterBorder->SetBrush(OuterBrushAsset->Brush);
			}

			OuterBorder->SetRenderOpacity(FMath::Clamp(PanelOpacity, 0.0f, 1.0f));
		}

		if (InnerBorder)
		{
			if (InnerBrushAsset)
			{
				InnerBorder->SetBrush(InnerBrushAsset->Brush);
			}
			InnerBorder->SetPadding(ContentPadding);
		}
	}

	inline void ApplyFontIfValid(UTextBlock* TextWidget, const FSlateFontInfo& FontInfo, const FLinearColor& Color, bool bPreserveWidgetSize = false)
	{
		if (!TextWidget)
		{
			return;
		}
		if (FontInfo.HasValidFont() && FontInfo.Size > 0)
		{
			FSlateFontInfo EffectiveFont = FontInfo;
			if (bPreserveWidgetSize)
			{
				const float ExistingSize = TextWidget->GetFont().Size;
				if (ExistingSize > 0.0f)
				{
					EffectiveFont.Size = ExistingSize;
				}
			}
			TextWidget->SetFont(EffectiveFont);
		}
		TextWidget->SetColorAndOpacity(FSlateColor(Color));
	}

	inline FLinearColor ResolvePropertyColor(
		EPuzzleProperty Property,
		const FLinearColor& NeutralColor,
		const FLinearColor& RedColor,
		const FLinearColor& BlueColor,
		const FLinearColor& GreenColor)
	{
		switch (Property)
		{
		case EPuzzleProperty::Red:
			return RedColor;
		case EPuzzleProperty::Blue:
			return BlueColor;
		case EPuzzleProperty::Green:
			return GreenColor;
		case EPuzzleProperty::Neutral:
		default:
			return NeutralColor;
		}
	}

	inline FString GetPropertyUpperName(EPuzzleProperty Property)
	{
		switch (Property)
		{
		case EPuzzleProperty::Red:
			return TEXT("RED");
		case EPuzzleProperty::Blue:
			return TEXT("BLUE");
		case EPuzzleProperty::Green:
			return TEXT("GREEN");
		case EPuzzleProperty::Neutral:
		default:
			return TEXT("GREY");
		}
	}

	inline FString GetGroupGlyphUpper(EPuzzleGroup Group)
	{
		switch (Group)
		{
		case EPuzzleGroup::X:
			return TEXT("X");
		case EPuzzleGroup::Triangle:
			return TEXT("\u25B3");
		case EPuzzleGroup::Circle:
			return TEXT("\u25CB");
		default:
			return TEXT("?");
		}
	}

	inline FString GetGroupLabel(EPuzzleGroup Group)
	{
		switch (Group)
		{
		case EPuzzleGroup::X:
			return TEXT("GROUP X");
		case EPuzzleGroup::Triangle:
			return TEXT("GROUP \u25B3");
		case EPuzzleGroup::Circle:
			return TEXT("GROUP \u25CB");
		default:
			return TEXT("GROUP ?");
		}
	}

	inline FString GetFriendlyBlockLabel(EPuzzleGroup Group)
	{
		switch (Group)
		{
		case EPuzzleGroup::X:
			return TEXT("X CUBE");
		case EPuzzleGroup::Triangle:
			return TEXT("\u25B3 CUBE");
		case EPuzzleGroup::Circle:
			return TEXT("\u25CB CUBE");
		default:
			return TEXT("CUBE");
		}
	}

	inline FString GetFriendlyPlateLabel(FName PlateId, EPressurePlateMode Mode)
	{
		const FString Raw = PlateId.ToString();
		if (Raw.Contains(TEXT("HOLDA"), ESearchCase::IgnoreCase))
		{
			return TEXT("HOLD PLATE A");
		}
		if (Raw.Contains(TEXT("HOLDB"), ESearchCase::IgnoreCase))
		{
			return TEXT("HOLD PLATE B");
		}
		switch (Mode)
		{
		case EPressurePlateMode::Timed:
			return TEXT("TIMED MECHANISM");
		case EPressurePlateMode::Latch:
			return TEXT("LATCH MECHANISM");
		case EPressurePlateMode::Hold:
		default:
			return TEXT("HOLD MECHANISM");
		}
	}

	inline FString GetFriendlyRejectionMessage(EManipulationRejectionReason Reason, int32 RemainingPoints = -1)
	{
		switch (Reason)
		{
		case EManipulationRejectionReason::None:
			return TEXT("Ready.");
		case EManipulationRejectionReason::NoTarget:
			return TEXT("No target.");
		case EManipulationRejectionReason::OutOfRange:
			return TEXT("Target out of range.");
		case EManipulationRejectionReason::BlockedLOS:
			return TEXT("Line of sight blocked.");
		case EManipulationRejectionReason::SameProperty:
			return TEXT("Group already uses this property.");
		case EManipulationRejectionReason::NonSelectableProperty:
			return TEXT("Neutral cannot be selected.");
		case EManipulationRejectionReason::PropertyUnavailable:
			return TEXT("Property locked — unlock by progressing further.");
		case EManipulationRejectionReason::InsufficientPoints:
			return (RemainingPoints == 0)
				? TEXT("Out of Resonance Energy — move/break existing blocks, [R] Retry, or Pause -> Previous Chamber.")
				: TEXT("Not enough Resonance Energy — press [R] to retry.");
		case EManipulationRejectionReason::InvalidForAction:
			return TEXT("Cannot perform this action right now.");
		case EManipulationRejectionReason::AlreadyHolding:
			return TEXT("Release held block first.");
		default:
			return TEXT("Action unavailable.");
		}
	}

	inline FString GetFailureReasonDisplayLabel(ERoomFailureReason Reason)
	{
		switch (Reason)
		{
		case ERoomFailureReason::FellOutOfBounds:
			return TEXT("FELL INTO HAZARD PIT");
		case ERoomFailureReason::HazardTriggered:
			return TEXT("HAZARD TRIGGERED");
		case ERoomFailureReason::OutOfManipulationPoints:
			return TEXT("OUT OF RESONANCE ENERGY");
		case ERoomFailureReason::Custom:
			return TEXT("CHAMBER HAZARD");
		case ERoomFailureReason::None:
		default:
			return TEXT("CHAMBER FAILED");
		}
	}

	inline void ApplyButtonPresentation(
		UButton* Button,
		UTextBlock* LabelText,
		const FSlateFontInfo& LabelFont,
		const FLinearColor& LabelColor,
		USlateBrushAsset* DefaultBrushAsset,
		USlateBrushAsset* HoverBrushAsset,
		USlateBrushAsset* PressedBrushAsset,
		UTexture2D* CustomButtonTexture,
		const FMargin& NineSliceMargin,
		const FMargin& ButtonPadding = FMargin(14.0f, 8.0f, 14.0f, 8.0f))
	{
		if (Button)
		{
			FButtonStyle Style = Button->GetStyle();
			if (DefaultBrushAsset)
			{
				Style.Normal = DefaultBrushAsset->Brush;
			}
			if (CustomButtonTexture)
			{
				Style.Normal.SetResourceObject(CustomButtonTexture);
				Style.Normal.DrawAs = ESlateBrushDrawType::Box;
				Style.Normal.Margin = NineSliceMargin;
				Style.Normal.TintColor = FSlateColor(FLinearColor::White);
			}

			if (HoverBrushAsset)
			{
				Style.Hovered = HoverBrushAsset->Brush;
			}
			else
			{
				Style.Hovered = Style.Normal;
			}

			if (PressedBrushAsset)
			{
				Style.Pressed = PressedBrushAsset->Brush;
			}
			else
			{
				Style.Pressed = Style.Hovered;
			}

			Style.Disabled = Style.Normal;

			Style.NormalPadding = ButtonPadding;
			Style.PressedPadding = FMargin(ButtonPadding.Left, ButtonPadding.Top + 1.0f, ButtonPadding.Right, FMath::Max(0.0f, ButtonPadding.Bottom - 1.0f));
			Button->SetStyle(Style);
			Button->SetBackgroundColor(FLinearColor::White);
		}

		ApplyFontIfValid(LabelText, LabelFont, LabelColor);
	}

	inline bool InsertSiblingButtonAfter(
		UUserWidget* HostWidget,
		UButton* ReferenceButton,
		TObjectPtr<UButton>& OutButton,
		TObjectPtr<UTextBlock>& OutLabel,
		const FName& ButtonName,
		const FName& LabelName,
		const FText& LabelText,
		const FSlateFontInfo& LabelFont,
		const FLinearColor& LabelColor,
		USlateBrushAsset* DefaultBrushAsset,
		USlateBrushAsset* HoverBrushAsset,
		USlateBrushAsset* PressedBrushAsset,
		UTexture2D* CustomButtonTexture = nullptr,
		const FMargin& NineSliceMargin = FMargin(0.25f),
		const FMargin& ButtonPadding = FMargin(14.0f, 8.0f, 14.0f, 8.0f))
	{
		if (OutButton)
		{
			return true;
		}
		if (!HostWidget || !ReferenceButton)
		{
			return false;
		}
		UVerticalBox* VBox = Cast<UVerticalBox>(ReferenceButton->GetParent());
		if (!VBox)
		{
			return false;
		}

		UWidgetTree* Tree = HostWidget->WidgetTree;
		UButton* NewBtn = Tree ? Tree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName) : NewObject<UButton>(HostWidget, ButtonName);
		UTextBlock* NewTxt = Tree ? Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), LabelName) : NewObject<UTextBlock>(HostWidget, LabelName);
		if (!NewBtn || !NewTxt)
		{
			return false;
		}

		NewTxt->SetText(LabelText);
		NewTxt->SetJustification(ETextJustify::Center);
		NewBtn->AddChild(NewTxt);

		struct FSlotSnapshot
		{
			UWidget* Widget = nullptr;
			FMargin Padding;
			FSlateChildSize Size = FSlateChildSize(ESlateSizeRule::Automatic);
			EHorizontalAlignment HAlign = HAlign_Fill;
			EVerticalAlignment VAlign = VAlign_Fill;
		};

		TArray<FSlotSnapshot> Snapshots;
		const TArray<UWidget*> ExistingChildren = VBox->GetAllChildren();
		Snapshots.Reserve(ExistingChildren.Num() + 1);
		for (UWidget* Child : ExistingChildren)
		{
			if (!Child)
			{
				continue;
			}
			FSlotSnapshot Snap;
			Snap.Widget = Child;
			if (const UVerticalBoxSlot* VSlot = Cast<UVerticalBoxSlot>(Child->Slot))
			{
				Snap.Padding = VSlot->GetPadding();
				Snap.Size = VSlot->GetSize();
				Snap.HAlign = VSlot->GetHorizontalAlignment();
				Snap.VAlign = VSlot->GetVerticalAlignment();
			}
			Snapshots.Add(Snap);

			if (Child == ReferenceButton)
			{
				FSlotSnapshot Inserted;
				Inserted.Widget = NewBtn;
				Inserted.Padding = Snap.Padding;
				Inserted.Size = Snap.Size;
				Inserted.HAlign = Snap.HAlign;
				Inserted.VAlign = Snap.VAlign;
				Snapshots.Add(Inserted);
			}
		}

		VBox->ClearChildren();
		for (const FSlotSnapshot& Snap : Snapshots)
		{
			if (UVerticalBoxSlot* AddedSlot = VBox->AddChildToVerticalBox(Snap.Widget))
			{
				AddedSlot->SetPadding(Snap.Padding);
				AddedSlot->SetSize(Snap.Size);
				AddedSlot->SetHorizontalAlignment(Snap.HAlign);
				AddedSlot->SetVerticalAlignment(Snap.VAlign);
			}
		}

		OutButton = NewBtn;
		OutLabel = NewTxt;
		ApplyButtonPresentation(
			OutButton, OutLabel, LabelFont, LabelColor,
			DefaultBrushAsset, HoverBrushAsset, PressedBrushAsset,
			CustomButtonTexture, NineSliceMargin, ButtonPadding);
		return true;
	}

	inline void ApplyCompactIconBrush(UImage* ImageWidget, UTexture2D* Texture, const FVector2D& DesiredSize = FVector2D(16.0f, 16.0f), const FLinearColor& TintColor = FLinearColor::White)
	{
		if (!ImageWidget)
		{
			return;
		}
		if (Texture)
		{
			ImageWidget->SetBrushFromTexture(Texture, false);
			ImageWidget->SetDesiredSizeOverride(DesiredSize);
			ImageWidget->SetColorAndOpacity(TintColor);
			ImageWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ImageWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	inline void PlayWidgetUISound(const UWidget* ContextWidget, USoundBase* Sound, FName EventTag = TEXT("UI_2D"))
	{
		if (!ContextWidget || !Sound || IsRunningCommandlet())
		{
			return;
		}
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(ContextWidget))
		{
			AudioSub->Play2DSound(ContextWidget, Sound, EventTag, 1.0f, 1.0f, false);
		}
		else if (ContextWidget->GetWorld() && GEngine && GEngine->UseSound())
		{
			UGameplayStatics::PlaySound2D(ContextWidget, Sound);
		}
	}
}
