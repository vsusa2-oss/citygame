#pragma once

#include "GameFramework/HUD.h"
#include "CityHUD.generated.h"

class SCityScreen;

/** Puts the on-screen display up and opens the shop and inventory panels. */
UCLASS()
class ACityHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** Opens a shop, or the player's own things when ShopId is None. */
	void OpenPanel(FName ShopId);
	void ClosePanel();
	void ShowMessage(const FText& Text);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TSharedPtr<SCityScreen> Screen;
};
