#pragma once

#include "Commandlets/Commandlet.h"
#include "BakeFleetCommandlet.generated.h"

UCLASS()
class UBakeFleetCommandlet : public UCommandlet {
  GENERATED_BODY()
public:
  virtual int32 Main(const FString& Params) override;
};
