#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "HarborScene.h"
#include "Soundscape.h"
#if !UE_BUILD_SHIPPING
#include "../../Tests/VoyageReplay.h"
#endif
#include "SoundGameMode.generated.h"

UCLASS()
class ASoundGameMode : public AGameModeBase {
  GENERATED_BODY()
public:
  ASoundGameMode();
};

UCLASS()
class ASoundHUD : public AHUD {
  GENERATED_BODY()
public:
  virtual void BeginPlay() override;
  virtual void Tick(float DeltaSeconds) override;
  virtual void DrawHUD() override;
  virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
  void HandleKeys(float Dt);
  void UpdateCursor();
  void Suspend();
  void SaveProgress();
  void LoadProgress();
  void ReviewFrame();
  FString SlotName = TEXT("TheSound1");
  bool bInputReview = false;
  FHarborScene Harbor;
  FSoundscape Audio;
  Fshing::Voyage Run;
  UPROPERTY() TObjectPtr<UTexture2D> Logo;
  UPROPERTY(Transient) TObjectPtr<UTexture2D> ChartPaper;
  bool bTitle = true, bStopped = false, bMuted = false, bContrast = false;
  bool bReduced = false, bChart = false, bPrices = false, bReview = false;
  float Orbit = 0;
  unsigned LastSave = 0;
#if !UE_BUILD_SHIPPING
  void ReviewInput();
  bool bWakeFilm = false;
  Fshing::VoyageReplay Pilot;
  int32 Frame = 0;
  double BenchmarkStart = 0;
  TSet<FString> Captured;
#endif
};
