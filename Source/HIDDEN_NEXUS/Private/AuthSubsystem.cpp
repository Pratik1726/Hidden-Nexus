#include "AuthSubsystem.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"

#include "Kismet/GameplayStatics.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"



// INITIALIZE


void UAuthSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] AuthSubsystem INITIALIZED")
    );




    AuthServerURL = TEXT("http://192.168.56.1:8000");

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Auth Server: %s"),
        *AuthServerURL
    );

    bLoggedIn = false;
    bGuest = false;

    CurrentUsername.Empty();
    CurrentPlayerId = -1;
}



// DEINITIALIZE


void UAuthSubsystem::Deinitialize()
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] AuthSubsystem DEINITIALIZED")
    );

    bLoggedIn = false;
    bGuest = false;

    CurrentUsername.Empty();
    CurrentPlayerId = -1;

    Super::Deinitialize();
}



// GET SUBSYSTEM


UAuthSubsystem* UAuthSubsystem::GetAuthSubsystem(
    const UObject* WorldContextObject
)
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] GetAuthSubsystem CALLED")
    );

    if (!WorldContextObject)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] WorldContextObject INVALID")
        );

        return nullptr;
    }

    UGameInstance* GameInstance =
        UGameplayStatics::GetGameInstance(WorldContextObject);

    if (!GameInstance)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] GameInstance INVALID")
        );

        return nullptr;
    }

    UAuthSubsystem* Auth =
        GameInstance->GetSubsystem<UAuthSubsystem>();

    if (!Auth)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] AuthSubsystem INVALID")
        );

        return nullptr;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] AuthSubsystem VALID")
    );

    return Auth;
}



// SET AUTH SERVER URL


void UAuthSubsystem::SetAuthServerURL(
    const FString& NewURL
)
{
    AuthServerURL = NewURL;

    // Remove trailing slash if supplied.
    AuthServerURL.RemoveFromEnd(TEXT("/"));

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Server URL changed to: %s"),
        *AuthServerURL
    );
}



// REGISTER


void UAuthSubsystem::Register(
    const FString& Username,
    const FString& Password
)
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] REGISTER REQUEST")
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Username: %s"),
        *Username
    );

    SendAuthRequest(
        TEXT("/register"),
        Username,
        Password,
        false
    );
}



// LOGIN


void UAuthSubsystem::Login(
    const FString& Username,
    const FString& Password
)
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] LOGIN REQUEST")
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Username: %s"),
        *Username
    );

    SendAuthRequest(
        TEXT("/login"),
        Username,
        Password,
        true
    );
}



// SEND HTTP AUTH REQ


void UAuthSubsystem::SendAuthRequest(
    const FString& Endpoint,
    const FString& Username,
    const FString& Password,
    bool bIsLogin
)
{
    const FString URL = AuthServerURL + Endpoint;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] HTTP POST: %s"),
        *URL
    );



    // Create JSON body


    TSharedPtr<FJsonObject> JsonObject =
        MakeShared<FJsonObject>();

    JsonObject->SetStringField(
        TEXT("username"),
        Username
    );

    JsonObject->SetStringField(
        TEXT("password"),
        Password
    );


    FString RequestBody;

    TSharedRef<TJsonWriter<>> Writer =
        TJsonWriterFactory<>::Create(
            &RequestBody
        );

    FJsonSerializer::Serialize(
        JsonObject.ToSharedRef(),
        Writer
    );



    // Create HTTP request


    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
        FHttpModule::Get().CreateRequest();

    Request->SetURL(URL);

    Request->SetVerb(TEXT("POST"));

    Request->SetHeader(
        TEXT("Content-Type"),
        TEXT("application/json")
    );

    Request->SetHeader(
        TEXT("Accept"),
        TEXT("application/json")
    );

    Request->SetContentAsString(RequestBody);



    // Response callback


    Request->OnProcessRequestComplete().BindUObject(
        this,
        &UAuthSubsystem::HandleAuthResponse,
        bIsLogin
    );



    // Send


    if (!Request->ProcessRequest())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] Failed to start HTTP request")
        );

        BroadcastAuthResult(
            EAuthResult::ServerUnavailable,
            TEXT("Could not start authentication request.")
        );
    }
}



// HANDLE HTTP RESPONSE


void UAuthSubsystem::HandleAuthResponse(
  
    FHttpRequestPtr Request,
    FHttpResponsePtr Response,
    bool bWasSuccessful,
    bool bIsLogin
)
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] HTTP RESPONSE RECEIVED")
    );



    // Network failure


    if (!bWasSuccessful || !Response.IsValid())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] Server unavailable")
        );

        BroadcastAuthResult(
            EAuthResult::ServerUnavailable,
            TEXT("Authentication server unavailable.")
        );

        return;
    }


    const int32 StatusCode =
        Response->GetResponseCode();

    const FString ResponseString =
        Response->GetContentAsString();


    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] HTTP Status: %d"),
        StatusCode
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Response: %s"),
        *ResponseString
    );
    


    // Parse JSON


    TSharedPtr<FJsonObject> JsonResponse;

    TSharedRef<TJsonReader<>> Reader =
        TJsonReaderFactory<>::Create(ResponseString);

    if (!FJsonSerializer::Deserialize(
        Reader,
        JsonResponse
    ) || !JsonResponse.IsValid())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[HiddenNexus][AUTH] Invalid JSON response")
        );

        BroadcastAuthResult(
            EAuthResult::DatabaseError,
            TEXT("Invalid response from authentication server.")
        );

        return;
    }



    // Read response


    bool bSuccess = false;

    JsonResponse->TryGetBoolField(
        TEXT("success"),
        bSuccess
    );


    FString Message;

    JsonResponse->TryGetStringField(
        TEXT("message"),
        Message
    );



    // SUCCESS


    if (bSuccess)
    {
        FString Username;

        JsonResponse->TryGetStringField(
            TEXT("username"),
            Username
        );


        int32 PlayerID = -1;

        if (JsonResponse->HasField(TEXT("player_id")))
        {
            PlayerID =
                JsonResponse->GetIntegerField(
                    TEXT("player_id")
                );
        }

// Store authenticated session
     

        bLoggedIn = true;
        bGuest = false;

        CurrentUsername = Username;
        CurrentPlayerId = PlayerID;


        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[HiddenNexus][AUTH] AUTHENTICATION SUCCESS")
        );

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[HiddenNexus][AUTH] Player ID: %d"),
            CurrentPlayerId
        );

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[HiddenNexus][AUTH] Username: %s"),
            *CurrentUsername
        );


        BroadcastAuthResult(
            EAuthResult::Success,
            Message
        );

        return;
    }



    // FAILURE


    EAuthResult Result =
        EAuthResult::DatabaseError;


    if (Message.Contains(
        TEXT("already exists"),
        ESearchCase::IgnoreCase
    ))
    {
        Result = EAuthResult::UsernameTaken;
    }
    else if (Message.Contains(
        TEXT("Username must"),
        ESearchCase::IgnoreCase
    ))
    {
        Result = EAuthResult::InvalidUsername;
    }
    else if (Message.Contains(
        TEXT("Password must"),
        ESearchCase::IgnoreCase
    ))
    {
        Result = EAuthResult::InvalidPassword;
    }
    else if (Message.Contains(
        TEXT("Database error"),
        ESearchCase::IgnoreCase
    ))
    {
        Result = EAuthResult::DatabaseError;
    }
    else if (bIsLogin)
    {
        Result = EAuthResult::WrongCredentials;
    }


    UE_LOG(
        LogTemp,
        Error,
        TEXT("[HiddenNexus][AUTH] AUTHENTICATION FAILED: %s"),
        *Message
    );


    BroadcastAuthResult(
        Result,
        Message
    );
}



// BROADCAST RESULT


void UAuthSubsystem::BroadcastAuthResult(
    EAuthResult Result,
    const FString& Message
)
{
    OnAuthResult.Broadcast(
        Result,
        Message
    );
}



// GUEST LOGIN


void UAuthSubsystem::LoginAsGuest(
    const FString& GuestName
)
{
    bLoggedIn = true;
    bGuest = true;

    CurrentUsername = GuestName;

    CurrentPlayerId = -1;


    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Guest login: %s"),
        *GuestName
    );


    BroadcastAuthResult(
        EAuthResult::Success,
        TEXT("Guest login successful.")
    );
}



// LOGOUT


void UAuthSubsystem::Logout()
{
    bLoggedIn = false;
    bGuest = false;

    CurrentUsername.Empty();

    CurrentPlayerId = -1;


    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[HiddenNexus][AUTH] Logged out")
    );
}



// AUTH RESULT → TEXT


FText UAuthSubsystem::AuthResultToText(
    EAuthResult Result
)
{
    switch (Result)
    {
    case EAuthResult::Success:
        return FText::FromString(TEXT("Success"));

    case EAuthResult::InvalidUsername:
        return FText::FromString(TEXT("Invalid username."));

    case EAuthResult::InvalidPassword:
        return FText::FromString(TEXT("Invalid password."));

    case EAuthResult::UsernameTaken:
        return FText::FromString(TEXT("Username already exists."));

    case EAuthResult::WrongCredentials:
        return FText::FromString(TEXT("Invalid username or password."));

    case EAuthResult::DatabaseError:
        return FText::FromString(TEXT("Database error."));

    case EAuthResult::ServerUnavailable:
        return FText::FromString(TEXT("Authentication server unavailable."));

    default:
        return FText::FromString(TEXT("Unknown authentication result."));
    }
}








