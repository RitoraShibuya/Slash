// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashOnlineSubsystem.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "SlashLevelSubsystem.h"

void USlashOnlineSubsystem::Initialize(
	FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	//UE_LOG(LogTemp, Log,TEXT("[SlashOnline] Initializing"));

	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (!OnlineSubsystem)
	{
		return;
	}

	//UE_LOG(LogTemp, Log,TEXT("[SlashOnline] Subsystem: %s"), *OnlineSubsystem->GetSubsystemName().ToString());

	IdentityInterface = OnlineSubsystem->GetIdentityInterface();

	if (!IdentityInterface.IsValid())
	{
		return;
	}

	LoginCompleteDelegateHandle =
		IdentityInterface->AddOnLoginCompleteDelegate_Handle(
			0,
			FOnLoginCompleteDelegate::CreateUObject(
				this,
				&USlashOnlineSubsystem::OnLoginComplete
			)
		);

	StartLogin();
}

void USlashOnlineSubsystem::Deinitialize()
{

	if (IdentityInterface.IsValid() && LoginCompleteDelegateHandle.IsValid())
	{
		IdentityInterface->ClearOnLoginCompleteDelegate_Handle(
			0,
			LoginCompleteDelegateHandle
		);
	}

	if (SessionInterface.IsValid())
	{
		if (CreateSessionCompleteHandle.IsValid())
		{
			SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(
				CreateSessionCompleteHandle
			);
		}

		if (FindSessionsCompleteHandle.IsValid())
		{
			SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(
				FindSessionsCompleteHandle
			);
		}

		if (JoinSessionCompleteHandle.IsValid())
		{
			SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(
				JoinSessionCompleteHandle
			);
		}

		if (DestroySessionCompleteHandle.IsValid())
		{
			SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(
				DestroySessionCompleteHandle
			);
		}
	}

	CreateSessionCompleteHandle.Reset();
	FindSessionsCompleteHandle.Reset();
	JoinSessionCompleteHandle.Reset();
	DestroySessionCompleteHandle.Reset();

	SessionSearch.Reset();

	IdentityInterface.Reset();
	SessionInterface.Reset();

	Super::Deinitialize();
}

void USlashOnlineSubsystem::StartLogin()
{
	if (!IdentityInterface.IsValid())
	{
		//UE_LOG(LogTemp, Error,TEXT("[SlashOnline] IdentityInterface invalid"));
		return;
	}

	if (bLoginRequestInProgress)
	{
		return;
	}

	if (IdentityInterface->GetLoginStatus(0) ==
		ELoginStatus::LoggedIn)
	{
		bIsLoggedIn = true;
		return;
	}

	//UE_LOG(LogTemp, Warning,TEXT("[SlashOnline] CommandLine: %s"),FCommandLine::Get());

	bLoginRequestInProgress = true;

	//UE_LOG(LogTemp, Warning,TEXT("[SlashOnline] Starting AutoLogin"));

	const bool bStarted = IdentityInterface->AutoLogin(0);

	//UE_LOG(LogTemp, Warning,TEXT("[SlashOnline] AutoLogin Started: %s"),bStarted ? TEXT("true") : TEXT("false"));

	if (!bStarted)
	{
		bLoginRequestInProgress = false;

		//UE_LOG(LogTemp, Error,TEXT("[SlashOnline] AutoLogin could not start"));
	}
}

void USlashOnlineSubsystem::CreateRoom(const FString& RoomID) 
{
	if (CreateSessionCompleteHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SlashOnline] CreateSession is already running."));
		return;
	}

	if (!IsValidRoomID(RoomID)) {
		return;
	}


	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (!OnlineSubsystem) {
		return;
	}


	SessionInterface = OnlineSubsystem->GetSessionInterface();

	if (!SessionInterface.IsValid()) {
		return;
	}

	const FName SessionName = FName(TEXT("GameSession"));

	if (SessionInterface->GetNamedSession(SessionName)) {
		return;
	}

	CurrentRoomID = RoomID;

	FOnlineSessionSettings SessionSettings;

	SessionSettings.bIsLANMatch = false;
	SessionSettings.bShouldAdvertise = true;
	SessionSettings.bAllowJoinInProgress = true;
	SessionSettings.bUsesPresence = true;
	SessionSettings.bAllowJoinViaPresence = true;
	SessionSettings.bAllowInvites = true;
	SessionSettings.bUseLobbiesIfAvailable = true;

	SessionSettings.NumPublicConnections = 4;
	SessionSettings.NumPrivateConnections = 0;

	SessionSettings.Set(
		FName(TEXT("ROOM_ID")),
		RoomID,
		EOnlineDataAdvertisementType::ViaOnlineService
	);

	CreateSessionCompleteHandle =
		SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
			FOnCreateSessionCompleteDelegate::CreateUObject(
				this,
				&USlashOnlineSubsystem::OnCreateSessionComplete
			)
		);
	if (!SessionInterface->CreateSession(0, SessionName, SessionSettings)) {
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(
			CreateSessionCompleteHandle
		);
		CreateSessionCompleteHandle.Reset();
		CurrentRoomID.Empty();
		return;
	}
}

void USlashOnlineSubsystem::FindRoom(const FString& RoomID) {
	if (!IsValidRoomID(RoomID))
	{
		UE_LOG(LogTemp, Error, TEXT("[SlashOnline] Invalid RoomID: %s"), *RoomID);
		return;
	}

	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();

	if (!OnlineSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[SlashOnline] OnlineSubsystem is invalid."));
		return;
	}

	IdentityInterface = OnlineSubsystem->GetIdentityInterface();

	if (!IdentityInterface.IsValid() ||
		IdentityInterface->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		UE_LOG(LogTemp, Error, TEXT("[SlashOnline] User is not logged in."));
		return;
	}

	SessionInterface = OnlineSubsystem->GetSessionInterface();

	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[SlashOnline] SessionInterface is invalid."));
		return;
	}

	if (FindSessionsCompleteHandle.IsValid() ||
		SessionSearch.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SlashOnline] Session search is already running."));
		return;
	}

	SearchingRoomID = RoomID;

	SessionSearch = MakeShared<FOnlineSessionSearch>();

	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;

	SessionSearch->QuerySettings.Set(
		SEARCH_LOBBIES,
		true,
		EOnlineComparisonOp::Equals
	);

	SessionSearch->QuerySettings.Set(
		FName(TEXT("ROOM_ID")),
		RoomID,
		EOnlineComparisonOp::Equals
	);

	FindSessionsCompleteHandle =
		SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(
			FOnFindSessionsCompleteDelegate::CreateUObject(
				this,
				&USlashOnlineSubsystem::OnFindSessionsComplete
			)
		);

	const bool bStarted = SessionInterface->FindSessions(
		0,
		SessionSearch.ToSharedRef()
	);

	if (!bStarted)
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(
			FindSessionsCompleteHandle
		);

		FindSessionsCompleteHandle.Reset();
		SessionSearch.Reset();
		SearchingRoomID.Empty();

		UE_LOG(LogTemp, Error, TEXT("[SlashOnline] FindSessions request failed."));
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[SlashOnline] FindSessions requested. RoomID: %s"),
		*SearchingRoomID
	);

}

void USlashOnlineSubsystem::JoinRoom(
	const FOnlineSessionSearchResult& SearchResult
)
{
	if (JoinSessionCompleteHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SlashOnline] JoinSession is already running."));
		return;
	}

	if (!SessionInterface.IsValid())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] SessionInterface is invalid.")
		);
		return;
	}

	const FName SessionName(TEXT("GameSession"));

	/*if (SessionInterface->GetNamedSession(SessionName))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[SlashOnline] GameSession already exists.")
		);
		return;
	}*/

	if (JoinSessionCompleteHandle.IsValid())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[SlashOnline] JoinSession is already in progress.")
		);
		return;
	}

	JoinSessionCompleteHandle =
		SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(
			FOnJoinSessionCompleteDelegate::CreateUObject(
				this,
				&USlashOnlineSubsystem::OnJoinSessionComplete
			)
		);

	const bool bStarted = SessionInterface->JoinSession(
		0,
		SessionName,
		SearchResult
	);

	if (!bStarted)
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(
			JoinSessionCompleteHandle
		);

		JoinSessionCompleteHandle.Reset();

		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] JoinSession request failed.")
		);

		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[SlashOnline] JoinSession requested.")
	);
}

void USlashOnlineSubsystem::DestroyRoom()
{
	if (!SessionInterface.IsValid())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] Session failed.")
		);
		return;
	}

	if (DestroySessionCompleteHandle.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SlashOnline] DestroySession is already running."));
		return;
	}

	const FName SessionName(TEXT("GameSession"));

	if (!SessionInterface->GetNamedSession(SessionName))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] Destroy Game Session failed.")
		);
		return;
	}

	DestroySessionCompleteHandle =
		SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(
				this,
				&USlashOnlineSubsystem::OnDestroySessionComplete
			)
		);

	if (!SessionInterface->DestroySession(SessionName))
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(
			DestroySessionCompleteHandle
		);

		DestroySessionCompleteHandle.Reset();

		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] DestroySession request failed.")
		);

		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[SlashOnline] DestroySession requested.")
	);
}

void USlashOnlineSubsystem::OnLoginComplete(
	int32 LocalUserNum,
	bool bWasSuccessful,
	const FUniqueNetId& UserId,
	const FString& Error)
{
	bLoginRequestInProgress = false;
	bIsLoggedIn = bWasSuccessful;

	/* if (bWasSuccessful)
	 {
		 UE_LOG(LogTemp, Log,
			 TEXT("[SlashOnline] Login Success: %s"),
			 *UserId.ToString());
	 }
	 else
	 {
		 UE_LOG(LogTemp, Error,
			 TEXT("[SlashOnline] Login Failed: %s"),
			 *Error);
	 }*/
}

bool USlashOnlineSubsystem::IsValidRoomID(const FString& RoomID) {
	if (RoomID.Len() != 4) {
		return false;
	}

	for (const TCHAR Character : RoomID)
	{
		if (!(Character >= TEXT('0') && Character <= TEXT('9'))) {
			return false;
		}
	}

	return true;
}

void USlashOnlineSubsystem::OnCreateSessionComplete(
	FName SessionName,
	bool bWasSuccessful
) {
	if (SessionInterface.IsValid()) {
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(
			CreateSessionCompleteHandle
		);
	}

	CreateSessionCompleteHandle.Reset();

	if (!bWasSuccessful)
	{
		CurrentRoomID.Empty();

		OnRoomCreateCompleted.Broadcast(
			false,
			FString()
		);

		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[SlashOnline]RoomID:%s"), *CurrentRoomID);

	OnRoomCreateCompleted.Broadcast(
		true,
		CurrentRoomID
	);

	USlashLevelSubsystem* LevelSubsystem = GetGameInstance()->GetSubsystem<USlashLevelSubsystem>();

	if (!LevelSubsystem)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[SlashOnline] LevelSubsystem is invalid."));
		return;
	}

	LevelSubsystem->ChangeLevelServer(TEXT("Lvl_Lobby"),1.0f);
}

void USlashOnlineSubsystem::OnFindSessionsComplete(
	bool bWasSuccessful
)
{
	const FString RequestedRoomID = SearchingRoomID;

	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(
			FindSessionsCompleteHandle
		);
	}

	FindSessionsCompleteHandle.Reset();

	if (!bWasSuccessful || !SessionSearch.IsValid())
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] Session search failed.")
		);

		SessionSearch.Reset();
		SearchingRoomID.Empty();
		return;
	}

	FOnlineSessionSearchResult MatchingResult;
	bool bFoundMatchingRoom = false;

	for (const FOnlineSessionSearchResult& SearchResult :
		SessionSearch->SearchResults)
	{
		FString FoundRoomID;

		const bool bHasRoomID =
			SearchResult.Session.SessionSettings.Get(
				FName(TEXT("ROOM_ID")),
				FoundRoomID
			);

		if (!bHasRoomID)
		{
			continue;
		}

		if (FoundRoomID == RequestedRoomID)
		{
			MatchingResult = SearchResult;
			bFoundMatchingRoom = true;
			break;
		}
	}

	SessionSearch.Reset();
	SearchingRoomID.Empty();

	if (bFoundMatchingRoom)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("[SlashOnline] Matching room found. Joining: %s"),
			*RequestedRoomID
		);

		JoinRoom(MatchingResult);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("[SlashOnline] Room not found. Creating: %s"),
			*RequestedRoomID
		);

		CreateRoom(RequestedRoomID);
	}
}
void USlashOnlineSubsystem::OnJoinSessionComplete(
	FName SessionName,
	EOnJoinSessionCompleteResult::Type Result
)
{
	if (SessionInterface.IsValid() &&
		JoinSessionCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(
			JoinSessionCompleteHandle
		);
	}

	JoinSessionCompleteHandle.Reset();

	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] JoinSession failed.")
		);
		return;
	}

	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Error,
			TEXT("[SlashOnline] SessionInterface is invalid."));
		return;
	}

	FString ConnectString;

	if (!SessionInterface->GetResolvedConnectString(
		SessionName,
		ConnectString))
	{
		UE_LOG(LogTemp, Error,
			TEXT("[SlashOnline] Failed to resolve connect string."));

		DestroyRoom();
		return;
	}

	USlashLevelSubsystem* LevelSubsystem = GetGameInstance()->GetSubsystem<USlashLevelSubsystem>();

	if (!LevelSubsystem)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[SlashOnline] LevelSubsystem is invalid."));
		return;
	}

	LevelSubsystem->ChangeLevelClient(ConnectString, 1.0f);
}

void USlashOnlineSubsystem::OnDestroySessionComplete(
	FName SessionName,
	bool bWasSuccessful
)
{
	if (SessionInterface.IsValid() &&
		DestroySessionCompleteHandle.IsValid())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(
			DestroySessionCompleteHandle
		);
	}

	DestroySessionCompleteHandle.Reset();

	if (bWasSuccessful)
	{
		UE_LOG(
			LogTemp,
			Log,
			TEXT("[SlashOnline] DestroySession completed: true")
		);

		CurrentRoomID.Empty();
	}
	else
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("[SlashOnline] DestroySession completed: false")
		);
	}
}