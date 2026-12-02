// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/StreamableManager.h"
#include "SlashGameModeBase.generated.h"

/**
 * 
 */
UCLASS()
class SLASH_API ASlashGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

protected:
	void ChangeLevel(FName LevelName, float FadeTime);

private:
	void OnTargetMapLoaded();

	void OnMinimumWaitElapsed();

	void TryStartLevelTravel();

private:
	FString PendingMapPackagePath;
	FSoftObjectPath PendingMapAssetPath;

	TSharedPtr<FStreamableHandle> MapLoadHandle;

	FTimerHandle WorldTransitionTimerHandle;

	bool bMapLoadCompleted = false;
	bool bMinimumWaitCompleted = false;
	bool bWorldTransitionInProgress = false;
};
