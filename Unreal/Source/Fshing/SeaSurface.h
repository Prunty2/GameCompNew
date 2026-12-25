#pragma once

#include "CoreMinimal.h"
#include "Voyage.h"
#include "WakeField.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTexture2D;

class FSeaSurface {
public:
  void Create(UStaticMeshComponent* Surface, UInstancedStaticMeshComponent* Beads);
  void Update(const Fshing::Voyage& V, float Seconds, float Dt, float Sun, bool Submerged, bool Reduced,
              UStaticMeshComponent* Boat, UStaticMeshComponent* const* Buoys);
private:
  void Upload();
  void Spray(const Fshing::Voyage& V, float Seconds, float Dt);
  Fshing::WakeField Field;
  UStaticMeshComponent* Water = nullptr;
  UInstancedStaticMeshComponent* Drops = nullptr;
  UMaterialInstanceDynamic* Sea = nullptr;
  UTexture2D* Grid = nullptr;
  struct FDrop {
    FVector Location, Velocity;
    float Age = 0, Radius = 0;
  };
  static constexpr int Count = 320;
  FDrop Splash[Count]{};
  TArray<FTransform> Poses;
  FRandomStream Random{319};
  int Cursor = 0;
  float Spawning = 0;
  bool Uploaded = false;
};
