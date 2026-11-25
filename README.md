# react || dormio 
## General Rules
- Can be played alone or with one other player. (Local Multiplayer Only)
- You play against a bot in Singleplayer.
- Singleplayer has 3 different difficulties. (EASY, MEDIUM, HARD)
- The max duration of a game is 10 minutes long.
- If the timer runs out the game will end in a draw.
- Your objective of the game is to take the opponent's king, not checkmate!
- Moving your own pieces around the board takes a limited resource called moves.
- You will accumulate moves every player turn, up to max of 3.
- It is possible to hold more than 3 with extra turn, but you won't gain any extra moves per player turn.
- You will not be able to take the king if you move more than once per turn. There is an exception to this rule (Explained Later).
- At the start of the game 2 Ability cards & 1 Summon card are dealt to each player.
- You can spawn pieces to the board with Summon cards. Details of the cards are specified below.
- Summon cards placement are only limited to the first 2 rows of the player's side.
- Each Summon piece have a specified cooldown time before they can be moved.
- Cooldown goes down every turn, and once it disappears the player is able to move piece freely.
- Ability cards are special card that affects the board directly, with each having their own unique ability. Details of the cards are specified below.
- All cards can be used all at once on the player's turn.
- A new card will be drawn every other player turn.
- Another way the player could obtain cards is by playing blackjack.
- A player will draw a limited resource called coins every player turn.
- The player can then choose to spend a coin to play blackjack.
- If the player wins in blackjack, the player will draw another card. Otherwise, the player doesn't draw anything and loses their coin.
- After the game reaches a certain time, the game behavior changes to try force the match to come to a conclusion.
- At the 5 minute mark, the player will draw a card every turn instead.
- At the 3 minute mark, it would now be possible to take the king after moving more than once per turn.
- At the 1 minute mark, the player turn's timer is cut in half.
- At the 30 second mark, the player turn's timer is further cut to 8 seconds.

## Chess Rules
- The game is played on a standard 8x8 chessboard.
- Only king will be put on the board at the start of the game. Note: King can be placed on the board first 2 rows from the white or black side.
- Pawn pieces may be randomly summoned on both sides to give players extra pieces.
- All pieces summoned can only be placed on the board in the first 2 rows from the white or black side.
- Ability cards can be used to summon pieces onto the board or to perform special actions.
- Once king is eaten, the player loses a life and the king is placed back on the board. 
- Summon pieces cannot move until the next turn after they are summoned.

- ## Movements
### Queen
- Moves diagonally, horizontally, and vertically any number of squares.

### Rook
- Moves horizontally and vertically any number of squares.

### Bishop
- Moves diagonally any number of squares.

### Knight
- Moves in an "L" shape: two squares in one direction and then one square perpendicular

### Pawn
- Moves forward one square, with the option to move two squares if they have not yet moved
- Captures diagonally one square forward.


## Blackjack Rules
- The objective of blackjack is to beat the dealer's hand by drawing the total value of cards that are no more than 21.
- If the player's hand total value goes beyond 21, the player automatically loses.
- 2 cards will be drawn for both the player and the dealer.
- 1 of the dealer's card will be hidden. The other dealer card will be shown to the player.
- The player can choose to either 'HIT' or 'STAND'.
- 'HIT', draws another card to the player's hand.
- 'STAND', reveals the dealer's hidden card and draws more to attempt to beat the player's hand.
- The player and dealer may not draw more than a max of 5 card.
- After a max of 5 cards have drawn, the final value is the total of those 5 cards combined.
- There is a timer if the player takes too long to play, the game would automatically resolve with 'STAND'.
- There is a win streak system where the player could draw additional cards if the player have consecutive wins.
- There is a split system, where the player may choose to split their hand if the values of the card is the same.
- Split comes with no additional cost to the player and allow them to gain an additional hand to play.

## Ability Cards
### Summon Cards
- Pawn; Cooldown: 0
- Knight; Cooldown: 2
- Bishop; Cooldown: 2
- Rook; Cooldown: 2
- Queen; Cooldown: 4

### Special Ability Cards
- Destroy:
  - Destroy a piece on the board. Except for the king, which cannot be destroyed.

- Change:
    - Change a piece to the specified piece that is shown on the card. Applies a 2 turn cooldown to the card.

- Extra Moves:
    - Add an extra move to the counter. Player may choose to move another piece again.

- Swap Position:
    - Swap the position of two pieces on the board, with the exception of the king.
