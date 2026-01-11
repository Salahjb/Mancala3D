#ifndef MANCALA_BOARD_H
#define MANCALA_BOARD_H

#include <vector>
#include <numeric>

class MancalaBoard {
public:
    // Pits 0-5: P1, 6: P1 Store
    // Pits 7-12: P2, 13: P2 Store
    std::vector<int> pits;
    int currentPlayer; // 1 or 2

    MancalaBoard() {
        reset();
    }

    void reset() {
        pits.assign(14, 4);
        pits[6] = 0;  // P1 Store
        pits[13] = 0; // P2 Store
        currentPlayer = 1;
    }

    // Helper: Check if index is a store
    bool isStore(int index) const {
        return index == 6 || index == 13;
    }

    // Helper: Get owner of a pit
    int getPitOwner(int index) const {
        if (index >= 0 && index <= 6) return 1;
        if (index >= 7 && index <= 13) return 2;
        return 0; // Should not happen for 0-13
    }

    // Validate Move
    bool isValidMove(int pitIndex) const {
        // Out of bounds
        if (pitIndex < 0 || pitIndex > 13) return false;
        // Can't play from store
        if (isStore(pitIndex)) return false;
        // Must be current player's pit
        if (getPitOwner(pitIndex) != currentPlayer) return false;
        // Pit must not be empty
        if (pits[pitIndex] == 0) return false;
        
        return true;
    }

    // Execute Move
    // Returns true if the player gets an extra turn
    bool makeMove(int pitIndex) {
        if (!isValidMove(pitIndex)) return false;

        int stones = pits[pitIndex];
        pits[pitIndex] = 0;
        int currentPit = pitIndex;

        // Distribute stones
        while (stones > 0) {
            currentPit = (currentPit + 1) % 14;

            // Skip opponent's store
            if (currentPlayer == 1 && currentPit == 13) continue;
            if (currentPlayer == 2 && currentPit == 6) continue;

            pits[currentPit]++;
            stones--;
        }

        // Logic Check: Capture & Extra Turn
        bool extraTurn = false;
        
        // Rule: Last stone in own store -> Extra Turn
        if (currentPlayer == 1 && currentPit == 6) extraTurn = true;
        else if (currentPlayer == 2 && currentPit == 13) extraTurn = true;

        // Rule: Capture
        // Last stone in empty pit, owned by player, opposite pit has stones, and not a store
        if (!extraTurn && pits[currentPit] == 1 && getPitOwner(currentPit) == currentPlayer && !isStore(currentPit)) {
            int oppositePit = 12 - currentPit;
            if (pits[oppositePit] > 0) {
                int captureAmount = pits[oppositePit] + pits[currentPit];
                pits[currentPit] = 0;
                pits[oppositePit] = 0;
                
                int storeIndex = (currentPlayer == 1) ? 6 : 13;
                pits[storeIndex] += captureAmount;
            }
        }

        // Check Game End
        if (isGameOver()) {
            collectRemainingStones();
            return false; // Game over, no extra turns
        }

        // Switch player if no extra turn
        if (!extraTurn) {
            currentPlayer = (currentPlayer == 1) ? 2 : 1;
        }

        return extraTurn;
    }

    bool isGameOver() const {
        return isSideEmpty(1) || isSideEmpty(2);
    }

    // Helper: Determine Winner (0 for draw)
    int getWinner() const {
        if (pits[6] > pits[13]) return 1;
        if (pits[13] > pits[6]) return 2;
        return 0;
    }

    // Simulation: Get the sequence of pits that will receive a stone
    std::vector<int> getMoveSequence(int pitIndex) const {
        std::vector<int> sequence;
        if (!isValidMove(pitIndex)) return sequence;

        int stones = pits[pitIndex];
        int currentPit = pitIndex;

        while (stones > 0) {
            currentPit = (currentPit + 1) % 14;

            // Skip opponent's store
            if (currentPlayer == 1 && currentPit == 13) continue;
            if (currentPlayer == 2 && currentPit == 6) continue;

            sequence.push_back(currentPit);
            stones--;
        }
        return sequence;
    }

private:
    bool isSideEmpty(int player) const {
        int start = (player == 1) ? 0 : 7;
        int end = (player == 1) ? 5 : 12;
        for (int i = start; i <= end; ++i) {
            if (pits[i] > 0) return false;
        }
        return true;
    }

    void collectRemainingStones() {
        for (int i = 0; i <= 5; ++i) {
            pits[6] += pits[i];
            pits[i] = 0;
        }
        for (int i = 7; i <= 12; ++i) {
            pits[13] += pits[i];
            pits[i] = 0;
        }
    }
};

#endif

