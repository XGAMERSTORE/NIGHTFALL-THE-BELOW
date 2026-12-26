#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HorrorHUD.generated.h"
UCLASS()
class HORRORGAME_API AHorrorHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
