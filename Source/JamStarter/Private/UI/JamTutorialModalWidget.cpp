#include "UI/JamTutorialModalWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MediaPlayer.h"
#include "MediaSource.h"
#include "MediaTexture.h"
#include "Misc/App.h"
#include "UI/JamUIPresentationHelpers.h"

UJamTutorialModalWidget::UJamTutorialModalWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamTutorialModalWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamTutorialModalWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_GotIt)
	{
		Btn_GotIt->OnClicked.AddUniqueDynamic(this, &UJamTutorialModalWidget::HandleGotItClicked);
	}

	ApplyPresentationDefaults();
}

void UJamTutorialModalWidget::NativeDestruct()
{
	if (Btn_GotIt)
	{
		Btn_GotIt->OnClicked.RemoveDynamic(this, &UJamTutorialModalWidget::HandleGotItClicked);
	}
	ClearDisplayedMedia();
	Super::NativeDestruct();
}

FReply UJamTutorialModalWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Pressed = InKeyEvent.GetKey();
	if (!InKeyEvent.IsRepeat() && (Pressed == EKeys::Escape || Pressed == EKeys::Enter || Pressed == EKeys::SpaceBar))
	{
		HandleGotItClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UJamTutorialModalWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FKey Button = InMouseEvent.GetEffectingButton();
	if (IsVisible() && (Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton))
	{
		DismissFromClick();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UJamTutorialModalWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_TutorialOuter, Border_TutorialInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TutorialBadge, HeadingFont, AccentColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TutorialTitle, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TutorialBody, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TutorialInputs, BodyFont, AccentColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MediaPlaceholder, BodyFont, SecondaryTextColor, true);

	JamUIPresentationHelpers::ApplyCompactIconBrush(Img_TutorialIcon, DefaultTutorialIcon, FVector2D(24.0f, 24.0f), AccentColor);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_GotIt, Txt_GotItLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(22.0f, 8.0f, 22.0f, 8.0f));
}

void UJamTutorialModalWidget::ClearDisplayedMedia()
{
	if (Box_AnimatedDemo)
	{
		Box_AnimatedDemo->ClearChildren();
		Box_AnimatedDemo->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TutorialMediaPlayer)
	{
		TutorialMediaPlayer->Close();
	}
	ActiveAnimatedWidget = nullptr;
	ActiveFlipbookMID = nullptr;
	ActiveVideoMID = nullptr;
	bHasMediaPreview = false;
	bIsPlayingFlipbook = false;
	FlipbookElapsedSeconds = 0.0f;
	CurrentFlipbookFrame = -1;

	if (Img_MediaPreview)
	{
		Img_MediaPreview->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Txt_MediaPlaceholder)
	{
		Txt_MediaPlaceholder->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Border_MediaFrame)
	{
		Border_MediaFrame->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UJamTutorialModalWidget::ShowTutorialDefinition(const FTutorialDefinition& Definition, bool bIsReplay, bool bPlayOpenAudio)
{
	bDismissInFlight = false;
	CurrentDefinition = Definition;
	bCurrentIsReplay = bIsReplay;

	if (Txt_TutorialBadge)
	{
		Txt_TutorialBadge->SetText(FText::FromString(bIsReplay ? TEXT("FIELD GUIDE REPLAY") : TEXT("NEW MECHANIC")));
	}
	if (Txt_TutorialTitle)
	{
		Txt_TutorialTitle->SetText(Definition.DisplayTitle.IsEmpty()
			? FText::FromString(Definition.TutorialId.ToString())
			: Definition.DisplayTitle);
	}
	if (Txt_TutorialBody)
	{
		Txt_TutorialBody->SetText(Definition.ExplanationText);
	}
	if (Txt_TutorialInputs)
	{
		const bool bHasInputs = !Definition.InputInstructions.IsEmpty();
		Txt_TutorialInputs->SetText(Definition.InputInstructions);
		Txt_TutorialInputs->SetVisibility(bHasInputs ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Txt_GotItLabel)
	{
		Txt_GotItLabel->SetText(FText::FromString(bIsReplay ? TEXT("Click Anywhere or Esc — Back") : TEXT("Click Anywhere or Esc to Continue")));
	}

	ClearDisplayedMedia();

	bool bShowingCustomMedia = false;

	// 1. Optional Animated UMG widget class takes priority when configured cleanly.
	if (!Definition.OptionalAnimatedWidgetClass.IsNull() && Box_AnimatedDemo)
	{
		if (UClass* AnimClass = Definition.OptionalAnimatedWidgetClass.LoadSynchronous())
		{
			if (UUserWidget* CreatedAnim = CreateWidget<UUserWidget>(this, AnimClass))
			{
				ActiveAnimatedWidget = CreatedAnim;
				Box_AnimatedDemo->AddChild(CreatedAnim);
				Box_AnimatedDemo->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				if (Border_MediaFrame)
				{
					Border_MediaFrame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				}
				bShowingCustomMedia = true;
			}
		}
	}

	// 2. Optional Media/Video texture or material asset (supports UTexture/UMediaTexture & UMaterialInterface safely).
	if (!bShowingCustomMedia && !Definition.OptionalMediaAsset.IsNull())
	{
		if (UObject* MediaObj = Definition.OptionalMediaAsset.LoadSynchronous())
		{
			OnTutorialMediaAssetResolved(Definition, MediaObj);

			if (Img_MediaPreview)
			{
				if (UMediaSource* MediaSource = Cast<UMediaSource>(MediaObj))
				{
					if (!TutorialMediaPlayer)
					{
						TutorialMediaPlayer = NewObject<UMediaPlayer>(this, TEXT("TutorialVideoPlayer"));
					}
					if (!TutorialMediaTexture && TutorialMediaPlayer)
					{
						TutorialMediaTexture = NewObject<UMediaTexture>(this, TEXT("TutorialVideoTexture"));
						TutorialMediaTexture->AutoClear = true;
						TutorialMediaTexture->ClearColor = FLinearColor(0.04f, 0.05f, 0.07f, 1.0f);
						TutorialMediaTexture->NewStyleOutput = true;
						TutorialMediaTexture->SetMediaPlayer(TutorialMediaPlayer);
						TutorialMediaTexture->UpdateResource();
					}
					if (TutorialMediaPlayer && TutorialMediaTexture)
					{
						TutorialMediaPlayer->PlayOnOpen = true;
						TutorialMediaPlayer->SetLooping(true);
						if (!IsRunningCommandlet() && FApp::CanEverRender())
						{
							TutorialMediaPlayer->OpenSource(MediaSource);
						}

						if (UMaterialInterface* VideoBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/UI/Assets/M_TutorialVideo.M_TutorialVideo")))
						{
							ActiveVideoMID = UMaterialInstanceDynamic::Create(VideoBase, this);
							if (ActiveVideoMID)
							{
								ActiveVideoMID->SetTextureParameterValue(TEXT("VideoTex"), TutorialMediaTexture);
								Img_MediaPreview->SetBrushFromMaterial(ActiveVideoMID);
								Img_MediaPreview->SetDesiredSizeOverride(FVector2D(560.0f, 315.0f));
							}
						}
						if (!ActiveVideoMID)
						{
							FSlateBrush VideoBrush;
							VideoBrush.SetResourceObject(TutorialMediaTexture);
							VideoBrush.ImageSize = FVector2D(560.0f, 315.0f);
							Img_MediaPreview->SetBrush(VideoBrush);
							Img_MediaPreview->SetDesiredSizeOverride(FVector2D(560.0f, 315.0f));
						}
						Img_MediaPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
						bHasMediaPreview = true;
						bShowingCustomMedia = true;
					}
				}
				else if (UTexture2D* Tex2D = Cast<UTexture2D>(MediaObj))
				{
					UMaterialInterface* FlipbookBase = Tex2D->GetName().StartsWith(TEXT("T_Demo_"))
						? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/UI/Assets/M_TutorialFlipbook.M_TutorialFlipbook"))
						: nullptr;
					if (FlipbookBase)
					{
						ActiveFlipbookMID = UMaterialInstanceDynamic::Create(FlipbookBase, this);
						if (ActiveFlipbookMID)
						{
							ActiveFlipbookMID->SetTextureParameterValue(TEXT("Frames"), Tex2D);
							ActiveFlipbookMID->SetScalarParameterValue(TEXT("Columns"), 3.0f);
							ActiveFlipbookMID->SetScalarParameterValue(TEXT("Rows"), 2.0f);
							ActiveFlipbookMID->SetScalarParameterValue(TEXT("FrameIndex"), 0.0f);
							FSlateBrush FlipBrush;
							FlipBrush.SetResourceObject(ActiveFlipbookMID);
							FlipBrush.ImageSize = FVector2D(460.0f, 258.0f);
							Img_MediaPreview->SetBrush(FlipBrush);
							Img_MediaPreview->SetDesiredSizeOverride(FVector2D(460.0f, 258.0f));
							Img_MediaPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
							bIsPlayingFlipbook = true;
							FlipbookElapsedSeconds = 0.0f;
							CurrentFlipbookFrame = 0;
							bHasMediaPreview = true;
							bShowingCustomMedia = true;
						}
					}
					if (!bShowingCustomMedia)
					{
						FSlateBrush MediaBrush;
						MediaBrush.SetResourceObject(Tex2D);
						MediaBrush.ImageSize = FVector2D(440.0f, 220.0f);
						Img_MediaPreview->SetBrush(MediaBrush);
						Img_MediaPreview->SetDesiredSizeOverride(FVector2D(440.0f, 220.0f));
						Img_MediaPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
						bHasMediaPreview = true;
						bShowingCustomMedia = true;
					}
				}
				else if (UTexture* Tex = Cast<UTexture>(MediaObj))
				{
					FSlateBrush MediaBrush;
					MediaBrush.SetResourceObject(Tex);
					MediaBrush.ImageSize = FVector2D(440.0f, 220.0f);
					Img_MediaPreview->SetBrush(MediaBrush);
					Img_MediaPreview->SetDesiredSizeOverride(FVector2D(440.0f, 220.0f));
					Img_MediaPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
					bHasMediaPreview = true;
					bShowingCustomMedia = true;
				}
				else if (UMaterialInterface* Mat = Cast<UMaterialInterface>(MediaObj))
				{
					Img_MediaPreview->SetBrushFromMaterial(Mat);
					Img_MediaPreview->SetDesiredSizeOverride(FVector2D(440.0f, 220.0f));
					Img_MediaPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
					bHasMediaPreview = true;
					bShowingCustomMedia = true;
				}
			}

			if (!bShowingCustomMedia && Txt_MediaPlaceholder && Border_MediaFrame)
			{
				// Gracefully hide missing media preview rather than showing internal asset/debug names.
				Txt_MediaPlaceholder->SetVisibility(ESlateVisibility::Collapsed);
				Border_MediaFrame->SetVisibility(ESlateVisibility::Collapsed);
			}
			else if (bShowingCustomMedia && Border_MediaFrame)
			{
				Border_MediaFrame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
	}

	if (bPlayOpenAudio && TutorialOpenSound)
	{
		JamUIPresentationHelpers::PlayWidgetUISound(this, TutorialOpenSound, TEXT("TutorialOpen"));
	}

	FocusInitialButton();
}

void UJamTutorialModalWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bIsPlayingFlipbook && ActiveFlipbookMID && FlipbookFrameCount > 1 && IsVisible())
	{
		FlipbookElapsedSeconds += FMath::Clamp(InDeltaTime, 0.0f, 0.1f);
		const float CycleSec = FMath::Max(0.2f, FlipbookFrameDuration * FlipbookFrameCount);
		const float ModSec = FMath::Fmod(FlipbookElapsedSeconds, CycleSec);
		const int32 NextFrame = FMath::Clamp(FMath::FloorToInt(ModSec / FMath::Max(0.05f, FlipbookFrameDuration)), 0, FlipbookFrameCount - 1);
		if (NextFrame != CurrentFlipbookFrame)
		{
			CurrentFlipbookFrame = NextFrame;
			ActiveFlipbookMID->SetScalarParameterValue(TEXT("FrameIndex"), static_cast<float>(CurrentFlipbookFrame));
		}
	}
}

void UJamTutorialModalWidget::FocusInitialButton()
{
	if (Btn_GotIt && Btn_GotIt->GetIsEnabled())
	{
		Btn_GotIt->SetKeyboardFocus();
	}
}

void UJamTutorialModalWidget::DismissFromClick()
{
	HandleGotItClicked();
}

void UJamTutorialModalWidget::HandleGotItClicked()
{
	if (bDismissInFlight)
	{
		return;
	}
	bDismissInFlight = true;
	USoundBase* DismissSfx = TutorialDismissSound ? TutorialDismissSound.Get() : UIClickSound.Get();
	JamUIPresentationHelpers::PlayWidgetUISound(this, DismissSfx, TEXT("TutorialDismiss"));
	OnDismissRequested.Broadcast();
}
