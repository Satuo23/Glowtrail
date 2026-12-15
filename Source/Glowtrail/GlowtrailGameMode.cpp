#include "GlowtrailGameMode.h"
#include "GlowHUD.h"

AGlowtrailGameMode::AGlowtrailGameMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AGlowHUD::StaticClass();
    bStartPlayersAsSpectators = false;
}
