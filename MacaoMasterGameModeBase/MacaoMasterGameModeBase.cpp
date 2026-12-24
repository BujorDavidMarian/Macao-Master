// Fill out your copyright notice in the Description page of Project Settings.


#include "MacaoMaster/MacaoMasterGameModeBase/MacaoMasterGameModeBase.h"
#include "MacaoMaster/MacaoMonitorSpawnPoint/MacaoMonitorSpawnPoint.h"
#include "MacaoMaster/MacaoTablePile/MacaoTablePile.h"
#include "MacaoMaster/MacaoPlayerController/MacaoPlayerController.h"
#include "MacaoMaster/MacaoCharacter/MacaoCharacter.h"
#include "GameFramework/GameStateBase.h" 
#include "MacaoMaster/MacaoPlayerState/MacaoPlayerState.h"  
#include "MacaoMaster/MacaoGameState/MacaoGameState.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "EngineUtils.h"             

AMacaoMasterGameModeBase::AMacaoMasterGameModeBase()
{
    bGameHasStarted = false;

    bRoundInProgress = false;

    bUseSeamlessTravel = true;
}

void AMacaoMasterGameModeBase::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);

    bGameHasStarted = false;
    bRoundInProgress = false;
    NextSeatIndex = 0;

    if (UGameInstance* GI = GetGameInstance())
    {
        if (FProperty* Property = GI->GetClass()->FindPropertyByName(FName("TargetPlayerCount")))
        {
            if (FIntProperty* IntProp = CastField<FIntProperty>(Property))
            {
                this->PlayersToWaitFor = IntProp->GetPropertyValue_InContainer(GI);

                UE_LOG(LogTemp, Error, TEXT("DEBUG: InitGame - Am preluat din GI variabila TargetPlayerCount: %d"), PlayersToWaitFor);
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("DEBUG: InitGame - Nu am gasit proprietatea 'TargetPlayerCount' in GameInstance!"));
        }
    }
}

void AMacaoMasterGameModeBase::HandleSeamlessTravelPlayer(AController*& C)
{
    Super::HandleSeamlessTravelPlayer(C);

    UE_LOG(LogTemp, Error, TEXT("!!! SEAMLESS TRAVEL PLAYER ARRIVED: %s !!!"), *C->GetName());

    if (!bGameHasStarted && GameState)
    {
        int32 CurrentCount = GameState->PlayerArray.Num();
        UE_LOG(LogTemp, Warning, TEXT("CHECK: %d / %d jucatori prezenti"), CurrentCount, PlayersToWaitFor);

        if (CurrentCount >= PlayersToWaitFor && PlayersToWaitFor > 0)
        {
            UE_LOG(LogTemp, Error, TEXT("CONDITIE INDEPLINITA IN HANDLE TRAVEL! Pornim jocul."));
            bGameHasStarted = true;
            GetWorldTimerManager().SetTimer(TimerHandle_StartGame, this, &AMacaoMasterGameModeBase::StartGameDelayed, 1.0f, false);
        }
    }
}

void AMacaoMasterGameModeBase::BeginPlay()
{
    bGameHasStarted = false;

    bRoundInProgress = false;

    Super::BeginPlay();

    InitializeDeck();

    ShuffleDeck();

    DebugPrintDeck();
}

bool IsBannedStartCard(const FMacaoCardData& Card)
{
    if (Card.Rank == ECardRank::Joker) return true;
    if (Card.Rank == ECardRank::Knight) return true;
    if (Card.Rank == ECardRank::Bishop) return true;
    if (Card.Rank == ECardRank::BlindMonk) return true;

    if (Card.Rank == ECardRank::Two || Card.Rank == ECardRank::Three || Card.Rank == ECardRank::Four) return true;

    return false; 
}

void AMacaoMasterGameModeBase::PostLogin(APlayerController* NewPlayer)
{

    UE_LOG(LogTemp, Error, TEXT("!!! POSTLOGIN START !!!"));

    Super::PostLogin(NewPlayer);

    if (AMacaoPlayerState* PS = NewPlayer->GetPlayerState<AMacaoPlayerState>())
    {
        PS->SeatIndex = NextSeatIndex;
        NextSeatIndex++;
        PS->OnPlayerFinishedHandDelegate.AddUniqueDynamic(this, &AMacaoMasterGameModeBase::OnPlayerFinishedCards);
    }


    int32 CountInArray = (GameState) ? GameState->PlayerArray.Num() : 0;
    UE_LOG(LogTemp, Warning, TEXT("CHECK: bGameHasStarted=%s | Count=%d | Target=%d"),
        bGameHasStarted ? TEXT("TRUE") : TEXT("FALSE"), CountInArray, PlayersToWaitFor);

    if (bGameHasStarted) return;

    if (CountInArray >= PlayersToWaitFor && PlayersToWaitFor > 0)
    {
        UE_LOG(LogTemp, Error, TEXT("CONDITIE OK! Pornim StartGameDelayed peste 1 secunda."));
        bGameHasStarted = true;
        GetWorldTimerManager().SetTimer(TimerHandle_StartGame, this, &AMacaoMasterGameModeBase::StartGameDelayed, 1.0f, false);
    }
}

void AMacaoMasterGameModeBase::StartGameDelayed()
{
    UE_LOG(LogTemp, Error, TEXT("--- START JOC (Dupa Delay) ---"));
    DealInitialCards();
}

void AMacaoMasterGameModeBase::InitializeDeck()
{
    DrawPile.Empty();
    DiscardPile.Empty();
    int32 ID_Counter = 0;

    bool bIsChaosMode = false;
    if (AMacaoGameState* MyGS = GetGameState<AMacaoGameState>())
    {
        if (MyGS->SelectedLobbyMode == EMacaoLobbyMode::Chaos)
        {
            bIsChaosMode = true;
        }
    }

    const TArray<ECardSuit> Suits = { ECardSuit::Hearts, ECardSuit::Diamonds, ECardSuit::Clubs, ECardSuit::Spades };

    for (const ECardSuit CurrentSuit : Suits)
    {
        for (int32 RankVal = 2; RankVal <= 14; RankVal++)
        {
            ECardRank CurrentRank = static_cast<ECardRank>(RankVal);

            FMacaoCardData NewCard(CurrentSuit, CurrentRank, ID_Counter++);
            DrawPile.Add(NewCard);
        }
    }

    //DrawPile.Add(FMacaoCardData(ECardSuit::Hearts, ECardRank::Joker, ID_Counter++));
    //DrawPile.Add(FMacaoCardData(ECardSuit::Spades, ECardRank::Joker, ID_Counter++));

    if (bIsChaosMode)
    {
        DrawPile.Add(FMacaoCardData(ECardSuit::Arcana, ECardRank::Knight, ID_Counter++));
        DrawPile.Add(FMacaoCardData(ECardSuit::Arcana, ECardRank::Bishop, ID_Counter++));
        DrawPile.Add(FMacaoCardData(ECardSuit::Arcana, ECardRank::BlindMonk, ID_Counter++));

        UE_LOG(LogTemp, Warning, TEXT("Mod CHAOS activat: S-au adaugat cartile Arcana!"));
    }

    UE_LOG(LogTemp, Warning, TEXT("MacaoMaster: Pachet initializat cu %d carti."), DrawPile.Num());
}

void AMacaoMasterGameModeBase::ShuffleDeck()
{
    if (DrawPile.Num() == 0) return;

    int32 LastIndex = DrawPile.Num() - 1;
    for (int32 i = LastIndex; i > 0; --i)
    {
        int32 IndexToSwap = FMath::RandRange(0, i);
        if (i != IndexToSwap)
        {
            DrawPile.Swap(i, IndexToSwap);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("MacaoMaster: Pachet amestecat!"));
}

void AMacaoMasterGameModeBase::DebugPrintDeck()
{
    UE_LOG(LogTemp, Display, TEXT("--- TOP 5 CARDS ---"));
    for (int32 i = 0; i < FMath::Min(5, DrawPile.Num()); i++)
    {
        const FMacaoCardData& Card = DrawPile[i];

        const UEnum* SuitEnum = FindObject<UEnum>(nullptr, TEXT("/Script/MacaoMaster.ECardSuit"), true);
        const UEnum* RankEnum = FindObject<UEnum>(nullptr, TEXT("/Script/MacaoMaster.ECardRank"), true);

        FString SuitStr = SuitEnum ? SuitEnum->GetDisplayNameTextByValue((int64)Card.Suit).ToString() : "Invalid";
        FString RankStr = RankEnum ? RankEnum->GetDisplayNameTextByValue((int64)Card.Rank).ToString() : "Invalid";

        UE_LOG(LogTemp, Display, TEXT("[%d] %s de %s (ID: %d)"), i, *RankStr, *SuitStr, Card.UniqueID);
    }
}

void AMacaoMasterGameModeBase::DealInitialCards()
{
    if (DrawPile.Num() < 5) return;
    AMacaoGameState* MyGameState = GetGameState<AMacaoGameState>();
    if (!MyGameState) return;

    UE_LOG(LogTemp, Error, TEXT("--- INCEPE IMPARTIREA (Cu Filtru Arcana) ---"));

    /* =======================
       SCOATEM ARCANA TEMPORAR 
       =======================*/
    TArray<FMacaoCardData> TempArcanaStorage;

    for (int32 i = DrawPile.Num() - 1; i >= 0; i--)
    {
        if (DrawPile[i].Suit == ECardSuit::Arcana)
        {
            TempArcanaStorage.Add(DrawPile[i]);

            DrawPile.RemoveAt(i);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("Am scos temporar %d carti Arcana pentru impartire."), TempArcanaStorage.Num());

    /* ================
       IMPARTIM CARTILE 
       ================*/
    for (APlayerState* PS : MyGameState->PlayerArray)
    {
        AMacaoPlayerState* MacaoPS = Cast<AMacaoPlayerState>(PS);

        if (MacaoPS)
        {
            for (int32 i = 0; i < 5; i++)
            {
                if (DrawPile.Num() > 0)
                {
                    FMacaoCardData Card = DrawPile.Pop();
                    MacaoPS->AddCardToHand(Card);
                }
            }
            UE_LOG(LogTemp, Display, TEXT("Jucator servit: %s"), *MacaoPS->GetPlayerName());
        }
    }

    /* =====================
       PUNEM CARTEA PE MASA 
       ====================*/
    if (DrawPile.Num() > 0)
    {
        FMacaoCardData FirstTableCard;
        bool bFoundValidCard = false;
        int32 SafetyCounter = 0;

        while (!bFoundValidCard && DrawPile.Num() > 0)
        {
            FMacaoCardData Candidate = DrawPile.Last();

            if (IsBannedStartCard(Candidate))
            {
                DrawPile.Pop();
                DrawPile.Insert(Candidate, 0); 

                SafetyCounter++;
                if (SafetyCounter > 50)
                {
                    FirstTableCard = Candidate; 
                    DrawPile.Pop();
                    bFoundValidCard = true;
                }
            }
            else
            {
                FirstTableCard = DrawPile.Pop();
                bFoundValidCard = true;
            }
        }

        MyGameState->TopPileCard = FirstTableCard;
        DiscardPile.Add(FirstTableCard); 

        if (MyGameState->OnTopCardChangedDelegate.IsBound())
        {
            MyGameState->OnTopCardChangedDelegate.Broadcast(FirstTableCard);
        }
        else
        {
            TArray<AActor*> FoundPiles;
            UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMacaoTablePile::StaticClass(), FoundPiles);

            for (AActor* Actor : FoundPiles)
            {
                if (AMacaoTablePile* Pile = Cast<AMacaoTablePile>(Actor))
                {
                    Pile->UpdatePileVisuals(FirstTableCard);
                }
            }
        }

        UE_LOG(LogTemp, Error, TEXT("Masa setata cu: %d de %d"), (int)FirstTableCard.Rank, (int)FirstTableCard.Suit);
    }

    /*================================
      REINTRODUCEM ARCANA SI AMESTECAM
      ================================*/
    if (TempArcanaStorage.Num() > 0)
    {
        DrawPile.Append(TempArcanaStorage);

        ShuffleDeck();

        UE_LOG(LogTemp, Warning, TEXT("Arcana reintroduse. Pachetul ramas (%d carti) a fost re-amestecat."), DrawPile.Num());
    }

    int32 TotalPlayers = MyGameState->PlayerArray.Num();
    if (TotalPlayers > 0)
    {
        FMath::SRandInit((int32)(FDateTime::Now().GetTicks()));
        int32 RandomIndex = FMath::RandRange(0, TotalPlayers - 1);
        MyGameState->CurrentPlayerTurnIndex = RandomIndex;

        if (MyGameState->PlayerArray.IsValidIndex(RandomIndex))
        {
            MyGameState->ActivePlayerState = MyGameState->PlayerArray[RandomIndex];
        }
    }

    bRoundInProgress = true;
}

AActor* AMacaoMasterGameModeBase::ChoosePlayerStart_Implementation(AController* Player)
{

    AMacaoPlayerState* MyPS = Player ? Player->GetPlayerState<AMacaoPlayerState>() : nullptr;

    int32 AssignedSeat = -1;

    if (MyPS)
    {
        if (MyPS->SeatIndex >= 0 && MyPS->SeatIndex <= 3)
        {
            AssignedSeat = MyPS->SeatIndex;
        }
        else
        {
            TArray<int32> TakenSeats;

            if (GameState)
            {
                for (APlayerState* OtherPlayer : GameState->PlayerArray)
                {
                    AMacaoPlayerState* OtherMacaoPS = Cast<AMacaoPlayerState>(OtherPlayer);

                    if (OtherMacaoPS && OtherMacaoPS != MyPS && OtherMacaoPS->SeatIndex >= 0)
                    {
                        TakenSeats.Add(OtherMacaoPS->SeatIndex);
                    }
                }
            }

            for (int32 i = 0; i < 4; i++)
            {
                if (!TakenSeats.Contains(i))
                {
                    AssignedSeat = i;
                    break; 
                }
            }

            if (AssignedSeat == -1) AssignedSeat = 0;

            MyPS->SeatIndex = AssignedSeat;

            UE_LOG(LogTemp, Warning, TEXT("GameMode: Jucatorul %s a primit locul %d (Bazat pe locuri libere)"), *MyPS->GetPlayerName(), AssignedSeat);
        }
    }

    FString TargetTag = FString::Printf(TEXT("Seat_%d"), AssignedSeat);

    APlayerStart* FoundStart = nullptr;
    for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
    {
        if (It->PlayerStartTag == FName(*TargetTag))
        {
            FoundStart = *It;
            break;
        }
    }

    return FoundStart ? FoundStart : Super::ChoosePlayerStart_Implementation(Player);
}

void AMacaoMasterGameModeBase::AdvanceTurn()
{
    if (isTraveling) return;

    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    if (!MyGS) return;

    int32 TotalPlayers = MyGS->PlayerArray.Num();
    if (TotalPlayers <= 0) return;

    MyGS->CurrentPlayerTurnIndex = (MyGS->CurrentPlayerTurnIndex + 1) % TotalPlayers;

    if (MyGS->PlayerArray.IsValidIndex(MyGS->CurrentPlayerTurnIndex))
    {
        MyGS->ActivePlayerState = MyGS->PlayerArray[MyGS->CurrentPlayerTurnIndex];

        AMacaoPlayerState* CurrentPS = Cast<AMacaoPlayerState>(MyGS->ActivePlayerState);

        if (CurrentPS)
        {
            if (APlayerController* PC = Cast<APlayerController>(CurrentPS->GetOwner()))
            {
                if (AMacaoPlayerController* MacaoPC = Cast<AMacaoPlayerController>(PC))
                {
                    MacaoPC->Client_NotifyTurnStart();
                }
            }
        }
    }

    if (MyGS->ActivePlayerState)
    {
        UE_LOG(LogTemp, Warning, TEXT(">>> Tura schimbata. Index: %d, Player: %s <<<"), MyGS->CurrentPlayerTurnIndex, *MyGS->ActivePlayerState->GetPlayerName());

        FString Msg = FString::Printf(TEXT("It is %s's turn."), *MyGS->ActivePlayerState->GetPlayerName());
        MyGS->Multicast_AddLog(Msg);
    }
}

void AMacaoMasterGameModeBase::ProcessCardPlay(APlayerController* RequestingPlayer, const TArray<int32>& CardIndices)
{
    if (isTraveling) return;

    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    AMacaoPlayerState* MyPS = RequestingPlayer->GetPlayerState<AMacaoPlayerState>();

    if (!MyGS || !MyPS || CardIndices.Num() == 0) return;
    if (MyGS->ActivePlayerState != MyPS) return; 

    TArray<int32> SortedIndices = CardIndices;
    SortedIndices.Sort([](const int32& A, const int32& B) { return A > B; });

    //if (!MyPS->Hand.IsValidIndex(SortedIndices.Last())) return;

    if (!MyPS->Hand.IsValidIndex(SortedIndices[0]))
    {
        UE_LOG(LogTemp, Error, TEXT("CHEAT/DESYNC: Player %s a incercat sa joace indexul %d dar are doar %d carti!"),
            *MyPS->GetPlayerName(), SortedIndices[0], MyPS->Hand.Num());

        if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn())) Char->UpdateVisualHand();
        return;
    }

    // Identificam cartile cheie
    FMacaoCardData CardToPlay = MyPS->Hand[CardIndices[0]]; 
    FMacaoCardData FinalCard = MyPS->Hand[CardIndices.Last()]; 
    FMacaoCardData TableCard = MyGS->TopPileCard;

    bool bIsValidMove = false;
    bool bJokerBreaksDuel = false;

    // =================================================================
    // ETAPA 1: VALIDARE (REGULI)
    // =================================================================

    // CAZ: DUEL MODE (KNIGHT)
    if (MyGS->CurrentGameMode == EMacaoGameState::DuelMode)
    {
        if (TableCard.Rank == ECardRank::Knight)
        {
            if (CardToPlay.Rank != ECardRank::Knight && CardToPlay.Rank != ECardRank::BlindMonk) bIsValidMove = true;
        }
        else
        {
            if (CardToPlay.Rank > TableCard.Rank) bIsValidMove = true;
            else if (CardToPlay.Rank == ECardRank::Joker) { bIsValidMove = true; bJokerBreaksDuel = true; }
        }
    }
    // CAZ: ATAC ACTIV
    else if (MyGS->CurrentAttackStack > 0)
    {
        bool bIsAttack = (CardToPlay.Rank == ECardRank::Two || CardToPlay.Rank == ECardRank::Three || CardToPlay.Rank == ECardRank::Joker);
        bool bIsStopper = (CardToPlay.Rank == ECardRank::Four);
        if (bIsAttack || bIsStopper) bIsValidMove = true;
    }
    // CAZ: CULOARE FORTATA (Dupa 7)
    else if (MyGS->ForcedSuit != ECardSuit::None)
    {
        bool bMatchesSuit = (CardToPlay.Suit == MyGS->ForcedSuit);
        // Lista "Super Wild" (2, 3, 7, A, J, Arcana) trece peste culoarea fortata
        bool bIsWild = (CardToPlay.Rank == ECardRank::Two || CardToPlay.Rank == ECardRank::Three ||
            CardToPlay.Rank == ECardRank::Seven || CardToPlay.Rank == ECardRank::Ace ||
            CardToPlay.Rank == ECardRank::Joker || CardToPlay.Suit == ECardSuit::Arcana);

        if (bMatchesSuit || bIsWild) bIsValidMove = true;
    }
    // CAZ: JOC NORMAL
    else
    {
        bool bIsWild = (CardToPlay.Rank == ECardRank::Two || CardToPlay.Rank == ECardRank::Three ||
            CardToPlay.Rank == ECardRank::Seven || CardToPlay.Rank == ECardRank::Ace ||
            CardToPlay.Rank == ECardRank::Joker || CardToPlay.Suit == ECardSuit::Arcana);
        bool bMatchS = (CardToPlay.Suit == TableCard.Suit);
        bool bMatchR = (CardToPlay.Rank == TableCard.Rank);

        bool bJokerMatch = false;
        if (TableCard.Rank == ECardRank::Joker)
        {
            if (TableCard.Suit == ECardSuit::Hearts && (CardToPlay.Suit == ECardSuit::Hearts || CardToPlay.Suit == ECardSuit::Diamonds)) bJokerMatch = true;
            else if (TableCard.Suit == ECardSuit::Spades && (CardToPlay.Suit == ECardSuit::Spades || CardToPlay.Suit == ECardSuit::Clubs)) bJokerMatch = true;
        }

        if (bIsWild || bMatchS || bMatchR || bJokerMatch) bIsValidMove = true;
    }

    // =================================================================
    // ETAPA 2: EXECUTIA (DACA E VALID)
    // =================================================================
    if (bIsValidMove)
    {
        if (AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn()))
        {
            MyChar->Multicast_PlayPlayCardAnimation();
        }

        bool bIsDuelActive = (MyGS->CurrentGameMode == EMacaoGameState::DuelMode);

        if (!bIsDuelActive)
        {
            for (int32 Index : CardIndices)
            {
                FMacaoCardData CurrentCard = MyPS->Hand[Index];

                if (CurrentCard.Rank == ECardRank::Four) { MyGS->CurrentAttackStack = 0; break; } 
                else if (CurrentCard.Rank == ECardRank::Two) MyGS->CurrentAttackStack += 2;
                else if (CurrentCard.Rank == ECardRank::Three) MyGS->CurrentAttackStack += 3;
                else if (CurrentCard.Rank == ECardRank::Joker) {
                    MyGS->CurrentAttackStack += (CurrentCard.Suit == ECardSuit::Spades || CurrentCard.Suit == ECardSuit::Clubs) ? 5 : 10;
                }
            }
        }

        if (bIsDuelActive && bJokerBreaksDuel) MyGS->CurrentGameMode = EMacaoGameState::Normal;
        if (CardToPlay.Rank == ECardRank::Knight) MyGS->CurrentGameMode = EMacaoGameState::DuelMode;

        if (CardToPlay.Rank == ECardRank::BlindMonk)
        {
            MyGS->CardUnderMonk = MyGS->TopPileCard;
            MyGS->CurrentGameMode = EMacaoGameState::BlindFate;
        }

        MyGS->TopPileCard = FinalCard;

        if (MyGS->OnTopCardChangedDelegate.IsBound())
        {
            MyGS->OnTopCardChangedDelegate.Broadcast(FinalCard);
        }
        else
        {
            TArray<AActor*> FoundPiles;
            UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMacaoTablePile::StaticClass(), FoundPiles);
            for (AActor* Actor : FoundPiles) { if (AMacaoTablePile* Pile = Cast<AMacaoTablePile>(Actor)) Pile->UpdatePileVisuals(FinalCard); }
        }

        MyPS->RemoveCardsByIndices(SortedIndices);

        MyPS->SelectedIndices.Empty();
        MyPS->OnRep_SelectedIndices();
        if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn())) Char->UpdateVisualHand();

        // =================================================================
        // ETAPA 3: CONTROLUL FLUXULUI (Tura)
        // =================================================================

        // CAZ: MONK -> PAUZA
        if (CardToPlay.Rank == ECardRank::BlindMonk) return;

        // CAZ: KNIGHT -> PAUZA (Doar daca nu e combo)
        if (CardToPlay.Rank == ECardRank::Knight)
        {
            if (CardIndices.Num() > 1) { AdvanceTurn(); return; } // Combo -> Gata
            else { return; } // Single -> Ramai sa pui Miza
        }

        // CAZ: 7 -> PAUZA
        if (CardToPlay.Rank == ECardRank::Seven && !bIsDuelActive)
        {
            if (AMacaoPlayerController* MPC = Cast<AMacaoPlayerController>(RequestingPlayer)) 
            MPC->Client_StartSuitSelection();
            return;
        }

        MyGS->ForcedSuit = ECardSuit::None;

        // CAZ: AS -> SKIP
        if (CardToPlay.Rank == ECardRank::Ace && !bIsDuelActive)
        {
            AdvanceTurn();
        }

        MyGS->ForceUpdateUI();
        AdvanceTurn(); // Normal
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Mutare Invalida!"));

        // The client drops its selection on a rejected move, so the server has to drop it too.
        MyPS->SelectedIndices.Empty();
        MyPS->OnRep_SelectedIndices();

        if (AMacaoPlayerController* MacaoPC = Cast<AMacaoPlayerController>(RequestingPlayer))
        {
            MacaoPC->Client_PunishInvalidMove();
        }
    }
}


void AMacaoMasterGameModeBase::ProcessDrawCard(APlayerController* RequestingPlayer)
{
    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    AMacaoPlayerState* MyPS = RequestingPlayer->GetPlayerState<AMacaoPlayerState>();
	AMacaoCharacter* MyChar = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn());
    if (!MyGS || !MyPS || MyGS->ActivePlayerState != MyPS) return;

    // Drawing drops any selection, so it can't carry over into the player's next turn.
    MyPS->SelectedIndices.Empty();
    MyPS->OnRep_SelectedIndices();

    if (MyGS->CurrentGameMode == EMacaoGameState::BlindFate)
    {
        if (DrawPile.Num() == 0) return;

        FMacaoCardData BlindCard = DrawPile.Pop();
        UE_LOG(LogTemp, Warning, TEXT("Blind Fate: S-a tras %d de %d"), (int)BlindCard.Rank, (int)BlindCard.Suit);

        bool bFits = false;

        if (BlindCard.Rank == ECardRank::Two || BlindCard.Rank == ECardRank::Three ||
            BlindCard.Rank == ECardRank::Seven || BlindCard.Rank == ECardRank::Ace ||
            BlindCard.Rank == ECardRank::Joker || BlindCard.Suit == ECardSuit::Arcana)
        {
            bFits = true;
        }
        else if (BlindCard.Suit == MyGS->CardUnderMonk.Suit || BlindCard.Rank == MyGS->CardUnderMonk.Rank)
        {
            bFits = true;
        }

        if (bFits)
        {
            UE_LOG(LogTemp, Display, TEXT("NOROC! Cartea trasa (%d de %d) a batut Monk-ul."), (int)BlindCard.Rank, (int)BlindCard.Suit);

            if (BlindCard.Rank == ECardRank::Four)
            {
                MyGS->CurrentAttackStack = 0;
            }
            else if (BlindCard.Rank == ECardRank::Two)
            {
                MyGS->CurrentAttackStack += 2;
            }
            else if (BlindCard.Rank == ECardRank::Three)
            {
                MyGS->CurrentAttackStack += 3;
            }
            else if (BlindCard.Rank == ECardRank::Joker)
            {
                if (BlindCard.Suit == ECardSuit::Spades || BlindCard.Suit == ECardSuit::Clubs)
                    MyGS->CurrentAttackStack += 5;
                else
                    MyGS->CurrentAttackStack += 10;
            }

            MyGS->TopPileCard = BlindCard;

            if (MyGS->OnTopCardChangedDelegate.IsBound())
            {
                MyGS->OnTopCardChangedDelegate.Broadcast(BlindCard);
            }
            else
            {
                TArray<AActor*> FoundPiles;
                UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMacaoTablePile::StaticClass(), FoundPiles);
                for (AActor* Actor : FoundPiles)
                {
                    if (AMacaoTablePile* Pile = Cast<AMacaoTablePile>(Actor)) Pile->UpdatePileVisuals(BlindCard);
                }
            }

            MyGS->CurrentGameMode = EMacaoGameState::Normal;

            MyGS->ForceUpdateUI();
            AdvanceTurn();
        }

        if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn())) Char->UpdateVisualHand();

        return;
    }

    if (MyGS->CurrentGameMode == EMacaoGameState::DuelMode)
    {
        UE_LOG(LogTemp, Error, TEXT("AI CEDAT DUELUL! Iei 2 carti."));
        for (int i = 0; i < 2; i++) { if (DrawPile.Num() > 0) MyPS->AddCardToHand(DrawPile.Pop()); }

        MyGS->CurrentGameMode = EMacaoGameState::Normal;

        if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(RequestingPlayer->GetPawn())) Char->UpdateVisualHand();
        AdvanceTurn();
        return;
    }

    int32 CardsToDraw = (MyGS->CurrentAttackStack > 0) ? MyGS->CurrentAttackStack : 1;

    for (int32 i = 0; i < CardsToDraw; i++) { if (DrawPile.Num() > 0) MyPS->AddCardToHand(DrawPile.Pop()); }

    if (MyGS->CurrentAttackStack > 0) MyGS->CurrentAttackStack = 0;

    if (MyChar)
    {
        MyChar->UpdateVisualHand();

        MyChar->Multicast_PlayTakeCardAnimation();
    }
    
    MyGS->ForceUpdateUI();
    AdvanceTurn();
}

void AMacaoMasterGameModeBase::FinalizeSevenTurn(ECardSuit ChosenSuit)
{
    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    if (!MyGS) return;

    FString SuitName = TEXT("Unknown");

    switch (ChosenSuit)
    {
    case ECardSuit::Hearts:
        SuitName = TEXT("Hearts");
        break;
    case ECardSuit::Diamonds:
        SuitName = TEXT("Diamonds");
        break;
    case ECardSuit::Clubs:
        SuitName = TEXT("Clubs");
        break;
    case ECardSuit::Spades:
        SuitName = TEXT("Spades");
        break;
    default:
        SuitName = TEXT("None");
        break;
    }

    MyGS->ForcedSuit = ChosenSuit;

    UE_LOG(LogTemp, Error, TEXT("S-a ales culoarea: %s. Urmatorul e obligat sa o joace!"), *SuitName);

    FString Msg = FString::Printf(TEXT("Action: Color changed to %s!"), *SuitName);
    MyGS->Multicast_AddLog(Msg);

    MyGS->ForceUpdateUI();
    AdvanceTurn();
}

void AMacaoMasterGameModeBase::CheckGameEndCondition()
{
    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    if (!MyGS) return;

    if (!bRoundInProgress) return;

    int32 PlayersWithCards = 0;
    AMacaoPlayerState* LoserPS = nullptr;

    for (APlayerState* PS : MyGS->PlayerArray)
    {
        AMacaoPlayerState* MacaoPS = Cast<AMacaoPlayerState>(PS);

        if (MacaoPS && !MacaoPS->IsEliminated() && MacaoPS->Hand.Num() > 0)
        {
            PlayersWithCards++;
            LoserPS = MacaoPS; 
        }
    }

    int32 TotalPlayers = MyGS->PlayerArray.Num();

    if (TotalPlayers == 1 /* && PlayersWithCards <= 1*/)
    {
        BP_OnGameOver();
    }

    if (PlayersWithCards == 1 && LoserPS)
    {
        UE_LOG(LogTemp, Error, TEXT("!!! RUNDA GATA !!! Pierzatorul este: %s"), *LoserPS->GetPlayerName());

        LoserPS->DeductLife();

        FString Msg = FString::Printf(TEXT("%s lost a life! Lives remaining: %d"), *LoserPS->GetPlayerName(), LoserPS->CurrentLives);
        MyGS->Multicast_AddLog(Msg);

        if (LoserPS->IsEliminated())
        {
            UE_LOG(LogTemp, Error, TEXT("Jucator ELIMINAT DEFINITIV!"));

            EliminatePlayer(LoserPS);
        }

        // An execution needs longer than a lost round: struggle, explosion, and a moment to look at the result.
        const float RestartDelay = LoserPS->IsEliminated() ? 8.0f : 5.0f;
        GetWorldTimerManager().SetTimer(RoundRestartHandle, this, &AMacaoMasterGameModeBase::RestartGame, RestartDelay, false);
    }
    else if (PlayersWithCards == 0)
    {
        RestartGame();
    }
}

void AMacaoMasterGameModeBase::EliminatePlayer(AMacaoPlayerState* EliminatedPS)
{
    APlayerController* PC = EliminatedPS ? Cast<APlayerController>(EliminatedPS->GetOwner()) : nullptr;
    if (!PC) return;

    float SpectateDelay = 0.0f;

    if (AMacaoCharacter* Char = Cast<AMacaoCharacter>(PC->GetPawn()))
    {
        if (Char->IsDying()) return;

        Char->BeginDeath();

        // The victim keeps looking at their own character until the body has settled.
        SpectateDelay = Char->GetDeathDuration();
    }

    TWeakObjectPtr<APlayerController> WeakPC = PC;
    FTimerDelegate StartSpectating = FTimerDelegate::CreateWeakLambda(this, [WeakPC]()
        {
            if (!WeakPC.IsValid()) return;

            WeakPC->StartSpectatingOnly();

            if (AMacaoPlayerController* MacaoPC = Cast<AMacaoPlayerController>(WeakPC.Get()))
            {
                MacaoPC->Client_StartSpectating();
            }
        });

    if (SpectateDelay > 0.0f)
    {
        FTimerHandle SpectateHandle;
        GetWorldTimerManager().SetTimer(SpectateHandle, StartSpectating, SpectateDelay, false);
    }
    else
    {
        StartSpectating.Execute();
    }
}

void AMacaoMasterGameModeBase::KillPlayer(AMacaoPlayerState* VictimPS)
{
    if (!VictimPS || VictimPS->IsEliminated()) return;

    while (!VictimPS->IsEliminated()) VictimPS->DeductLife();
    EliminatePlayer(VictimPS);

    if (bRoundInProgress)
    {
        // The round is over without a loser, so nobody else pays for it.
        bRoundInProgress = false;
        GetWorldTimerManager().SetTimer(RoundRestartHandle, this, &AMacaoMasterGameModeBase::RestartGame, 8.0f, false);
    }
}

void AMacaoMasterGameModeBase::RestartGame()
{
    bRoundInProgress = false;

    AMacaoGameState* MyGS = GetGameState<AMacaoGameState>();
    if (!MyGS) return;

    UE_LOG(LogTemp, Warning, TEXT("--- INCEPE RUNDA NOUA ---"));

    MyGS->CurrentAttackStack = 0;
    MyGS->ForcedSuit = ECardSuit::None;
    MyGS->CurrentGameMode = EMacaoGameState::Normal;

    MyGS->TopPileCard = FMacaoCardData();

    if (MyGS->OnTopCardChangedDelegate.IsBound())
    {
        MyGS->OnTopCardChangedDelegate.Broadcast(MyGS->TopPileCard);
    }

    TArray<AActor*> FoundPiles;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMacaoTablePile::StaticClass(), FoundPiles);

    if (FoundPiles.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("RestartGame: NU am gasit niciun MacaoTablePile!"));
    }

    if (FoundPiles.Num() > 0)
    {
        UE_LOG(LogTemp, Error, TEXT("FoundPiles.Num() > 0"));
        AMacaoTablePile* MainPile = Cast<AMacaoTablePile>(FoundPiles[0]);
        if (MainPile)
        {
            MainPile->MultiCast_ClearTable();
        }
    }

    for (APlayerState* PS : MyGS->PlayerArray)
    {
        if (AMacaoPlayerState* MacaoPS = Cast<AMacaoPlayerState>(PS))
        {
            MacaoPS->ResetState();
        }
    }

    InitializeDeck();
    ShuffleDeck();

    FTimerHandle DealHandle;
    GetWorldTimerManager().SetTimer(DealHandle, this, &AMacaoMasterGameModeBase::DealInitialCards, 1.0f, false);
}

void AMacaoMasterGameModeBase::OnPlayerFinishedCards(AMacaoPlayerState* WinnerPS)
{
    UE_LOG(LogTemp, Warning, TEXT("GameMode a primit vestea: %s a terminat!"), *WinnerPS->GetPlayerName());

    CheckGameEndCondition();
}

