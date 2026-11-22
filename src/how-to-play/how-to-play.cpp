#include "cprocessing.h"
#include "how-to-play.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../ChessEngine/chessengine.h"
#include "../Blackjack/blackjackengine.h"

#define HOW_TO_SUMMON_COUNT 5
#define HOW_TO_OTHER_COUNT 8

enum how_to_mode
{
    HOW_TO_CARDS,
    HOW_TO_BLACKJACK,
    HOW_TO_GAMEPLAY
};

typedef struct
{
    const char* name;
    const char* imagePath;
    const char* detail;
    const char* cooldown;
    CP_Image image;
} how_to_card;

static how_to_card summonCards[HOW_TO_SUMMON_COUNT];
static how_to_card otherCards[HOW_TO_OTHER_COUNT];
static CP_Font how_to_font;
static button backButton;
static button closeButton;
static button modeButtons[3];
static int selected_card = -1;
static int selected_is_summon = 0;
static how_to_mode active_mode = HOW_TO_CARDS;
static char gameplay_board_data[GRID][GRID];
static char** gameplayBoard = NULL;
static int blackjack_started = 0;
static int gameplay_started = 0;
static abilityID tutorial_selected_ability = ability_summonrook;
static int tutorial_ability_selected = 0;
static int tutorial_swap_start = 0;
static int tutorial_dragging = 0;
static int tutorial_dragged_card = -1;
static const char* gameplay_tooltip_title = NULL;
static char gameplay_tooltip_detail[256] = "";

static void draw_wrapped_text(const char* text, float x, float y, float max_width, float lineHeight)
{
    char line[256] = "";
    char word[64] = "";

    for (const char* character = text; ; character++)
    {
        if (*character == ' ' || *character == '\0')
        {
            char words[256];
            if (line[0] == '\0')
            {
                sprintf_s(words, sizeof(words), "%s", word);
            }
            else
            {
                sprintf_s(words, sizeof(words), "%s %s", line, word);
            }

            float words_width = (float)strlen(words) * 28.0f * 0.55f;
            if (line[0] != '\0' && words_width > max_width)
            {
                CP_Font_DrawText(line, x, y);
                y += lineHeight;
                sprintf_s(line, sizeof(line), "%s", word);
            }
            else
            {
                sprintf_s(line, sizeof(line), "%s", words);
            }

            word[0] = '\0';
            if (*character == '\0')
            {
                break;
            }
        }
        else
        {
            size_t word_length = strlen(word);
            if (word_length + 1 < sizeof(word))
            {
                word[word_length] = *character;
                word[word_length + 1] = '\0';
            }
        }
    }

    if (line[0] != '\0')
    {
        CP_Font_DrawText(line, x, y);
    }
}

static void draw_tooltip(const char* title, const char* detail)
{
    float mouseX = (float)CP_Input_GetMouseX();
    float mouseY = (float)CP_Input_GetMouseY();
    float width = 420.0f;
    float height = 150.0f;
    float x = mouseX + 225.0f;
    float y = mouseY + 95.0f;
    float windowWidth = (float)CP_System_GetWindowWidth();
    float windowHeight = (float)CP_System_GetWindowHeight();

    if (x + width / 2.0f > windowWidth - 15.0f)
    {
        x = mouseX - 225.0f;
    }
    if (y + height / 2.0f > windowHeight - 15.0f)
    {
        y = mouseY - 95.0f;
    }
    if (x - width / 2.0f < 15.0f)
    {
        x = width / 2.0f + 15.0f;
    }
    if (y - height / 2.0f < 15.0f)
    {
        y = height / 2.0f + 15.0f;
    }

    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Fill(CP_Color_Create(20, 20, 24, 245));
    CP_Settings_Stroke(CP_Color_Create(255, 210, 100, 255));
    CP_Settings_StrokeWeight(2.0f);
    CP_Graphics_DrawRect(x, y, width, height);
    CP_Settings_NoStroke();

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(24.0f);
    CP_Font_DrawText(title, x, y - 58.0f);
    CP_Settings_TextSize(18.0f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
    draw_wrapped_text(detail, x - 190.0f, y - 20.0f, 380.0f, 28.0f);
}

static void load_cards(void)
{
    summonCards[0] = { "SUMMON ROOK", "Assets/Cards/Summon_Card_Rook.png",
        "Places a Rook in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[1] = { "SUMMON BISHOP", "Assets/Cards/Summon_Card_Bishop.png",
        "Places a Bishop in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[2] = { "SUMMON PAWN", "Assets/Cards/Summon_Card_Pawn.png",
        "Places a Pawn in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[3] = { "SUMMON KNIGHT", "Assets/Cards/Summon_Card_Knight.png",
        "Places a Knight in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[4] = { "SUMMON QUEEN", "Assets/Cards/Summon_Card_Queen.png",
        "Places a Queen in an empty square in the player's summon area", "Cooldown: 4 turns", NULL };

    otherCards[0] = { "FIREBALL", "Assets/Cards/Ability_Card_Fireball.png",
        "Removes every piece, except Kings, in the 3 by 3 area", "", NULL };
    otherCards[1] = { "SWAP", "Assets/Cards/Ability_Card_Swap.png",
        "Select two non-King pieces, then exchange their board positions", "", NULL };
    otherCards[2] = { "EXTRA TURN", "Assets/Cards/Ability_Card_ExtraTurn.png",
        "Grants one extra move without ending the player's turn", "", NULL };
    otherCards[3] = { "CHANGE PAWN", "Assets/Cards/Ability_Card_ChangePawn.png",
        "Changes a selected non-King piece into a Pawn", "", NULL };
    otherCards[4] = { "CHANGE ROOK", "Assets/Cards/Ability_Card_ChangeRook.png",
        "Changes a selected non-King piece into a Rook", "", NULL };
    otherCards[5] = { "CHANGE BISHOP", "Assets/Cards/Ability_Card_ChangeBishop.png",
        "Changes a selected non-King piece into a Bishop", "", NULL };
    otherCards[6] = { "CHANGE KNIGHT", "Assets/Cards/Ability_Card_ChangeKnight.png",
        "Changes a selected non-King piece into a Knight", "", NULL };
    otherCards[7] = { "CHANGE QUEEN", "Assets/Cards/Ability_Card_ChangeQueen.png",
        "Changes a selected non-King piece into a Queen", "", NULL };

    for (int i = 0; i < HOW_TO_SUMMON_COUNT; i++)
    {
        summonCards[i].image = CP_Image_Load(summonCards[i].imagePath);
    }
    for (int i = 0; i < HOW_TO_OTHER_COUNT; i++)
    {
        otherCards[i].image = CP_Image_Load(otherCards[i].imagePath);
    }
}

static int draw_card_row(how_to_card cards[], int count, float centerX, float y, float cardWidth, float cardHeight,
    float mouseX, float mouseY, int clicked)
{
    float gap = 18.0f;
    float totalWidth = (count * cardWidth) + ((count - 1) * gap);
    float startX = centerX - (totalWidth / 2.0f) + (cardWidth / 2.0f);

    for (int i = 0; i < count; i++)
    {
        float x = startX + (i * (cardWidth + gap));
        int over = card_selection(x, y, cardWidth, cardHeight, mouseX, mouseY);
        if (over)
        {
            CP_Settings_Fill(CP_Color_Create(255, 210, 100, 255));
            CP_Settings_Stroke(CP_Color_Create(255, 210, 100, 255));
            CP_Settings_StrokeWeight(5.0f);
        }
        else
        {
            CP_Settings_NoStroke();
        }

        CP_Settings_RectMode(CP_POSITION_CENTER);
        if (cards[i].image != NULL)
        {
            CP_Image_Draw(cards[i].image, x, y, cardWidth, cardHeight, 255);
        }
        else
        {
            CP_Settings_Fill(CP_Color_Create(80, 80, 85, 255));
            CP_Graphics_DrawRect(x, y, cardWidth, cardHeight);
        }
        CP_Settings_NoStroke();

        if (over && clicked)
        {
            return i;
        }
    }
    return -1;
}

static void draw_detail_panel(void)
{
    if (selected_card < 0)
    {
        return;
    }

    how_to_card* card = selected_is_summon ? &summonCards[selected_card] : &otherCards[selected_card];
    float panelWidth = 1050.0f;
    float panelHeight = 650.0f;
    float panelX = (float)CP_System_GetWindowWidth() / 2.0f;
    float panelY = (float)CP_System_GetWindowHeight() / 2.0f;

    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 220));
    CP_Graphics_DrawRect(panelX, panelY, panelWidth, panelHeight);

    if (card->image != NULL)
    {
        CP_Image_Draw(card->image, panelX - 330.0f, panelY - 10.0f, 300.0f, 420.0f, 255);
    }

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(46.0f);
    CP_Font_DrawText(card->name, panelX - 130.0f, panelY - 180.0f);

    CP_Settings_TextSize(28.0f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
    draw_wrapped_text(card->detail, panelX - 130.0f, panelY - 90.0f, 510.0f, 38.0f);

    if (card->cooldown[0] != '\0')
    {
        CP_Settings_TextSize(32.0f);
        CP_Font_DrawText(card->cooldown, panelX - 130.0f, panelY + 80.0f);
    }

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    closeButton.label = "Close";
    closeButton.x = panelX + 370.0f;
    closeButton.y = panelY - 260.0f;
    closeButton.width = 140.0f;
    closeButton.height = 55.0f;
}

static void start_blackjack_test(void)
{
    if (!blackjack_started)
    {
        blackjackInit(false);
        for (int i = 1; i < 1000; i++)
        {
            blackjackAddCoin(0);
        }
        blackjack_started = 1;
    }
}

static void stop_blackjack_test(void)
{
    if (blackjack_started)
    {
        blackjackExit();
        blackjack_started = 0;
    }
}

static void StartGameplayTest(void)
{
    if (!gameplay_started)
    {
        for (int row = 0; row < GRID; row++)
        {
            for (int column = 0; column < GRID; column++)
            {
                gameplay_board_data[row][column] = ' ';
            }
        }
        gameplay_board_data[0][3] = 'K';
        gameplay_board_data[7][3] = 'k';

        gameplayBoard = InitBoard(gameplay_board_data);
        chessEngine_init(gameplayBoard);
        gameTurnState = TURN_PLAYER;
        moves = 10;
        tutorial_ability_selected = 0;
        tutorial_swap_start = 0;
        tutorial_dragging = 0;
        tutorial_dragged_card = -1;

        AddPieceToBoard(W_ROOK, 18);
        AddPieceToBoard(W_BISHOP, 33);
        AddPieceToBoard(W_KNIGHT, 47);
        AddPieceToBoard(W_QUEEN, 56);
        AddPieceToBoard(W_FIRSTPAWN, 62);
        AddPieceToBoard(B_ROOK, 87);
        AddPieceToBoard(B_BISHOP, 72);
        AddPieceToBoard(B_KNIGHT, 42);
        AddPieceToBoard(B_FIRSTPAWN, 27);
        gameplay_started = 1;
    }
}

static void stop_gameplay_test(void)
{
    if (gameplay_started)
    {
        isAOEActive = 0;
        tutorial_dragging = 0;
        tutorial_dragged_card = -1;
        chessEngine_exit();
        if (gameplayBoard != NULL)
        {
            for (int i = 0; i < GRID; i++)
            {
                free(gameplayBoard[i]);
            }
            free(gameplayBoard);
            gameplayBoard = NULL;
        }
        gameplay_started = 0;
    }
}

static void draw_mode_tabs(float mouseX, float mouseY, int clicked)
{
    const char* labels[3] = { "Cards", "Blackjack", "Gameplay" };
    float tabWidth = 180.0f;
    float tabHeight = 55.0f;
    float tabY = (float)CP_System_GetWindowHeight() - 45.0f;
    float gap = 20.0f;
    float startX = ((float)CP_System_GetWindowWidth() / 2.0f)
        - ((tabWidth * 3.0f + gap * 2.0f) / 2.0f) + (tabWidth / 2.0f);

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_TextSize(30.0f);
    CP_Settings_RectMode(CP_POSITION_CENTER);

    for (int i = 0; i < 3; i++)
    {
        modeButtons[i].label = labels[i];
        modeButtons[i].x = startX + i * (tabWidth + gap);
        modeButtons[i].y = tabY;
        modeButtons[i].width = tabWidth;
        modeButtons[i].height = tabHeight;
        modeButtons[i].baseColor = i == (int)active_mode
            ? CP_Color_Create(100, 150, 200, 255)
            : CP_Color_Create(70, 70, 75, 255);
        modeButtons[i].hoverColor = CP_Color_Create(140, 180, 220, 255);

        if (DrawButton(mouseX, mouseY, modeButtons[i]))
        {
            if (i == HOW_TO_CARDS)
            {
                stop_blackjack_test();
                stop_gameplay_test();
                active_mode = HOW_TO_CARDS;
            }
            else if (i == HOW_TO_BLACKJACK)
            {
                stop_gameplay_test();
                active_mode = HOW_TO_BLACKJACK;
                start_blackjack_test();
            }
            else
            {
                stop_blackjack_test();
                active_mode = HOW_TO_GAMEPLAY;
                StartGameplayTest();
            }
            selected_card = -1;
        }
    }
}

static void draw_card_mode(float windowWidth, float mouseX, float mouseY, int clicked)
{
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("SUMMON ABILITIES", windowWidth / 2.0f, 125.0f);
    CP_Font_DrawText("OTHER ABILITIES", windowWidth / 2.0f, 525.0f);

    if (selected_card < 0)
    {
        int summonSelection = draw_card_row(summonCards, HOW_TO_SUMMON_COUNT, windowWidth / 2.0f,
            310.0f, 150.0f, 210.0f, mouseX, mouseY, clicked);
        if (summonSelection >= 0)
        {
            selected_card = summonSelection;
            selected_is_summon = 1;
        }

        int otherSelection = draw_card_row(otherCards, HOW_TO_OTHER_COUNT, windowWidth / 2.0f,
            765.0f, 115.0f, 161.0f, mouseX, mouseY, clicked);
        if (otherSelection >= 0)
        {
            selected_card = otherSelection;
            selected_is_summon = 0;
        }
    }
    else
    {
        draw_detail_panel();
        if (DrawButton(mouseX, mouseY, closeButton) ||
            CP_Input_KeyTriggered(KEY_ESCAPE))
        {
            selected_card = -1;
        }
    }
}

static void draw_blackjack_mode(void)
{
    float windowWidth = (float)CP_System_GetWindowWidth();
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST BLACKJACK", windowWidth / 2.0f, 125.0f);
    start_blackjack_test();
    blackjackUpdate(windowWidth / 2.0f, windowWidth / 22.0f);

    float mouseX = (float)CP_Input_GetMouseX();
    float mouseY = (float)CP_Input_GetMouseY();
    float margin = windowWidth / 50.0f;
    if (margin < 10.0f) margin = 10.0f;
    float squareSize = windowWidth / 22.0f;
    float gap = windowWidth * 0.015f;
    if (gap < 12.0f) gap = 12.0f;
    if (gap > 24.0f) gap = 24.0f;
    float boardRight = windowWidth / 2.0f + 4.0f * squareSize;
    float availableWidth = windowWidth - margin - boardRight - gap;
    float top = (float)CP_System_GetWindowHeight() / 35.0f;
    float bottomMargin = (float)CP_System_GetWindowHeight() / 54.0f;
    float panelHeight = (float)CP_System_GetWindowHeight() - top - bottomMargin;
    float panelWidth = panelHeight * 429.0f / 878.0f;
    if (panelWidth > availableWidth) panelWidth = availableWidth;
    if (panelWidth < 220.0f) panelWidth = 220.0f;
    panelHeight = panelWidth * 878.0f / 429.0f;
    float left = windowWidth - margin - panelWidth;
    float buttonY = top + panelHeight * 0.94f;
    float buttonHeight = panelWidth * 0.42f * 131.0f / 399.0f;

    float hitX = left + panelWidth * 0.26f;
    float hitWidth = panelWidth * 0.42f;
    float standX = left + panelWidth * 0.74f;
    float standWidth = panelWidth * 0.42f;
    float playX = left + panelWidth / 2.0f;
    float playWidth = panelWidth * 0.90f;
    int playHover = mouseX >= playX - playWidth / 2.0f &&
        mouseX <= playX + playWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;
    int hitHover = mouseX >= hitX - hitWidth / 2.0f &&
        mouseX <= hitX + hitWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;
    int standHover = mouseX >= standX - standWidth / 2.0f &&
        mouseX <= standX + standWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;

    if (blackjackRoundActive())
    {
        if (hitHover)
        {
            draw_tooltip("HIT", "Draw one more card. Do not exceed 21.");
        }
        else if (standHover)
        {
            draw_tooltip("STAND", "Keep your current hand and let the dealer finish.");
        }
    }
    else if (blackjackRoundFinished())
    {
        if (playHover)
        {
            draw_tooltip("TRY AGAIN", "Start another Blackjack round. Winning awards an ability card.");
        }
    }
    else if (playHover)
    {
        draw_tooltip("START BLACKJACK",
            "Start a Blackjack round. Winning awards an ability card.");
    }
}

static void apply_tutorial_ability(abilityID ability, int boardPosition)
{
    PIECE_TYPE targetPiece = GetPieceTypeFromBoardPosition(boardPosition);

    if (ability >= ability_summonrook && ability <= ability_summonqueen)
    {
        PIECE_TYPE summonPiece = GetPieceByAbilityID(ability);
        if (targetPiece == EMPTY && isSummonOnValidPosition(boardPosition, summonPiece))
        {
            AddPieceToBoard(summonPiece, boardPosition);
        }
    }
    else if (ability >= ability_promotepawn && ability <= ability_promotequeen)
    {
        if (targetPiece != EMPTY && targetPiece % 10 != W_KING % 10)
        {
            PIECE_TYPE changedPiece = GetPieceByAbilityID(ability, targetPiece);
            if (changedPiece != EMPTY)
            {
                AddPieceToBoard(changedPiece, boardPosition);
            }
        }
    }
    else if (ability == ability_fireball)
    {
        std::list<int> area = GetNeighbourTiles(boardPosition, 1);
        for (int position : area)
        {
            RemovePieceFromBoard(position);
        }
    }
    else if (ability == ability_swap)
    {
        if (tutorial_swap_start == 0)
        {
            if (targetPiece != EMPTY && targetPiece % 10 != W_KING % 10)
            {
                tutorial_swap_start = boardPosition;
                StartSwap(boardPosition);
            }
        }
        else
        {
            if (boardPosition != tutorial_swap_start)
            {
                CompleteBotSwap(tutorial_swap_start, boardPosition);
            }
            tutorial_swap_start = 0;
        }
    }
    else if (ability == ability_extraturn)
    {
        moves++;
    }
}

static void draw_tutorial_card_tray(Board_Settings boardSettings)
{
    static const abilityID tutorialAbilities[13] =
    {
        ability_summonrook, ability_summonbishop, ability_summonpawn,
        ability_summonknight, ability_summonqueen,
        ability_fireball, ability_swap, ability_extraturn,
        ability_promotepawn, ability_promoterook, ability_promotebishop,
        ability_promoteknight, ability_promotequeen
    };

    float mouseX = (float)CP_Input_GetMouseX();
    float mouseY = (float)CP_Input_GetMouseY();
    int mouseTriggered = CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    int mouseReleased = CP_Input_MouseReleased(MOUSE_BUTTON_LEFT);
    float cardWidth = 72.0f;
    float cardHeight = 100.0f;
    float gap = 8.0f;
    float trayWidth = (13.0f * cardWidth) + (12.0f * gap);
    float firstX = ((float)CP_System_GetWindowWidth() / 2.0f) - (trayWidth / 2.0f) + (cardWidth / 2.0f);
    float cardY = (float)CP_System_GetWindowHeight() - 155.0f;
    gameplay_tooltip_title = NULL;
    gameplay_tooltip_detail[0] = '\0';

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    for (int i = 0; i < 13; i++)
    {
        how_to_card* card = i < HOW_TO_SUMMON_COUNT
            ? &summonCards[i]
            : &otherCards[i - HOW_TO_SUMMON_COUNT];
        float cardX = firstX + i * (cardWidth + gap);
        int over = card_selection(cardX, cardY, cardWidth, cardHeight, mouseX, mouseY);

        if (tutorial_dragging && tutorial_dragged_card == i)
        {
            CP_Settings_Fill(CP_Color_Create(255, 210, 100, 255));
            CP_Settings_Stroke(CP_Color_Create(255, 210, 100, 255));
            CP_Settings_StrokeWeight(4.0f);
        }
        else if (over)
        {
            CP_Settings_Fill(CP_Color_Create(180, 180, 190, 255));
            CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
            CP_Settings_StrokeWeight(2.0f);
        }
        else
        {
            CP_Settings_NoStroke();
        }

        if (card->image != NULL)
        {
            CP_Image_Draw(card->image, cardX, cardY, cardWidth, cardHeight, 255);
        }

        if (over && !tutorial_dragging)
        {
            gameplay_tooltip_title = card->name;
            if (card->cooldown[0] != '\0')
            {
                sprintf_s(gameplay_tooltip_detail, sizeof(gameplay_tooltip_detail), "%s  %s",
                    card->detail, card->cooldown);
            }
            else
            {
                sprintf_s(gameplay_tooltip_detail, sizeof(gameplay_tooltip_detail), "%s", card->detail);
            }
        }

        if (over && mouseTriggered && !tutorial_dragging)
        {
            tutorial_selected_ability = tutorialAbilities[i];
            tutorial_ability_selected = 1;
            tutorial_dragged_card = i;
            tutorial_dragging = 1;
            if (tutorialAbilities[i] != ability_swap)
            {
                tutorial_swap_start = 0;
            }
        }
    }

    if (tutorial_dragging)
    {
        how_to_card* draggedCard = tutorial_dragged_card < HOW_TO_SUMMON_COUNT
            ? &summonCards[tutorial_dragged_card]
            : &otherCards[tutorial_dragged_card - HOW_TO_SUMMON_COUNT];
        if (draggedCard->image != NULL)
        {
            CP_Image_Draw(draggedCard->image, mouseX, mouseY, cardWidth * 1.15f, cardHeight * 1.15f, 255);
        }

        if (tutorial_selected_ability <= ability_summonqueen)
        {
            DrawPiece(GetPieceByAbilityID(tutorial_selected_ability), boardSettings.squareSize, mouseX, mouseY, 0);
            DrawValidSummonArea(boardSettings, GetPieceByAbilityID(tutorial_selected_ability));
        }
        else if (tutorial_selected_ability == ability_fireball)
        {
            isAOEActive = 1;
        }

        if (mouseReleased)
        {
            int boardPosition = MouseToBoardPosition(boardSettings, mouseX, mouseY);
            if (boardPosition != 0)
            {
                apply_tutorial_ability(tutorial_selected_ability, boardPosition);
            }
            tutorial_dragging = 0;
            tutorial_dragged_card = -1;
            isAOEActive = 0;
        }
    }
    else
    {
        isAOEActive = 0;
    }

}

static void draw_gameplay_mode(void)
{
    float windowWidth = (float)CP_System_GetWindowWidth();
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST CARD EFFECTS", windowWidth / 2.0f, 125.0f);
    StartGameplayTest();

    Board_Settings tutorialBoardSettings = {};
    tutorialBoardSettings.squareSize = 70.0f;
    tutorialBoardSettings.positionX = windowWidth / 2.0f;
    tutorialBoardSettings.positionY = 390.0f;

    chessEngine_update(tutorialBoardSettings);
    draw_tutorial_card_tray(tutorialBoardSettings);
}

void how_to_play_init(void)
{
    CP_System_SetWindowTitle("How to Play");
    how_to_font = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(how_to_font);
    selected_card = -1;
    selected_is_summon = 0;
    active_mode = HOW_TO_CARDS;
    blackjack_started = 0;
    gameplay_started = 0;
    tutorial_dragging = 0;
    tutorial_dragged_card = -1;
    load_cards();

    backButton.label = "Back";
    backButton.x = 110.0f;
    backButton.y = 70.0f;
    backButton.width = 150.0f;
    backButton.height = 55.0f;
    backButton.baseColor = CP_Color_Create(70, 70, 75, 255);
    backButton.hoverColor = CP_Color_Create(200, 100, 100, 255);

    closeButton.baseColor = CP_Color_Create(70, 70, 75, 255);
    closeButton.hoverColor = CP_Color_Create(200, 100, 100, 255);
}

void how_to_play_update(void)
{
    CP_Graphics_ClearBackground(CP_Color_Create(35, 35, 40, 255));
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_NoStroke();

    float windowWidth = (float)CP_System_GetWindowWidth();
    float mouseX = (float)CP_Input_GetMouseX();
    float mouseY = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);

    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(60.0f);
    CP_Font_DrawText("HOW TO PLAY", windowWidth / 2.0f, 55.0f);

    CP_Settings_TextSize(30.0f);
    if (DrawButton(mouseX, mouseY, backButton))
    {
        CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
    }

    if (active_mode == HOW_TO_CARDS)
    {
        draw_card_mode(windowWidth, mouseX, mouseY, clicked);
    }
    else if (active_mode == HOW_TO_BLACKJACK)
    {
        draw_blackjack_mode();
    }
    else
    {
        draw_gameplay_mode();
    }

    draw_mode_tabs(mouseX, mouseY, clicked);

    if (active_mode == HOW_TO_GAMEPLAY &&
        gameplay_tooltip_title != NULL &&
        !tutorial_dragging)
    {
        draw_tooltip(gameplay_tooltip_title, gameplay_tooltip_detail);
    }
}

void how_to_play_exit(void)
{
    stop_blackjack_test();
    stop_gameplay_test();

    for (int i = 0; i < HOW_TO_SUMMON_COUNT; i++)
    {
        CP_Image_Free(summonCards[i].image);
        summonCards[i].image = NULL;
    }
    for (int i = 0; i < HOW_TO_OTHER_COUNT; i++)
    {
        CP_Image_Free(otherCards[i].image);
        otherCards[i].image = NULL;
    }
    CP_Font_Free(how_to_font);
}