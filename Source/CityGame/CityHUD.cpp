#include "CityHUD.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "CityCharacter.h"
#include "CityGameSettings.h"
#include "CityGameSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CityHUD"

namespace
{
	const FLinearColor Blue(0.008f, 0.035f, 0.13f, 0.92f);
	const FLinearColor Yellow(1.f, 0.62f, 0.03f);

	TSharedRef<STextBlock> Label(const TAttribute<FText>& Text, int32 Size, const FLinearColor& Color = FLinearColor::White)
	{
		return SNew(STextBlock).Text(Text).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Color);
	}
}

/** Everything drawn over the game: money, place, prompt, messages, and one panel at a time. */
class SCityScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCityScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, ACityHUD* InHud)
	{
		Hud = InHud;
		Game = InHud->GetGameInstance()->GetSubsystem<UCityGameSubsystem>();
		SetVisibility(EVisibility::SelfHitTestInvisible);

		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(40)
			[
				Panel(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 30, 0)
					[
						Label(TAttribute<FText>::CreateSP(this, &SCityScreen::GetMoney), 24, Yellow)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						Label(TAttribute<FText>::CreateSP(this, &SCityScreen::GetPlace), 18)
					])
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 110)
			[
				SNew(SBox).Visibility(this, &SCityScreen::GetPromptVisibility)
				[
					Panel(Label(TAttribute<FText>::CreateSP(this, &SCityScreen::GetPrompt), 22))
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 130, 0, 0)
			[
				SNew(SBox).Visibility(this, &SCityScreen::GetMessageVisibility)
				[
					Panel(Label(TAttribute<FText>::CreateSP(this, &SCityScreen::GetMessage), 22, Yellow))
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SAssignNew(PanelHolder, SBox).WidthOverride(980).MaxDesiredHeight(760).Visibility(EVisibility::Collapsed)
			]
		];
	}

	void SetMessage(const FText& Text)
	{
		Message = Text;
		MessageEnds = FPlatformTime::Seconds() + 4;
	}

	/** Returns the button that should get the focus. */
	TSharedRef<SWidget> Open(FName ShopId)
	{
		const UCityGameSettings* Settings = GetDefault<UCityGameSettings>();
		const FCityShop* Shop = Settings->Shops.FindByPredicate([ShopId](const FCityShop& S) { return S.Id == ShopId; });
		TSharedRef<SScrollBox> Rows = SNew(SScrollBox);
		bool bAny = false;
		for (const FCityItem& Item : Settings->Items)
		{
			if (Shop ? Item.Shop == ShopId : Game->GetPlayer().Count(Item.Id) > 0)
			{
				Rows->AddSlot().Padding(0, 6)[MakeRow(Item, Shop != nullptr)];
				bAny = true;
			}
		}
		if (!bAny)
		{
			Rows->AddSlot().Padding(0, 6)[Label(LOCTEXT("Empty", "Nothing here yet. Visit the shops."), 18)];
		}

		TSharedRef<SWidget> CloseButton = MakeButton(LOCTEXT("Close", "Close"), FSimpleDelegate::CreateSP(this, &SCityScreen::RequestClose));
		PanelHolder->SetContent(Panel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)[Label(Shop ? Shop->Name : LOCTEXT("Bag", "Your things"), 30, Yellow)]
				+ SHorizontalBox::Slot().AutoWidth()[CloseButton]
			]
			+ SVerticalBox::Slot().FillHeight(1)[Rows]));
		PanelHolder->SetVisibility(EVisibility::Visible);
		return CloseButton;
	}

	void Close()
	{
		PanelHolder->SetContent(SNullWidget::NullWidget);
		PanelHolder->SetVisibility(EVisibility::Collapsed);
	}

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		const FKey Key = Event.GetKey();
		// A repeat is the player still holding the key that opened the panel.
		if (!Event.IsRepeat() && (Key == EKeys::Escape || Key == EKeys::E || Key == EKeys::Tab || Key == EKeys::Gamepad_FaceButton_Right))
		{
			RequestClose();
			return FReply::Handled();
		}
		return SCompoundWidget::OnKeyDown(Geometry, Event);
	}

private:
	TSharedRef<SWidget> Panel(const TSharedRef<SWidget>& Content)
	{
		return SNew(SBorder).BorderImage(&PanelBrush).Padding(FMargin(24, 16))[Content];
	}

	TSharedRef<SWidget> MakeButton(const FText& Text, const FSimpleDelegate& OnPress)
	{
		return SNew(SButton)
			.ButtonColorAndOpacity(Yellow)
			.ContentPadding(FMargin(18, 10))
			.OnClicked_Lambda([OnPress]() { OnPress.ExecuteIfBound(); return FReply::Handled(); })
			[
				Label(Text, 16, FLinearColor::Black)
			];
	}

	TSharedRef<SWidget> MakeRow(const FCityItem& Item, bool bShop)
	{
		const FName Id = Item.Id;
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Item.Name, 18)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16, 0)
			[
				Label(TAttribute<FText>::CreateSPLambda(this, [this, Id]()
				{
					return FText::Format(LOCTEXT("Have", "You have {0}"), Game.IsValid() ? Game->GetPlayer().Count(Id) : 0);
				}), 14)
			];
		if (bShop)
		{
			auto AddTrade = [&](const FText& Text, int32 Quantity)
			{
				Line->AddSlot().AutoWidth().Padding(6, 0)
				[
					MakeButton(Text, FSimpleDelegate::CreateSPLambda(this, [this, Id, Quantity]()
					{
						SetMessage(UCityGameSubsystem::Describe(Quantity > 0 ? Game->Buy(Id, Quantity) : Game->Sell(Id, -Quantity)));
					}))
				];
			};
			const int64 SellPrice = Item.Price * GetDefault<UCityGameSettings>()->SellBackPercent / 100;
			AddTrade(FText::Format(LOCTEXT("Buy1", "Buy ${0}"), Item.Price), 1);
			AddTrade(FText::Format(LOCTEXT("Buy10", "Buy 10 for ${0}"), Item.Price * 10), 10);
			AddTrade(FText::Format(LOCTEXT("Sell1", "Sell ${0}"), SellPrice), -1);
		}
		return Line;
	}

	void RequestClose()
	{
		if (Hud.IsValid())
		{
			Hud->ClosePanel();
		}
	}

	FText GetMoney() const
	{
		return FText::Format(LOCTEXT("Money", "${0}"), Game.IsValid() ? Game->GetPlayer().Money : int64(0));
	}

	FText GetPlace() const
	{
		const FCityStop* Stop = Game.IsValid() ? UCityGameSubsystem::FindStop(Game->GetPlayer().Stop) : nullptr;
		return Stop ? Stop->Name : FText::GetEmpty();
	}

	FText FindPrompt() const
	{
		const APlayerController* Player = Hud.IsValid() ? Hud->GetOwningPlayerController() : nullptr;
		const ACityCharacter* Character = Player ? Cast<ACityCharacter>(Player->GetPawn()) : nullptr;
		return Character ? Character->GetPrompt() : FText::GetEmpty();
	}

	FText GetPrompt() const { return FText::Format(LOCTEXT("Prompt", "E  {0}"), FindPrompt()); }
	FText GetMessage() const { return Message; }

	EVisibility GetPromptVisibility() const
	{
		const bool bPanelOpen = PanelHolder.IsValid() && PanelHolder->GetVisibility() == EVisibility::Visible;
		return bPanelOpen || FindPrompt().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
	}

	EVisibility GetMessageVisibility() const
	{
		return FPlatformTime::Seconds() < MessageEnds ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	}

	TWeakObjectPtr<ACityHUD> Hud;
	TWeakObjectPtr<UCityGameSubsystem> Game;
	TSharedPtr<SBox> PanelHolder;
	FSlateRoundedBoxBrush PanelBrush = FSlateRoundedBoxBrush(Blue, 14.f);
	FText Message;
	double MessageEnds = 0;
};

void ACityHUD::BeginPlay()
{
	Super::BeginPlay();
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Screen = SNew(SCityScreen, this);
		Viewport->AddViewportWidgetContent(Screen.ToSharedRef());
		ShowMessage(LOCTEXT("Hello", "Welcome! Visit the shops, then buy a ticket and board the train."));
	}
}

void ACityHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Screen && Viewport)
	{
		Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
	Screen.Reset();
	Super::EndPlay(Reason);
}

void ACityHUD::ShowMessage(const FText& Text)
{
	if (Screen)
	{
		Screen->SetMessage(Text);
	}
}

void ACityHUD::OpenPanel(FName ShopId)
{
	if (!Screen)
	{
		return;
	}
	APlayerController* Player = GetOwningPlayerController();
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Screen->Open(ShopId));
	Player->SetInputMode(Mode);
	Player->FlushPressedKeys();
	Player->SetShowMouseCursor(true);
}

void ACityHUD::ClosePanel()
{
	Screen->Close();
	APlayerController* Player = GetOwningPlayerController();
	Player->SetInputMode(FInputModeGameOnly());
	Player->SetShowMouseCursor(false);
}

#undef LOCTEXT_NAMESPACE
