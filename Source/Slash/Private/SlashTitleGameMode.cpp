// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashTitleGameMode.h"
#include "SlashOnlineSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "SlashTitleWidget.h"

void ASlashTitleGameMode::BeginPlay() {
	Super::BeginPlay();

	USlashOnlineSubsystem* OnlineSubsystem =
		GetGameInstance()->GetSubsystem<USlashOnlineSubsystem>();

	if (!OnlineSubsystem)
	{
		return;
	}

	RoomCreateDelegateHandle =
		OnlineSubsystem->OnRoomCreateCompleted.AddUObject(
			this,
			&ASlashTitleGameMode::HandleRoomCreateCompleted
		);

	if (TitleWidgetClass) {
		TitleWidget = Cast<USlashTitleWidget>(
			CreateWidget(
				GetWorld(),
				TitleWidgetClass
			)
		);

		if (TitleWidget) {
			TitleWidget->OnJoinButtonClicked.AddUObject(
				this,
				&ASlashTitleGameMode::OnJoinButtonClicked
			);

			TitleWidget->AddToViewport();
		}
	}
}

void ASlashTitleGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason) {
	USlashOnlineSubsystem* OnlineSubsystem =
		GetGameInstance()->GetSubsystem<USlashOnlineSubsystem>();

	if (OnlineSubsystem && RoomCreateDelegateHandle.IsValid())
	{
		OnlineSubsystem->OnRoomCreateCompleted.Remove(
			RoomCreateDelegateHandle
		);

		RoomCreateDelegateHandle.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

void ASlashTitleGameMode::HandleRoomCreateCompleted(
	bool bWasSuccessful,
	const FString& RoomID
)
{
	if (!bWasSuccessful)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[TitleGameMode] Room creation failed.")
		);

		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[TitleGameMode] Room creation succeeded: %s"),
		*RoomID
	);

	ChangeLevel(FName(TEXT("Lvl_Lobby")), 1.0f);
}

void ASlashTitleGameMode::OnJoinButtonClicked(const FString& RoomID) {

}