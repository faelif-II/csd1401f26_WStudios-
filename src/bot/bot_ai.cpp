#include "bot_ai.h"
#include <stdlib.h>
#include <time.h>

bot_state bot;

void bot_init(int difficulty_level)
{
    srand((unsigned int)time(NULL));
    
    bot.difficulty = difficulty_level;
    bot.lives = 3;
    
    bot.summon_cards_count = 5;
    bot.ability_cards_count = 2;
    bot.actions_left = 0;
}

void bot_place_king(int king_top_side)
{
    srand((unsigned int)time(NULL));
    
    bot.difficulty = difficulty;
    bot.lives = 3;
    
    bot.summon_cards_count = 5;
    bot.ability_cards_count = 2;
    bot.actions_left = 0;
}

void bot_blackjack_result(int won_blackjack)
{
    if (won_blackjack)
    {
        // TODO: Draw from card deck system.
    }
    else
    {
        // White side
    }
    
    // TODO: Chess Board System to place king at the king position
}
