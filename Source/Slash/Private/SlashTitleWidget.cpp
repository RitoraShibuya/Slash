// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashTitleWidget.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "SlashOnlineSubsystem.h"

void USlashTitleWidget::NativeOnInitialized() {
	Super::NativeOnInitialized();

	JoinButton->OnClicked.AddDynamic(this, &USlashTitleWidget::JoinButtonClicked);
	ExitButton->OnClicked.AddDynamic(this, &USlashTitleWidget::ExitButtonClicked);
}

void USlashTitleWidget::JoinButtonClicked() {
	OnJoinButtonClicked.Broadcast(RoomIDTextBox->GetText().ToString());
}

void USlashTitleWidget::ExitButtonClicked() {
	USlashOnlineSubsystem* Subsystem = GetGameInstance()->GetSubsystem<USlashOnlineSubsystem>();
	if (Subsystem) {
		Subsystem->DestroyRoom();
	}
}