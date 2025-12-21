// MacaoDeckTheme.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MacaoMaster/MacaoTypes/MacaoTypes.h" 
#include "MacaoDeckTheme.generated.h"


USTRUCT(BlueprintType)
struct FSuitCollection
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TMap<ECardRank, UTexture2D*> RankTextures;
};


UCLASS(BlueprintType)
class MACAOMASTER_API UMacaoDeckTheme : public UDataAsset
{
    GENERATED_BODY()

public:

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art")
    TMap<ECardSuit, FSuitCollection> CardLibrary;


    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art")
    UTexture2D* CardBackTexture;

    UFUNCTION(BlueprintCallable, Category = "Macao Art")
    UTexture2D* GetTextureForCard(FMacaoCardData CardData)
    {
        if (CardData.Suit == ECardSuit::NoSee)
        {
            return CardBackTexture;
        }

        if (CardLibrary.Contains(CardData.Suit))
        {
            FSuitCollection& Collection = CardLibrary[CardData.Suit];

            if (Collection.RankTextures.Contains(CardData.Rank))
            {
                return Collection.RankTextures[CardData.Rank];
            }
        }

        return CardBackTexture;
    }
};