#pragma once


#pragma once

enum BLACKJACK_RESULT
{
    BLACKJACK_ACTIVE,
    BLACKJACK_PLAYER_WIN,
    BLACKJACK_OPPONENT_WIN,
    BLACKJACK_DRAW
};

void blackjackStart(int chessTurn);

void blackjackUpdate(void);

void blackjackDraw(void);

bool blackjackIsActive(
    void);

BLACKJACK_RESULT blackjackGetResult(void);