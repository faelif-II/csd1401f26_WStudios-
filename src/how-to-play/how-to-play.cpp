#include "cprocessing.h"
#include "how-to-play.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../ChessEngine/chessengine.h"
#include "../Blackjack/blackjackengine.h"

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

            float candidateWidth = (float)strlen(candidate) * 28.0f * 0.55f;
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

static void LoadCards(void)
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
        gameplayBoardData[0][3] = 'k';
        gameplayBoardData[7][3] = 'K';

        gameplayBoard = InitBoard(gameplayBoardData);
        chessEngine_init(gameplayBoard);
        card_logic_init();
        gameTurnState = TURN_PLAYER;
        moves = 10;
        gameplayStarted = 1;
    }
}

static void StopGameplayTest(void)
{
    if (gameplayStarted)
    {
        card_logic_exit();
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
    CP_Font_DrawText("OTHER ABILITIES", windowWidth / 2.0f, 525.0f);

    if (selectedCard < 0)
    {
        int summonSelection = DrawCardRow(summonCards, HOW_TO_SUMMON_COUNT, windowWidth / 2.0f,
            310.0f, 150.0f, 210.0f, mouseX, mouseY, clicked);
        if (summonSelection >= 0)
        {
            selectedCard = summonSelection;
            selectedIsSummon = 1;
        }

        int otherSelection = DrawCardRow(otherCards, HOW_TO_OTHER_COUNT, windowWidth / 2.0f,
            765.0f, 115.0f, 161.0f, mouseX, mouseY, clicked);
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
            CP_Input_KeyTriggered(KEY_ESCAPE))
        {
            selectedCard = -1;
        }
    }
}

static void DrawBlackjackMode(void)
{
    float windowWidth = (float)CP_System_GetWindowWidth();
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST BLACKJACK", (float)CP_System_GetWindowWidth() / 2.0f, 125.0f);
    StartBlackjackTest();
    blackjackUpdate((float)CP_System_GetWindowWidth() / 2.0f,
        (float)CP_System_GetWindowWidth() / 22.0f);
}

static void DrawGameplayMode(void)
{
    CP_Settings_Fill(CP_Color_Create(160, 160, 165, 255));
    CP_Settings_TextSize(34.0f);
    CP_Font_DrawText("TEST CARD EFFECTS", (float)CP_System_GetWindowWidth() / 2.0f, 125.0f);
    StartGameplayTest();

    Board_Settings tutorialBoardSettings = {};
    tutorialBoardSettings.squareSize = 70.0f;
    tutorialBoardSettings.positionX = (float)CP_System_GetWindowWidth() / 2.0f;
    tutorialBoardSettings.positionY = 420.0f;

    chessEngine_update(tutorialBoardSettings);
    card_logic_update(tutorialBoardSettings, 1);
}

void how_to_play_init(void)
{
    CP_System_SetWindowTitle("How to Play");
    howToFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(howToFont);
    selectedCard = -1;
    selectedIsSummon = 0;
    activeMode = HOW_TO_CARDS;
    blackjackStarted = 0;
    gameplayStarted = 0;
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

    if (activeMode == HOW_TO_CARDS)
    {
        DrawCardMode(windowWidth, mouseX, mouseY, clicked);
    }
    else if (activeMode == HOW_TO_BLACKJACK)
    {
        DrawBlackjackMode();
    }
    else
    {
        DrawGameplayMode();
    }

    DrawModeTabs(mouseX, mouseY, clicked);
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