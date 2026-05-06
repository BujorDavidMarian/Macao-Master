# 🃏 Macao Master 

**Macao Master** is a high-performance multiplayer card-horror hybrid developed in **Unreal Engine 5.6**. This project implements a sophisticated **Server-Authoritative** card game framework wrapped in a dark, Noir-inspired psychological horror atmosphere.

---

## 🏗 Architectural Overview

### Networking & Replication
The core philosophy of the project is **total server authority** to prevent client-side manipulation of game state.

*   **Lobby & Matchmaking:** Player discovery and lobby connections are handled via **Blueprints** utilizing the **Advanced Sessions Plugin**, leveraging Steam’s networking layer for seamless P2P session management.
*   **Data-Oriented Design:** Card data is handled via the `FMacaoCardData` struct for efficient replication. We avoid replicating `AActor` classes for every card; instead, arrays of structs are synchronized across the network.
*   **Source of Truth:** The `AMacaoGameState` manages the central deck, discard pile, and active penalty stacks.
*   **Local Visualization:** `ACardActor` instances are spawned locally on the client to represent the player's hand and handle high-fidelity visual interactions.

### Core C++ Components
| Component | Responsibility |
| :--- | :--- |
| **AMacaoMasterGameModeBase** | Orchestrates the game state machine, player turn cycles, and win/loss conditions. |
| **AMacaoPlayerController** | Manages the Enhanced Input System, dynamically swapping between `CardContext` and `RouletteContext`. |
| **AMacaoPlayerState** | Maintains individual player hand data and status (Alive, Spectator, or "The Accused"). |

---

## 📜 Game Mechanics

### 1. Timing & Pressure
A server-side `FTimerHandle` enforces a strict **30-second limit** per turn to maintain psychological tension.
*   **Macao Phase Timeout:** Automatic card draw (Penalty) and turn termination.

### 2. Card Validation Logic
The server validates all plays using a specific hierarchy:
*   **Matching Rule:** Color on Color or Rank on Rank.
*   **Combo System:** Multiple cards of the same rank can be played as a single action. As long as at least one card in the selection matches the table's current color or rank, the entire combo is validated.
*   **The "Bottom Card" Rule:** To play a set of same-rank cards, the "lead" card placed at the bottom of the stack must match the table. The remaining cards in the combo follow the lead card regardless of their individual colors.

---

## 🃏 Card Types & Effects

### Standard Deck
| Category | Card(s) | Effect Logic |
| :--- | :--- | :--- |
| **Attack** | 2, 3, Jokers | Cumulative penalty stacks (+2, +3, +5, or +10 cards). |
| **Defense** | 4 (Stop) | Cancels the active penalty stack and clears the table. |
| **Utility** | 7 (Change) | **WILD:** Player selects the next active color. |
| **Utility** | Ace (Skip) | Forces the next player to skip their turn. |

### The Dark Arcana (Special Cards)
| Category | Effect Logic |
| :--- | :--- |
| **THE KNIGHT (Duel)** | Suspends all standard rules. The next player must play a card of strictly higher rank. Only a Joker can break the duel. |
| **THE BISHOP (Necromancy)** | The player selects and reactivates a card from the last 5 in the Discard Pile instead of playing from their hand. |
| **THE BLIND MONK** | Forces the next player to "Blind Draw" and play the top card of the deck immediately. Failure results in a mismatch penalty. |

---

## 🎮 Input Scheme (Arcade/Condensed)

*   **A / D (Navigate):** Scroll through hand cards (triggers visual "pop-up" highlight). If the player is eliminated while the game continues, these keys cycle through spectator cameras.
*   **Space (Select):** Toggle selection/deselection of cards for combo building.
*   **E (Commit):** Play the currently selected card(s).
*   **T (Draw):** Draw a card from the deck when no moves are available or to satisfy a penalty stack.
*   **1 / 2 / 3 / 4 (Color Selection):** When playing a Wild card (7), use these keys to select the next active suit from the UI.
*   **S (Peek):** While in the "Choosing Color" state, hold to look down and reference the remaining cards in your hand.

---

## 🛠 Tech Stack

*   **Engine:** Unreal Engine 5.6
*   **Language:** C++ (Core Engine, Validation, Replication), Blueprints (UI/VFX, Lobby Logic).
*   **Networking:** Server-Authoritative Architecture with **Steam Integration** via the **Advanced Sessions Plugin**.

---

## 📸 Gameplay Gallery

| Lobbby | Gameplay | Choosing cards phase | 
| :--- | :--- | :--- | 
| <img width="1524" height="853" alt="image" src="https://github.com/user-attachments/assets/53ba8ad3-7aad-4074-91ca-181e52ff0b8b" /> | <img width="1910" height="995" alt="image" src="https://github.com/user-attachments/assets/0430b3c5-aef9-4d77-a77c-02cb41495987" /> | <img width="1908" height="998" alt="image" src="https://github.com/user-attachments/assets/556a7d97-edee-4492-ac54-d832963ff633" /> | 
