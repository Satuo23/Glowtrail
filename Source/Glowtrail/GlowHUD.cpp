#include "GlowHUD.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
const FString SlotName(TEXT("Glowtrail_7"));
}

void AGlowHUD::BeginPlay()
{
    Super::BeginPlay();
    Channels.SetNum(3);
    const FString Root = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Trail"));
    for (const char* Filename : Trail::Images)
    {
        TArray<uint8> Bytes;
        const FString File = FPaths::Combine(Root, UTF8_TO_TCHAR(Filename));
        FFileHelper::LoadFileToArray(Bytes, *File);
        UTexture2D* Image = Bytes.IsEmpty() ? nullptr : FImageUtils::ImportBufferAsTexture2D(Bytes);
        if (!Image)
        {
            UE_LOG(LogTemp, Error, TEXT("Glowtrail could not load %s"), *File);
            return;
        }
        Artwork.Add(Image);
    }
    if (!FFileHelper::LoadFileToArray(Bank, *FPaths::Combine(Root, TEXT("sounds.bin"))))
    {
        UE_LOG(LogTemp, Warning, TEXT("No Glowtrail audio bank at %s"), *Root);
    }

    TArray<uint8> SaveData;
    Trail::Save Loaded{};
    if (!UGameplayStatics::LoadDataFromSlot(SaveData, SlotName, 0)
        && !UGameplayStatics::LoadDataFromSlot(SaveData, TEXT("Glowtrail_6"), 0))
    {
        UGameplayStatics::LoadDataFromSlot(SaveData, TEXT("Glowtrail_5"), 0);
    }
    if (SaveData.Num() == static_cast<int32>(sizeof(Loaded)) || SaveData.Num() == Trail::WildBytes || SaveData.Num() == Trail::LegacyBytes)
    {
        FMemory::Memcpy(&Loaded, SaveData.GetData(), SaveData.Num());
    }
    Game.init(&Loaded);
    if (APlayerController* PC = GetOwningPlayerController())
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    }
    bReady = true;
}

void AGlowHUD::FlushSave()
{
    if (!bReady || WrittenRevision == Game.revision) return;
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(&Game.save), sizeof(Game.save));
    if (!UGameplayStatics::SaveDataToSlot(Bytes, SlotName, 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to write Glowtrail progress."));
    }
    WrittenRevision = Game.revision;
}

void AGlowHUD::StopClip(int32 Channel)
{
    if (IsValid(Channels[Channel].Get()))
    {
        Channels[Channel]->Stop();
    }
    Channels[Channel] = nullptr;
    Remaining[Channel] = 0;
}

void AGlowHUD::PlayClip(int32 Channel, int32 Clip)
{
    if (Clip == -1) return;
    StopClip(Channel);
    if (Clip < 0 || Clip >= Trail::ClipCount || Bank.Num() < 512 + 4*(Trail::ClipCount+1)) return;
    // The audio bank starts with a 256-value companding table and byte offsets.
    int32 Range[2];
    FMemory::Memcpy(Range, Bank.GetData()+512+4*Clip, sizeof(Range));
    if (Range[0] < 0 || Range[1] > Bank.Num() || Range[0] >= Range[1]) return;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Range[1]-Range[0]);
    for (int32 I = 0; I < PCM.Num(); I++)
    {
        FMemory::Memcpy(&PCM[I], Bank.GetData()+2*Bank[Range[0]+I], sizeof(int16));
    }
    auto* Sound = NewObject<USoundWaveProcedural>(this);
    Sound->SetSampleRate(16000);
    Sound->NumChannels = 1;
    Sound->Duration = static_cast<float>(PCM.Num())/16000.f;
    Sound->bLooping = false;
    Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num()*sizeof(int16));
    Channels[Channel] = UGameplayStatics::SpawnSound2D(this, Sound);
    Remaining[Channel] = Sound->Duration + .06f;
}

void AGlowHUD::PumpAudio(float Delta)
{
    for (int32 I=0; I<3; I++)
    {
        Remaining[I] -= Delta;
        if (Channels[I] && (Remaining[I]<=0 || Game.save.quiet)) StopClip(I);
    }
    PlayClip(0, Game.voice);
    PlayClip(1, Game.effect);
    Game.voice = Game.effect = -1;
    if ((Game.screen == Trail::River || Game.screen == Trail::Explore || Game.screen == Trail::Cottage || Game.screen == Trail::Flight) && !Game.save.quiet && !Game.save.noMusic)
    {
        if (Remaining[2] <= 0 && !Bank.IsEmpty()) PlayClip(2, Trail::Song);
    }
    else if (Channels[2]) StopClip(2);
}

void AGlowHUD::ReadInput(float& X, float& Y)
{
    APlayerController* PC = GetOwningPlayerController();
    if (!PC) return;
    int32 W=0, H=0;
    PC->GetViewportSize(W,H);
    float TX=0, TY=0;
    bool bTouch=false;
    PC->GetInputTouchState(ETouchIndex::Touch1, TX, TY, bTouch);
    const bool bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (bTouch) { X=TX; Y=TY; }
    else if (!PC->GetMousePosition(X,Y)) { X=-1; Y=-1; }
    if (W>0 && H>0)
    {
        X *= static_cast<float>(Canvas->SizeX)/W;
        Y *= static_cast<float>(Canvas->SizeY)/H;
    }
    const int32 Action = Game.hit(X,Y);
    PC->CurrentMouseCursor = Action ? EMouseCursor::Hand : EMouseCursor::Default;
    if ((bTouch && !bTouchDown) || (!bTouch && bClick && !bTouchDown)) Game.pointer(X,Y);
    bTouchDown = bTouch;
    const bool Right = PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right);
    const bool Left = PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left);
    const bool Up = PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up);
    const bool Down = PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down);
    Game.steer(int32(Right)-int32(Left),int32(Down)-int32(Up));
    const FKey Keys[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::SpaceBar,EKeys::Escape,
                         EKeys::M,EKeys::B,EKeys::Left,EKeys::Right,EKeys::P,EKeys::T,EKeys::H,EKeys::I,EKeys::R,EKeys::Enter,
                         EKeys::F,EKeys::N,EKeys::K,EKeys::LeftShift,EKeys::RightShift,EKeys::E};
    constexpr int32 Codes[] = {1,2,3,32,27,77,66,37,39,27,83,72,73,82,13,70,78,75,16,16,69};
    for (int32 I=0; I<static_cast<int32>(UE_ARRAY_COUNT(Keys)); ++I)
    {
        if (PC->WasInputKeyJustPressed(Keys[I])) Game.key(Codes[I]);
    }
}

void AGlowHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !bReady) return;
    float X=-1, Y=-1;
    ReadInput(X,Y);
    const float Delta = GetWorld()->GetDeltaSeconds();
    Game.frame(Delta, Canvas->SizeX, Canvas->SizeY, X, Y);
    for (int32 I=0; I<Game.count; I++)
    {
        const Trail::Quad& Q = Game.quads[I];
        const FColor Tint(static_cast<uint8>(Q.rgb>>16), static_cast<uint8>(Q.rgb>>8), static_cast<uint8>(Q.rgb));
        FLinearColor Color = FLinearColor::FromSRGBColor(Tint);
        Color.A = Q.opacity;
        DrawTexture(Artwork[Q.image].Get(), Q.x,Q.y,Q.w,Q.h, Q.u,Q.v,Q.uw,Q.vh, Color,
            BLEND_Translucent,1.f,false,Q.angle,FVector2D(.5,.5));
    }
    FlushSave();
    PumpAudio(Delta);
}

void AGlowHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    FlushSave();
    for (int32 I=0; I<Channels.Num(); I++) StopClip(I);
    Super::EndPlay(Reason);
}
