#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Reef.generated.h"

struct FDrive;
UCLASS()
class AReefController : public APlayerController
{
    GENERATED_BODY()
  public:
    bool InputTouch(const FTouchId TouchId, const ETouchType::Type Type, const FVector2D& TouchLocation,
                    const float Force, const uint64 Timestamp) override;
    void FlushPressedKeys() override;
};

UCLASS()
class AReefMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AReefMode();
};

UCLASS()
class AReefHUD : public AHUD
{
    GENERATED_BODY()
  public:
    UPROPERTY()
    TArray<TObjectPtr<UObject>> Assets;
    friend struct FDrive;
    FDrive* Run = nullptr;
    void BeginPlay() override;
    void Tick(float Delta) override;
    void DrawHUD() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
