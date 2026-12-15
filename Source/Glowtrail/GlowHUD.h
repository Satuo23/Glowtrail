#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Trail.h"
#include "GlowHUD.generated.h"

class UTexture2D;
class UAudioComponent;

// A native full-screen 2D scene. No web browser, imported maps or editor widgets.
UCLASS()
class GLOWTRAIL_API AGlowHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> Artwork;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UAudioComponent>> Channels;

    Trail::Game Game;
    TArray<uint8> Bank;
    float Remaining[3]{};
    int32 WrittenRevision = -1;
    bool bTouchDown = false;
    bool bReady = false;

    void ReadInput(float& X, float& Y);
    void FlushSave();
    void PlayClip(int32 Channel, int32 Clip);
    void StopClip(int32 Channel);
    void PumpAudio(float Delta);
};
