#pragma once

#include "CoreMinimal.h"
#include "BSTPuzzleTypes.generated.h"

USTRUCT(BlueprintType)
struct FBSTNode
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    int32 NodeID = INDEX_NONE;

    UPROPERTY(BlueprintReadWrite)
    int32 Val = 0;

    UPROPERTY(BlueprintReadWrite)
    int32 LeftID = INDEX_NONE;

    UPROPERTY(BlueprintReadWrite)
    int32 RightID = INDEX_NONE;

    UPROPERTY(BlueprintReadWrite)
    int32 Lvl = 0;

    UPROPERTY(BlueprintReadWrite)
    bool bFixed = false;
};
