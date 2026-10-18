#pragma once

enum BLACKJACK_RESULT
{
    BLACKJACK_ACTIVE,
    BLACKJACK_PLAYER_WIN,
    BLACKJACK_DEALER_WIN,
    BLACKJACK_DRAW
};

// Starts a new Blackjack round. The chess turn is currently accepted
// so the chess system can tell Blackjack whose turn caused the round.
void blackjackStart(int isThereExtraPlayer);

// Updates Blackjack input, such as clicking the side-panel tab or buttons.
void blackjackUpdate(int isThereExtraPlayer, bool* isBlackjackPanelOpen);

// Draws the Blackjack tab, side panel, cards, totals, and buttons.
void blackjackDraw(int isThereExtraPlayer, bool* isBlackjackPanelOpen);

// Opens or closes the Blackjack side panel.
void blackjackTogglePanel(void);

// Returns true when the side panel is currently open.
bool blackjackIsPanelOpen(void);

// Returns true while the current Blackjack round is still being displayed.
bool blackjackIsActive(void);

// Returns the result of the most recently completed round.
BLACKJACK_RESULT blackjackGetResult(void);

// Returns the current player and dealer scores.
int blackjackGetPlayerTotal(void);
int blackjackGetDealerTotal(void);

// Performs the two player actions in Blackjack.
void blackjackHit(void);
void blackjackStand(void);

// Coin functions used by the chess game and Blackjack panel.
void blackjackAddCoin(int isThereExtraPlayer);
