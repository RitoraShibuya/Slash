// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashLevelSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"

void USlashLevelSubsystem::ChangeLevelServer(
	FName LevelName,
	float MinimumWaitTime
)
{
	if (bWorldTransitionInProgress)
	{
		return;
	}

	bWorldTransitionInProgress = true;

	bMapLoadCompleted = false;
	bMinimumWaitCompleted = false;

	CurrentTravelType = ESlashLevelTravelType::Server;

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
		TEXT("World transition started: %s"),
		*MapName
	);

	if (!StartMinimumWaitTimer(MinimumWaitTime)) {
		return;
	}

	MapLoadHandle =
		UAssetManager::GetStreamableManager().RequestAsyncLoad(
			PendingMapAssetPath,
			FStreamableDelegate::CreateUObject(
				this,
				&USlashLevelSubsystem::OnTargetMapLoaded
			)
		);

	if (!MapLoadHandle.IsValid())
	{
		FailTransition(TEXT("Failed to start map loading."));
		return;
	}
}

void USlashLevelSubsystem::ChangeLevelClient(
	const FString& ConnectURL,
	float MinimumWaitTime
)
{
	if (bWorldTransitionInProgress)
	{
		return;
	}

	if (ConnectURL.IsEmpty())
	{
		FailTransition(TEXT("Connect URL is empty."));
		return;
	}

	CurrentTravelType = ESlashLevelTravelType::Client;
	PendingConnectURL = ConnectURL;

	bWorldTransitionInProgress = true;
	bMapLoadCompleted = false;
	bMinimumWaitCompleted = false;

	if (!StartMinimumWaitTimer(MinimumWaitTime)) {
		return;
	}
}

bool USlashLevelSubsystem::StartMinimumWaitTimer(
	float MinimumWaitTime
)
{
	bMinimumWaitCompleted = false;

	if (MinimumWaitTime <= 0.0f)
	{
		bMinimumWaitCompleted = true;
		TryStartLevelTravel();
		return true;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		FailTransition(TEXT("Can't Get World"));
		return false;
	}

	World->GetTimerManager().SetTimer(
		WorldTransitionTimerHandle,
		this,
		&USlashLevelSubsystem::OnMinimumWaitElapsed,
		MinimumWaitTime,
		false
	);

	return true;
}

void USlashLevelSubsystem::OnTargetMapLoaded()
{
	if (!bWorldTransitionInProgress ||
		CurrentTravelType != ESlashLevelTravelType::Server)
	{
		return;
	}

	UWorld* LoadedWorld = Cast<UWorld>(
		PendingMapAssetPath.ResolveObject()
	);

	if (!LoadedWorld)
	{
		FailTransition(TEXT("Map loading failed."));
		return;
	}

	bMapLoadCompleted = true;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[LevelSubsystem] Map loading completed.")
	);

	TryStartLevelTravel();
}

void USlashLevelSubsystem::OnMinimumWaitElapsed()
{
	if (!bWorldTransitionInProgress)
	{
		return;
	}

	bMinimumWaitCompleted = true;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[LevelSubsystem] Minimum wait time completed.")
	);

	TryStartLevelTravel();
}

void USlashLevelSubsystem::TryStartLevelTravel()
{
	if (!bWorldTransitionInProgress ||
		!bMinimumWaitCompleted)
	{
		return;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		FailTransition(TEXT("Can't Get World"));
		return;
	}

	switch (CurrentTravelType)
	{
	case ESlashLevelTravelType::Server:
	{
		if (!bMapLoadCompleted)
		{
			return;
		}

		if (!World->ServerTravel(PendingMapPackagePath + TEXT("?listen"))) {
			FailTransition(TEXT("Can't Server Travel"));
			return;
		}
		break;
	}

	case ESlashLevelTravelType::Client:
	{
		APlayerController* PC =
			World->GetFirstPlayerController();

		if (!PC || !PC->IsLocalController())
		{
			FailTransition(TEXT("Local PlayerController not found."));
			return;
		}

		PC->ClientTravel(
			PendingConnectURL,
			ETravelType::TRAVEL_Absolute
		);
		break;
	}
	}

	bWorldTransitionInProgress = false;
}

void USlashLevelSubsystem::ResetTransitionState()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(
			WorldTransitionTimerHandle
		);
	}

	if (MapLoadHandle.IsValid())
	{
		MapLoadHandle->CancelHandle();
		MapLoadHandle.Reset();
	}

	CurrentTravelType = ESlashLevelTravelType::None;

	PendingMapPackagePath.Empty();
	PendingConnectURL.Empty();
	PendingMapAssetPath.Reset();

	bMapLoadCompleted = false;
	bMinimumWaitCompleted = false;
	bWorldTransitionInProgress = false;
}

void USlashLevelSubsystem::FailTransition(
	const FString& ErrorMessage
)
{
	UE_LOG(
		LogTemp,
		Error,
		TEXT("[LevelSubsystem] Transition failed: %s"),
		*ErrorMessage
	);

	ResetTransitionState();
}