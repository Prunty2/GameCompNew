#pragma once

#include "Templates/SharedPointer.h"
#include "UObject/StrongObjectPtr.h"

class UAudioComponent;
class UWorld;
namespace Fshing { struct Voyage; }

class FSoundscape {
public:
  FSoundscape();
  void Update(UWorld* World, const Fshing::Voyage& V, float DeltaSeconds, bool bSilent);
  void Stop();

private:
  struct FMixer;
  TStrongObjectPtr<UAudioComponent> Output;
  TSharedPtr<FMixer, ESPMode::ThreadSafe> Mixer;
  unsigned LastCue = 0;
  double LastX = 0;
  double LastY = 0;
  double Stride = 0;
  double LastProgress = 0;
  float ReelTime = 0;
  bool bWalking = false;
};
