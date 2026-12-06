#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/StreamableManager.h"
#include "SlashLevelSubsystem.generated.h"

UENUM()
enum class ESlashLevelTravelType : uint8
{
    None,
    Server,
    Client
};

UCLASS()
class SLASH_API USlashLevelSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    void ChangeLevelServer(FName LevelName, float MinimumWaitTime);

    void ChangeLevelClient(
        const FString& ConnectURL,
        float MinimumWaitTime
    );

private:
    bool StartMinimumWaitTimer(float MinimumWaitTime);

    void OnTargetMapLoaded();
    void OnMinimumWaitElapsed();
    void TryStartLevelTravel();
    void ResetTransitionState();
    void FailTransition(const FString& ErrorMessage);

private:
    ESlashLevelTravelType CurrentTravelType;

    FString PendingMapPackagePath;
    FString PendingConnectURL;

    FSoftObjectPath PendingMapAssetPath;
    TSharedPtr<FStreamableHandle> MapLoadHandle;

    FTimerHandle WorldTransitionTimerHandle;

    bool bMapLoadCompleted = false;
    bool bMinimumWaitCompleted = false;
    bool bWorldTransitionInProgress = false;
};