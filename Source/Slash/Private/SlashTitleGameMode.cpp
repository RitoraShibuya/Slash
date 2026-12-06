// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashTitleGameMode.h"
#include "SlashOnlineSubsystem.h"
#include "Engine/World.h"
#include "SlashTitleWidget.h"

void ASlashTitleGameMode::BeginPlay() {
	Super::BeginPlay();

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
	Super::EndPlay(EndPlayReason);
}

void ASlashTitleGameMode::OnJoinButtonClicked(const FString& RoomID) {
	USlashOnlineSubsystem* OnlineSubsystem = GetGameInstance()->GetSubsystem<USlashOnlineSubsystem>();
	if (!OnlineSubsystem) {
		return;
	}
	OnlineSubsystem->FindRoom(RoomID);
}