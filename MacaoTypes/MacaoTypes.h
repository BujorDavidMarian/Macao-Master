// MacaoTypes.h 

#pragma once

#include "CoreMinimal.h"
#include "MacaoTypes.generated.h"

// 1. CULORILE
UENUM(BlueprintType)
enum class ECardSuit : uint8
{
    None = 0    UMETA(DisplayName = "None"), 
    Hearts      UMETA(DisplayName = "Rosie"),
    Diamonds    UMETA(DisplayName = "Romb"),
    Clubs       UMETA(DisplayName = "Trefla"),
    Spades      UMETA(DisplayName = "Neagra"),
    Joker       UMETA(DisplayName = "Joker"),
    Arcana      UMETA(DisplayName = "Dark Arcana"),
    NoSee       UMETA(DisplayName = "?")
};

// 2. VALORILE 
UENUM(BlueprintType)
enum class ECardRank : uint8
{
    None = 0    UMETA(Hidden), 
    Two = 2     UMETA(DisplayName = "Two"),
    Three, Four, Five, Six, Seven, Eight, Nine, Ten,
    Jack = 11   UMETA(DisplayName = "Valet"),
    Queen = 12  UMETA(DisplayName = "Dama"),
    King = 13   UMETA(DisplayName = "Popa"),
    Ace = 14    UMETA(DisplayName = "As"),

    Knight = 20     UMETA(DisplayName = "The Knight"),  
    Bishop = 21     UMETA(DisplayName = "The Bishop"),  
    BlindMonk = 22  UMETA(DisplayName = "The Blind Monk"),          

    Joker = 25      UMETA(DisplayName = "Joker")
};

//3. GAME STATE
UENUM(BlueprintType)
enum class EMacaoGameState : uint8
{
    Normal      UMETA(DisplayName = "Normal"),
    DuelMode    UMETA(DisplayName = "Duel (Knight)"),
    BlindFate   UMETA(DisplayName = "Blind Fate (Monk)"),
    Necromancy  UMETA(DisplayName = "Necromancy (Bishop)"),
};

//4. LobbbyMode
UENUM(BlueprintType)
enum class EMacaoLobbyMode : uint8
{
    Classic  UMETA(DisplayName = "Classic (No Specials)"),
    Chaos    UMETA(DisplayName = "Chaos (Full Content)")
};

// 5. STRUCTURA CARTE
USTRUCT(BlueprintType)
struct FMacaoCardData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ECardSuit Suit;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ECardRank Rank;

    UPROPERTY(BlueprintReadOnly)
    int32 UniqueID;

    // Constructor Default - Acum e safe pentru ca None = 0
    FMacaoCardData()
        : Suit(ECardSuit::None), Rank(ECardRank::None), UniqueID(-1) {
    }

    FMacaoCardData(ECardSuit InSuit, ECardRank InRank, int32 InID = -1)
        : Suit(InSuit), Rank(InRank), UniqueID(InID) {
    }

    bool operator==(const FMacaoCardData& Other) const
    {
        return Suit == Other.Suit && Rank == Other.Rank && UniqueID == Other.UniqueID;
    }
};