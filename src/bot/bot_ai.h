#pragma once

struct bot_state
{
    int difficulty;
    int lives;
    int actions_left;
    
    int summon_cards_count;
    int ability_cards_count;
    
    // Positional Data for king position
};

extern bot_state bot;

void bot_init(int difficulty_level);
void bot_place_king(int king_top_side);
void bot_start_turn(void);
void bot_perform_action(void);
void bot_play_blackjack(void);
void bot_blackjack_result(int won_blackjack);
