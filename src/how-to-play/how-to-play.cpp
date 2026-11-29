//---------------------------------------------------------
// file:    how-to-play.cpp
// author:  Richard
// email:   marzanrichardpaul.p@digipen.edu
//
// brief:   The main tutorial for the game. It contains
//          lots of crucial information for card details
//          and testing for both blackjack and chess gameplay.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "how-to-play.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../ChessEngine/chessengine.h"
#include "../Blackjack/blackjackengine.h"
#include <list>

#define HOW_TO_SUMMON_COUNT 5
#define HOW_TO_OTHER_COUNT 8

enum HowToMode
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
} HowToCard;

static HowToCard summonCards[HOW_TO_SUMMON_COUNT];
static HowToCard otherCards[HOW_TO_OTHER_COUNT];
static CP_Font howToFont;
static button backButton;
static button closeButton;
static button modeButtons[3];
static int selectedCard = -1;
static int selectedIsSummon = 0;
static HowToMode activeMode = HOW_TO_CARDS;
static char gameplayBoardData[GRID][GRID];
static char** gameplayBoard = NULL;
static int blackjackStarted = 0;
static int gameplayStarted = 0;
static abilityID tutorialSelectedAbility = ability_summonrook;
static int tutorialAbilitySelected = 0;
static int tutorialSwapStart = 0;
static int tutorialDragging = 0;
static int tutorialDraggedCard = -1;
static const char* gameplayTooltipTitle = NULL;
static char gameplayTooltipDetail[256] = "";
static CP_Image tutorialImgZoomIn;

static void DrawWrappedText(const char* text, float x, float y, float maxWidth, float lineHeight)
{
    char line[256] = "";
    char word[64] = "";

    for (const char* character = text; ; character++)
    {
        if (*character == ' ' || *character == '\0')
        {
            char candidate[256];
            if (line[0] == '\0')
            {
                sprintf_s(candidate, sizeof(candidate), "%s", word);
            }
            else
            {
                sprintf_s(candidate, sizeof(candidate), "%s %s", line, word);
            }

            float candidateWidth = (float)strlen(candidate) * 10.5f;
            if (line[0] != '\0' && candidateWidth > maxWidth)
            {
                CP_Font_DrawText(line, x, y);
                y += lineHeight;
                sprintf_s(line, sizeof(line), "%s", word);
            }
            else
            {
                sprintf_s(line, sizeof(line), "%s", candidate);
            }

            word[0] = '\0';
            if (*character == '\0')
            {
                break;
            }
        }
        else
        {
            size_t wordLength = strlen(word);
            if (wordLength + 1 < sizeof(word))
            {
                word[wordLength] = *character;
                word[wordLength + 1] = '\0';
            }
        }
    }

    if (line[0] != '\0')
    {
        CP_Font_DrawText(line, x, y);
    }
}

static void DrawTooltipText(const char* title, const char* detail)
{
    if (title == NULL && (detail == NULL || detail[0] == '\0'))
    {
        return;
    }

    float mouseX = (float)CP_Input_GetMouseX();
    float mouseY = (float)CP_Input_GetMouseY();
    float width = 390.0f;
    float height = 136.0f;
    float x = mouseX + 210.0f;
    float y = mouseY - 85.0f;
    float windowWidth = (float)CP_System_GetWindowWidth();
    float windowHeight = (float)CP_System_GetWindowHeight();

    if (x + width / 2.0f > windowWidth - 15.0f)
    {
        x = mouseX - 210.0f;
    }
    if (y - height / 2.0f < 15.0f)
    {
        y = mouseY + 85.0f;
    }
    if (y + height / 2.0f > windowHeight - 15.0f)
    {
        y = windowHeight - height / 2.0f - 15.0f;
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

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(20.0f);
    if (title != NULL)
    {
        CP_Font_DrawText(title, x, y - 38.0f);
    }
    CP_Settings_TextSize(15.0f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    if (detail != NULL)
    {
        char line1[256] = "";
        char line2[256] = "";
        char line3[256] = "";
        size_t length = strlen(detail);

        if (length <= 38)
        {
            sprintf_s(line1, sizeof(line1), "%s", detail);
        }
        else
        {
            size_t split = 38;
            while (split > 0 && detail[split] != ' ')
            {
                split--;
            }
            if (split == 0)
            {
                split = 38;
            }

            sprintf_s(line1, sizeof(line1), "%.*s", (int)split, detail);

            const char* remaining = detail + split;
            while (*remaining == ' ')
            {
                remaining++;
            }
            size_t remainingLength = strlen(remaining);
            if (remainingLength <= 38)
            {
                sprintf_s(line2, sizeof(line2), "%s", remaining);
            }
            else
            {
                split = 38;
                while (split > 0 && remaining[split] != ' ')
                {
                    split--;
                }
                if (split == 0)
                {
                    split = 38;
                }
                sprintf_s(line2, sizeof(line2), "%.*s", (int)split, remaining);
                const char* finalLine = remaining + split;
                while (*finalLine == ' ')
                {
                    finalLine++;
                }
                sprintf_s(line3, sizeof(line3), "%s", finalLine);
            }
        }

        if (line1[0] != '\0')
        {
            CP_Font_DrawText(line1, x, y + 2.0f);
        }
        if (line2[0] != '\0')
        {
            CP_Font_DrawText(line2, x, y + 22.0f);
        }
        if (line3[0] != '\0')
        {
            CP_Font_DrawText(line3, x, y + 42.0f);
        }
    }
}

static void LoadCards(void)
{
    summonCards[0] = { "SUMMON ROOK", "Assets/Cards/Summon_Card_Rook.png",
        "Places a Rook in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[1] = { "SUMMON BISHOP", "Assets/Cards/Summon_Card_Bishop.png",
        "Places a Bishop in an empty square in the player's summon area", "Cooldown: 2 turns", NULL };
    summonCards[2] = { "SUMMON PAWN", "Assets/Cards/Summon_Card_Pawn.png",
        "Places a Pawn in an empty square in the player's summon area", "Cooldown: 0 turns", NULL };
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

static int DrawCardRow(HowToCard cards[], int count, float centerX, float y, float cardWidth, float cardHeight,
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

static void DrawDetailPanel(void)
{
    if (selectedCard < 0)
    {
        return;
    }

    HowToCard* card = selectedIsSummon ? &summonCards[selectedCard] : &otherCards[selectedCard];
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
    DrawWrappedText(card->detail, panelX - 130.0f, panelY - 90.0f, 510.0f, 38.0f);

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

static void StartBlackjackTest(void)
{
    if (!blackjackStarted)
    {
        blackjackInit(false);
        for (int i = 1; i < 1000; i++)
        {
            blackjackAddCoin(0);
        }
        blackjackStarted = 1;
    }
}

static void StopBlackjackTest(void)
{
    if (blackjackStarted)
    {
        blackjackExit();
        blackjackStarted = 0;
    }
}

static void StartGameplayTest(void)
{
    if (!gameplayStarted)
    {
        for (int row = 0; row < GRID; row++)
        {
            for (int column = 0; column < GRID; column++)
            {
                gameplayBoardData[row][column] = ' ';
            }
        }

        gameplayBoardData[0][3] = 'K';
        gameplayBoardData[7][3] = 'k';

        gameplayBoard = InitBoard(gameplayBoardData);
        chessEngine_init(gameplayBoard);
        gameTurnState = TURN_PLAYER;
        blackMoves = 10;
        whiteMoves = 10;
        turnTimer = 1000000.0f;
        tutorialAbilitySelected = 0;
        tutorialSwapStart = 0;
        tutorialDragging = 0;
        tutorialDraggedCard = -1;

        AddPieceToBoard(W_ROOK, 18);
        AddPieceToBoard(W_BISHOP, 33);
        AddPieceToBoard(W_KNIGHT, 47);
        AddPieceToBoard(W_QUEEN, 56);
        AddPieceToBoard(W_FIRSTPAWN, 62);
        AddPieceToBoard(B_ROOK, 87);
        AddPieceToBoard(B_BISHOP, 72);
        AddPieceToBoard(B_KNIGHT, 42);
        AddPieceToBoard(B_FIRSTPAWN, 27);
        gameplayStarted = 1;
    }
}

static void StopGameplayTest(void)
{
    if (gameplayStarted)
    {
        isAOEActive = 0;
        tutorialDragging = 0;
        tutorialDraggedCard = -1;
        chessEngine_exit();
        gameplayStarted = 0;
    }
}

static void DrawModeTabs(float mouseX, float mouseY, int clicked)
{
    const char* labels[3] = { "Cards", "Blackjack", "Gameplay" };
    float tabWidth = 180.0f;
    float tabHeight = 55.0f;
    float tabY = (float)CP_System_GetWindowHeight() - 45.0f;
    float gap = 20.0f;
    float startX = ((float)CP_System_GetWindowWidth() / 2.0f)
        - ((tabWidth * 3.0f + gap * 2.0f) / 2.0f) + (tabWidth / 2.0f);

    for (int i = 0; i < 3; i++)
    {
        modeButtons[i].label = labels[i];
        modeButtons[i].x = startX + i * (tabWidth + gap);
        modeButtons[i].y = tabY;
        modeButtons[i].width = tabWidth;
        modeButtons[i].height = tabHeight;
        modeButtons[i].baseColor = i == (int)activeMode
            ? CP_Color_Create(100, 150, 200, 255)
            : CP_Color_Create(70, 70, 75, 255);
        modeButtons[i].hoverColor = CP_Color_Create(140, 180, 220, 255);

        if (DrawButton(mouseX, mouseY, modeButtons[i]))
        {
            if (i == HOW_TO_CARDS)
            {
                StopBlackjackTest();
                StopGameplayTest();
                activeMode = HOW_TO_CARDS;
            }
            else if (i == HOW_TO_BLACKJACK)
            {
                StopGameplayTest();
                activeMode = HOW_TO_BLACKJACK;
                StartBlackjackTest();
            }
            else
            {
                StopBlackjackTest();
                activeMode = HOW_TO_GAMEPLAY;
                StartGameplayTest();
            }
            selectedCard = -1;
        }
    }
}

static void DrawCardMode(float windowWidth, float mouseX, float mouseY, int clicked)
{
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("SUMMON ABILITIES", windowWidth / 2.0f, 125.0f);
    CP_Font_DrawText("OTHER ABILITIES", windowWidth / 2.0f, 500.0f);

    if (selectedCard < 0)
    {
        int summonSelection = DrawCardRow(summonCards, HOW_TO_SUMMON_COUNT, windowWidth / 2.0f,
            310.0f, (635.0f * 0.3f), (889.0f * 0.3f), mouseX, mouseY, clicked);
        if (summonSelection >= 0)
        {
            selectedCard = summonSelection;
            selectedIsSummon = 1;
        }

        int otherSelection = DrawCardRow(otherCards, HOW_TO_OTHER_COUNT, windowWidth / 2.0f,
            665.0f, (635.0f * 0.25f), (889.0f * 0.25f), mouseX, mouseY, clicked);
        if (otherSelection >= 0)
        {
            selectedCard = otherSelection;
            selectedIsSummon = 0;
        }
    }
    else
    {
        DrawDetailPanel();
        if (DrawButton(mouseX, mouseY, closeButton) ||
            CP_Input_KeyTriggered(KEY_ESCAPE) || CP_Input_KeyTriggered(KEY_Q))
        {
            selectedCard = -1;
        }
    }
}

static void DrawBlackjackMode(float mouseX, float mouseY)
{
    float windowWidth = (float)CP_System_GetWindowWidth();
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST BLACKJACK", windowWidth / 2.0f, 125.0f);
    StartBlackjackTest();
    blackjackUpdate();

    float panelWidth = 460.0f;
    float panelHeight = panelWidth * 878.0f / 429.0f;
    if (windowWidth != 1600.0f)
    {
        panelWidth = panelHeight = 0.0f;
    }

    if (windowWidth >= 1600.0f)
    {
        panelWidth = 460.0f;
        panelHeight = panelWidth * 878.0f / 429.0f;
    }
    float left = windowWidth - 20.0f - panelWidth;
    float top = 0.0f;
    panelHeight = panelWidth * 878.0f / 429.0f;
    float buttonY = top + panelHeight * 0.92f;
    float buttonHeight = panelWidth * 0.42f * 131.0f / 399.0f;

    float hitX = left + panelWidth * 0.26f;
    float hitWidth = panelWidth * 0.42f;
    float standX = left + panelWidth * 0.74f;
    float standWidth = panelWidth * 0.42f;
    float playX = left + panelWidth / 2.0f;
    float playWidth = panelWidth * 0.90f;

    int hitHover = mouseX >= hitX - hitWidth / 2.0f &&
        mouseX <= hitX + hitWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;
    int standHover = mouseX >= standX - standWidth / 2.0f &&
        mouseX <= standX + standWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;
    int playHover = mouseX >= playX - playWidth / 2.0f &&
        mouseX <= playX + playWidth / 2.0f &&
        mouseY >= buttonY - buttonHeight / 2.0f &&
        mouseY <= buttonY + buttonHeight / 2.0f;

    if (blackjackRoundActive())
    {
        if (hitHover)
        {
            DrawTooltipText("HIT", "Draw one more card. Avoid going over 21.");
        }
        else if (standHover)
        {
            DrawTooltipText("STAND", "Keep your current hand and let the dealer finish.");
        }
    }
    else if (playHover)
    {
        if (blackjackRoundFinished())
        {
            DrawTooltipText("TRY AGAIN", "Start another round. A win awards an ability card.");
        }
        else
        {
            DrawTooltipText("START BLACKJACK", "Start a round. A win awards an ability card.");
        }
    }
}

static void ApplyTutorialAbility(abilityID ability, int boardPosition)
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
        if (targetPiece != EMPTY && targetPiece % 10 != W_KING % 10 &&
            targetPiece % 10 != B_KING % 10)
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
        if (tutorialSwapStart == 0)
        {
            if (targetPiece != EMPTY && targetPiece % 10 != W_KING % 10 &&
                targetPiece % 10 != B_KING % 10)
            {
                tutorialSwapStart = boardPosition;
                StartSwap(boardPosition);
            }
        }
        else
        {
            PIECE_TYPE endPiece = GetPieceTypeFromBoardPosition(boardPosition);
            if (boardPosition != tutorialSwapStart && endPiece != EMPTY &&
                endPiece % 10 != W_KING % 10 && endPiece % 10 != B_KING % 10)
            {
                CompleteBotSwap(tutorialSwapStart, boardPosition);
            }
            else
            {
                // A Swap requires two valid non-King pieces.
            }
            tutorialSwapStart = 0;
        }
    }
    else if (ability == ability_extraturn)
    {
        blackMoves++;
    }
}

static void DrawTutorialCardTray(Board_Settings boardSettings)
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
    float cardWidth = (635.0f * 0.17f);
    float cardHeight = (889.0f * 0.17f);
    float gap = 10.0f;
    float trayWidth = (13.0f * cardWidth) + (12.0f * gap);
    float firstX = ((float)CP_System_GetWindowWidth() / 2.0f)
        - (trayWidth / 2.0f) + (cardWidth / 2.0f);
    float cardY = (float)CP_System_GetWindowHeight() - 150.0f;
    gameplayTooltipTitle = NULL;
    gameplayTooltipDetail[0] = '\0';

    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    for (int i = 0; i < 13; i++)
    {
        HowToCard* card = i < HOW_TO_SUMMON_COUNT
            ? &summonCards[i]
            : &otherCards[i - HOW_TO_SUMMON_COUNT];
        float cardX = firstX + i * (cardWidth + gap);
        int over = card_selection(cardX, cardY, cardWidth, cardHeight, mouseX, mouseY);

        if (tutorialDragging && tutorialDraggedCard == i)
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

        if (over && !tutorialDragging)
        {
            gameplayTooltipTitle = card->name;
            tutorialImgZoomIn = card->image;
            if (card->cooldown[0] != '\0')
            {
                sprintf_s(gameplayTooltipDetail, sizeof(gameplayTooltipDetail),
                    "%s  %s", card->detail, card->cooldown);
            }
            else
            {
                sprintf_s(gameplayTooltipDetail, sizeof(gameplayTooltipDetail),
                    "%s", card->detail);
            }
        }

        if (over && mouseTriggered && !tutorialDragging)
        {
            tutorialSelectedAbility = tutorialAbilities[i];
            tutorialAbilitySelected = 1;
            tutorialDraggedCard = i;
            tutorialDragging = 1;
            if (tutorialAbilities[i] != ability_swap)
            {
                tutorialSwapStart = 0;
            }
        }
    }

    if (tutorialDragging)
    {
        HowToCard* draggedCard = tutorialDraggedCard < HOW_TO_SUMMON_COUNT
            ? &summonCards[tutorialDraggedCard]
            : &otherCards[tutorialDraggedCard - HOW_TO_SUMMON_COUNT];

        int boardPos;
        if (boardPos = MouseToBoardPosition(boardSettings, mouseX, mouseY))
        {
            if (tutorialSelectedAbility <= ability_summonqueen)
            {
                PIECE_TYPE piece = GetPieceByAbilityID(tutorialSelectedAbility);
                DrawPiece(piece, boardSettings.squareSize, mouseX, mouseY, 0);
                DrawValidSummonArea(boardSettings, piece);
            }
            else if (tutorialSelectedAbility == ability_fireball)
            {
                isAOEActive = 1;
            }

            
        }
        else
        {
            if (draggedCard->image != NULL)
            {
                CP_Image_Draw(draggedCard->image, mouseX, mouseY,
                    cardWidth * 1.15f, cardHeight * 1.15f, 255);
            }
        }

        if (mouseReleased)
        {
            ApplyTutorialAbility(tutorialSelectedAbility, boardPos);
            tutorialDragging = 0;
            tutorialDraggedCard = -1;
            isAOEActive = 0;

        }
        
    }
    else
    {
        
        isAOEActive = 0;
    }
}

static void DrawGameplayMode(float mouseX, float mouseY)
{
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST CARD EFFECTS", (float)CP_System_GetWindowWidth() / 2.0f, 125.0f);
    StartGameplayTest();
    turnTimer = 1000000.0f;

    Board_Settings boardSettings = {};
    boardSettings.squareSize = 80.0f;
    boardSettings.positionX = (float)CP_System_GetWindowWidth() / 2.0f;
    boardSettings.positionY = 345.0f;

    chessEngine_update(boardSettings);
    DrawTutorialCardTray(boardSettings);

    (void)mouseX;
    (void)mouseY;
}

void how_to_play_init(void)
{
    howToFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(howToFont);
    selectedCard = -1;
    selectedIsSummon = 0;
    activeMode = HOW_TO_CARDS;
    blackjackStarted = 0;
    gameplayStarted = 0;
    tutorialDragging = 0;
    tutorialDraggedCard = -1;
    tutorialSwapStart = 0;
    gameplayTooltipTitle = NULL;
    gameplayTooltipDetail[0] = '\0';
    LoadCards();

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
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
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

    if (activeMode == HOW_TO_CARDS)
    {
        DrawCardMode(windowWidth, mouseX, mouseY, clicked);
    }
    else if (activeMode == HOW_TO_BLACKJACK)
    {
        DrawBlackjackMode(mouseX, mouseY);
    }
    else
    {
        DrawGameplayMode(mouseX, mouseY);
    }

    DrawModeTabs(mouseX, mouseY, clicked);

    if (activeMode == HOW_TO_GAMEPLAY &&
        gameplayTooltipTitle != NULL &&
        !tutorialDragging)
    {
        DrawTooltipText(gameplayTooltipTitle, gameplayTooltipDetail);

        float windowheight = (float)CP_System_GetWindowHeight();
        if (CP_Input_KeyDown(KEY_LEFT_SHIFT) || CP_Input_MouseDown(MOUSE_BUTTON_RIGHT)) { // enlarge and view card
            CP_Settings_Fill(CP_Color_Create(0, 0, 0, 200));
            CP_Graphics_DrawRect(windowWidth / 2.0f, windowheight / 2.0f, windowWidth, windowheight); // translucent black background
            CP_Image_Draw(tutorialImgZoomIn, windowWidth / 2.0f, windowheight / 2.0f, cardwidth * 3.0f, cardheight * 3.0f, 255); // BIG card
        }
    }
}

void how_to_play_exit(void)
{
    StopBlackjackTest();
    StopGameplayTest();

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
    CP_Font_Free(howToFont);
}