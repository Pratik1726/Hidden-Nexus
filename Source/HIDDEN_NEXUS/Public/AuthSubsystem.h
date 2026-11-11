#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "AuthSubsystem.generated.h"



// AUTH RESULT


UENUM(BlueprintType)
enum class EAuthResult : uint8
{
    Success,
    InvalidUsername,
    InvalidPassword,
    UsernameTaken,
    WrongCredentials,
    DatabaseError,
    ServerUnavailable
};





// AUTH RESULT DELEGATE


DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnAuthResult,
    EAuthResult, Result,
    FString, Message
);


// AUTH SUBSYSTEM


UCLASS(BlueprintType, Blueprintable)
class HIDDEN_NEXUS_API UAuthSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:

   
    // SUBSYSTEM LIFECYCLE
   

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;


   
    // GET SUBSYSTEM
   

    UFUNCTION(BlueprintPure, Category = "Auth",
        meta = (WorldContext = "WorldContextObject"))
    static UAuthSubsystem* GetAuthSubsystem(
        const UObject* WorldContextObject
    );


   
    // AUTH SERVER
   

    UFUNCTION(BlueprintCallable, Category = "Auth")
    void Register(
        const FString& Username,
        const FString& Password
    );

    UFUNCTION(BlueprintCallable, Category = "Auth")
    void Login(
        const FString& Username,
        const FString& Password
    );


   
    // GUEST
   

    UFUNCTION(BlueprintCallable, Category = "Auth")
    void LoginAsGuest(
        const FString& GuestName
    );


   
    // LOGOUT
   

    UFUNCTION(BlueprintCallable, Category = "Auth")
    void Logout();


   
    // SESSION STATE
   

    UFUNCTION(BlueprintPure, Category = "Auth")
    bool IsLoggedIn() const
    {
        return bLoggedIn;
    }

    UFUNCTION(BlueprintPure, Category = "Auth")
    bool IsGuest() const
    {
        return bGuest;
    }

    UFUNCTION(BlueprintPure, Category = "Auth")
    FString GetCurrentUsername() const
    {
        return CurrentUsername;
    }

    UFUNCTION(BlueprintPure, Category = "Auth")
    int32 GetCurrentPlayerId() const
    {
        return CurrentPlayerId;
    }


   
    // AUTH SERVER URL
   

    UFUNCTION(BlueprintCallable, Category = "Auth|Server")
    void SetAuthServerURL(
        const FString& NewURL
    );

    UFUNCTION(BlueprintPure, Category = "Auth|Server")
    FString GetAuthServerURL() const
    {
        return AuthServerURL;
    }


   
    // AUTH RESULT TEXT
   

    UFUNCTION(BlueprintPure, Category = "Auth")
    static FText AuthResultToText(
        EAuthResult Result
    );


   
    // BLUEPRINT EVENT
   

    UPROPERTY(BlueprintAssignable, Category = "Auth")
    FOnAuthResult OnAuthResult;


   
private:

   
    // HTTP
   

    void SendAuthRequest(
        const FString& Endpoint,
        const FString& Username,
        const FString& Password,
        bool bIsLogin
    );


   
    // HTTP RESPONSE
   

    void HandleAuthResponse(
    
        FHttpRequestPtr Request,
        FHttpResponsePtr Response,
        bool bWasSuccessful,
        bool bIsLogin
    );


   
    // RESULT
   

    void BroadcastAuthResult(
        EAuthResult Result,
        const FString& Message
    );


private:

   
    // AUTH SERVER
   

    FString AuthServerURL;


   
    // CURRENT SESSION
   

    bool bLoggedIn = false;

    bool bGuest = false;

    FString CurrentUsername;

    int32 CurrentPlayerId = -1;
};