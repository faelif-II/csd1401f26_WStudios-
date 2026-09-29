#include "cprocessing.h"
#include "hexagons.h"
#include "Character.h"
#include "utils.h"

#include <stdio.h>
#include <list>

enum BATTLE_STATE
{
	TURN_PLAYER,
	TURN_ENEMY,
};

enum ACTION_STATE
{
	NONE,
	MOVE,
	ATTACK
};

// GLOBAL VARIABLES ====================================================================
Layout gameMapLayout = {
	Layout_Flat,
	CP_Vector_Set(80.0,80.0), // Set Size
	CP_Vector_Set(0.0,0.0), // Set Origin
	1 /* Set Isometric */
};

CharacterData playerData = {
	{ 0, 3, -3 },// Position
	100,		// Health
	2,			// Steps
	1,			// Actions
	PLAYER,		// Type
	"Player"	// Name
};

CharacterData enemyData = {
	{ 0, -2, 2 },// Position
	100,		// Health
	1,			// Steps
	1,			// Actions
	ENEMY,		// Type
	"Enemy"
};

CP_Vector screenSize; // Screen Size
CP_Vector mouseCoordinates; // Mouse Input

std::list<Hex> Map; // Map storage

CharacterData currentSelectedChar; // Current selected character
Hex currentSelectedHex = { -1, -1, -1 }; // Current selected Hex

std::list<CharacterData> characterList; // List of all characters in the game, use for turn order
std::list<CharacterData>::iterator characterListIt; // Points to the current line in list

BATTLE_STATE currentBattleState;
ACTION_STATE currentPlayerActionState;

int turnCounter = 0;
int roundCounter = 0;

// GLOBAL VARIABLES ====================================================================

// DEBUGGING USAGE =====================================================================
CP_Font debugFont;

void DebugMenuInit(void)
{
	debugFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
	CP_Font_Set(debugFont);
}

void DebugMenuUpdate(char string[], int index)
{
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
	CP_Settings_TextSize(30);
	CP_Font_DrawText(string, 50, 50 * index);

}

// DEBUGGING USAGE =====================================================================

// Validate if the selected tile contains a character
int IsHexContainsCharacter(Hex hex)
{
	for (auto& data : characterList)
	{
		if (Hex_IsEqual(hex, data.hexLocation))
		{
			return 1;
		}
	}

	return 0;
}

// Get the current character on data tile via mouse input
// This is if we already know if the selected character is in the input
CharacterData GetSelectedCharacter(Hex hex)
{
	for (auto& data : characterList)
	{
		if (Hex_IsEqual(hex, data.hexLocation))
		{
			return data;
		}
	}
}

// GAME BEHAVIOURS =================================================================
// Validity Check
int IsCharacterMoveValid(CharacterData charData, Hex hex)
{
	return Hex_Distance(charData.hexLocation, hex) <= charData.MovementSteps;
}

// Implement Movement
void Move_Character(CharacterData charData, Hex hex)
{
	for (auto& data : characterList)
	{
		if (charData.charType == data.charType)
		{
			data.hexLocation = hex;
			
		}
	}

	currentPlayerActionState = NONE;
}

void StartTurn()
{
	characterListIt = characterList.begin();
	currentPlayerActionState = NONE;
}

void NextTurn()
{
	turnCounter++;

	if (characterListIt != std::prev(characterList.end()))
	{
		characterListIt++;
		
	}
	else
	{
		characterListIt = characterList.begin();
		roundCounter++;
	}

	if (characterListIt->charType == PLAYER)
	{
		currentBattleState = TURN_PLAYER;
	}
	else if (characterListIt->charType == ENEMY)
	{
		currentBattleState = TURN_ENEMY;
	}
}

void GameTurn()
{
	CP_Color grey = CP_Color_Create(200, 200, 200, 255);
	CP_Color black = CP_Color_Create(0, 0, 0, 255);
	char text[10] = "Move To";
	char text2[10] = "Move";
	char text3[10] = "Next turn";
	int isOn = 0;

	switch (currentBattleState)
	{
	case TURN_PLAYER:
		if (IsHexContainsCharacter(currentSelectedHex))
		{
			isOn = CreateButton(150.0f, screenSize.y - 100.0f, grey, black, 50.0f, 50.0f, text2);
		}

		if (currentPlayerActionState != MOVE && isOn)
		{
			currentPlayerActionState = MOVE;
		}
		else if (currentPlayerActionState != NONE && isOn)
		{
			currentPlayerActionState = NONE;
		}
		
		switch (currentPlayerActionState)
		{
		case MOVE:
			if (CreateButton(375.0f, screenSize.y - 100.0f, grey, black, 50.0f, 50.0f, text))
			{
				Move_Character(currentSelectedChar, currentSelectedHex);

			}
			break;

		case ATTACK:

			break;
		}

		break;

	case TURN_ENEMY:
		currentPlayerActionState = NONE;

		break;
	}
	
	if (CreateButton(screenSize.x - 200.0f, screenSize.y - 100.0f, grey, black, 50.0f, 50.0f, text3))
	{
		NextTurn();
	}
}
// GAME BEHAVIOURS =================================================================

void RenderMap(Hex hex)
{
	char string[50] = { 0 };
	Hex hoveredHex = { 0, 0, 0 };

	Draw_Hexagon(gameMapLayout, hex, 0);

	if (currentPlayerActionState == MOVE) // Draw movement range
	{
		if (IsCharacterMoveValid(currentSelectedChar, hex))
		{
			Draw_Hexagon(gameMapLayout, hex, 1, CP_Color_Create(100, 100, 200, 200));
		}
	}

	if (Hex_IsEqual(Pixel_To_Hex(gameMapLayout, mouseCoordinates), hex)) // Draw hovered positions
	{
		sprintf_s(string, 50, "Hovered Coordinates: %d, %d, %d", hex.q, hex.r, hex.s);

		Draw_Hexagon(gameMapLayout, hex, 1, CP_Color_Create(50, 50, 50, 255));
	}
	else if (Hex_IsEqual(currentSelectedHex, hex)) // Draw Selected location
	{
		Draw_Hexagon(gameMapLayout, hex, 1, CP_Color_Create(50, 200, 50, 255));
	}

	for (auto& data : characterList)
	{
		if (Hex_IsEqual(data.hexLocation, hex)) // Draw Player location
		{
			switch (data.charType)
			{
				case PLAYER:
					Draw_Hexagon(gameMapLayout, hex, 1, CP_Color_Create(50, 50, 200, 255));
					break;
				case ENEMY:
					Draw_Hexagon(gameMapLayout, hex, 1, CP_Color_Create(200, 50, 50, 255));
					break;

			}
			
		}
	}





	DebugMenuUpdate(string, 1);
}

void Game_Init(void)
{
	screenSize = CP_Vector_Set(CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	gameMapLayout.origin = CP_Vector_Set(screenSize.x / 2.0, screenSize.y / 2.0);

	//Map = Hex_RectangleMap(0, 5, 7);
	Map = Hex_HexagonMap(3);

	DebugMenuInit();

	// Initalize all characters in a global list
	characterList.push_back(playerData);
	characterList.push_back(enemyData);

	StartTurn();
}

void Game_Update(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(255, 255, 255, 255));
	mouseCoordinates = CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY());

	char string[50] = { 0 };

	for (Hex hex : Map)
	{
		if (CP_Input_MouseClicked())
		{
			if (Hex_IsEqual(Pixel_To_Hex(gameMapLayout, mouseCoordinates), hex))
			{
				currentSelectedHex = hex;
			}
		}

		RenderMap(hex);
	}

	sprintf_s(string, 50, "Selected Coordinates: %d, %d, %d", currentSelectedHex.q, currentSelectedHex.r, currentSelectedHex.s);
	DebugMenuUpdate(string, 2);

	if (IsHexContainsCharacter(currentSelectedHex))
	{
		currentSelectedChar = GetSelectedCharacter(currentSelectedHex);

	}

	sprintf_s(string, 50, "Selected Character: %.10s", currentSelectedChar.name);
	DebugMenuUpdate(string, 3);

	GameTurn();

	sprintf_s(string, 50, "Current turn: %s, Turn: %d, Round: %d", characterListIt->name, turnCounter, roundCounter);
	DebugMenuUpdate(string, 4);
}



void Game_End(void)
{
	CP_Font_Free(debugFont);
}

