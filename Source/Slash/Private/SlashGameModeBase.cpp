// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashGameModeBase.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "TimerManager.h"

void ASlashGameModeBase::ChangeLevel(FName LevelName, float FadeTime) {

	if (bWorldTransitionInProgress)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MapLoadding")
		);
		return;
	}

	if (LevelName.IsNone())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MapNameNone")
		);
		return;
	}

	bWorldTransitionInProgress = true;

	bMapLoadCompleted = false;
	bMinimumWaitCompleted = false;

	const FString MapName = LevelName.ToString();

	PendingMapPackagePath = FString::Printf(
		TEXT("/Game/Level/%s"),
		*MapName
	);

	PendingMapAssetPath = FSoftObjectPath(
		FString::Printf(
			TEXT("%s.%s"),
			*PendingMapPackagePath,
			*MapName
		)
	);

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[GameMode] World transition started: %s"),
		*MapName
	);

	MapLoadHandle =
		UAssetManager::GetStreamableManager().RequestAsyncLoad(
			PendingMapAssetPath,
			FStreamableDelegate::CreateUObject(
				this,
				&ASlashGameModeBase::OnTargetMapLoaded
			)
		);

	if (!MapLoadHandle.IsValid())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[GameMode] Failed to start map loading.")
		);

		bWorldTransitionInProgress = false;
		return;
	}

	//Fade開始処理をここに追加予定

	if (FadeTime <= 0.0f)
	{
		bMinimumWaitCompleted = true;
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(
			WorldTransitionTimerHandle,
			this,
			&ASlashGameModeBase::OnMinimumWaitElapsed,
			FadeTime,
			false
		);
	}

	TryStartLevelTravel();
}

void ASlashGameModeBase::OnTargetMapLoaded()
{
	UWorld* LoadedWorld = Cast<UWorld>(
		PendingMapAssetPath.ResolveObject()
	);

	if (!LoadedWorld)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[GameMode] Map loading failed.")
		);

		bWorldTransitionInProgress = false;
		return;
	}

	bMapLoadCompleted = true;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[GameMode] Map loading completed.")
	);

	TryStartLevelTravel();
}

void ASlashGameModeBase::OnMinimumWaitElapsed()
{
	bMinimumWaitCompleted = true;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[GameMode] Minimum wait time completed.")
	);

	TryStartLevelTravel();
}

void ASlashGameModeBase::TryStartLevelTravel()
{
	if (!bMapLoadCompleted || !bMinimumWaitCompleted)
	{
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[GameMode] Starting world travel.")
	);

	// サーバー側からワールド遷移
	GetWorld()->ServerTravel(PendingMapPackagePath);
}