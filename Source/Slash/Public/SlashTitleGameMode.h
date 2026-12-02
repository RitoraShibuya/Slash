// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SlashGameModeBase.h"
#include "SlashTitleGameMode.generated.h"

class USlashOnlineSubsystem;
class UUserWidget;
class USlashTitleWidget;
/**
 * 
 */
UCLASS()
class SLASH_API ASlashTitleGameMode : public ASlashGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleRoomCreateCompleted(
		bool bWasSuccessful,
		const FString& RoomID
	);

	void OnJoinButtonClicked(const FString& RoomID);
private:
	UPROPERTY(EditDefaultsOnly, Category = "Slash")
	TSubclassOf<UUserWidget> TitleWidgetClass;

	FDelegateHandle RoomCreateDelegateHandle;

	USlashTitleWidget* TitleWidget;
};
