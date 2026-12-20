#pragma once

#include "CoreMinimal.h"

class FJsonObject;

// All lookups run on the game thread. We localize presentation only, leaving
// map identifiers, edition text, source offsets and save keys untouched.
namespace RubyLex
{
    bool Install(const TSharedPtr<FJsonObject>& Terms);
    void SetEnglish(bool bActive);
    void Register(const FString& Original,const FString& Target);
    bool English();
    FString Name(const FString& Original);
    FString Text(const FString& Original);
    FString EnglishText(const FString& Original);
    void Split(const FString& Value,double W,int32 MaxRows,int32& Size,TArray<FString>& Lines);
}

