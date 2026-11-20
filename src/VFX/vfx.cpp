#include "cprocessing.h"
#include "vfx.h"
#include "../Animation/animation.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

//#define STB_IMAGE_WRITE_IMPLEMENTATION
//#include "../stb_image_write.h"

#define GLOW_OFFSET 50.0f
#define MAX_PARTICLES 200

typedef struct Particle {
	float x, y;
	float vx, vy;
	float size;
	float life, maxLife;
	int active;
	CP_Color color;
};

typedef struct ParticleSystem {
	Particle particles[MAX_PARTICLES] = {0};
	int count = 0;
};

const char* vfxGlowPath[4] = {	"Assets/VFX/VFX_Glow.png",
								"Assets/VFX/VFX_Glow_Orange.png",
								"Assets/VFX/VFX_Glow_Purple.png",
								"Assets/VFX/VFX_Glow_Red.png"
							};

const char* vfxVignettePath = "Assets/VFX/VFX_Vinette_Red.png";
const char* vfxCoinPath = "Assets/Background/Background_Blackjack_Coin.png";

CP_Image vfxGlow[4];
CP_Image vfxVignette;
CP_Image vfxCoin;

void VFX_Init()
{
	for (int i = 0; i < 4; i++)
	{
		vfxGlow[i] = CP_Image_Load(vfxGlowPath[i]);
	}

	vfxVignette = CP_Image_Load(vfxVignettePath);
	vfxCoin = CP_Image_Load(vfxCoinPath);
}

void VFX_Exit()
{
	for (int i = 0; i < 4; i++)
	{
		CP_Image_Free(vfxGlow[i]);
	}

	CP_Image_Free(vfxVignette);
	CP_Image_Free(vfxCoin);
}

void Draw_Glow(float posX, float posY, float width, float height, float pulseRate, VFXGLOWCOLOR color)
{
	// @TODO: Store new color data after generation
	//int arraySize = CP_Image_GetWidth(vfxGlow) * CP_Image_GetHeight(vfxGlow);

	//CP_Color* colorArray = (CP_Color*)malloc(arraySize * sizeof(CP_Color));

	//CP_Image_GetPixelData(vfxGlow, colorArray);

	//if (colorArray != NULL)
	//{
	//	for (int i = 0; i < arraySize; i++)
	//	{
	//		if (colorArray[i].a > 0)
	//		{
	//			colorArray[i] = CP_Color_Create(color.r, color.g, color.b, colorArray[i].a);
	//		}
	//	}
	//}

	//CP_Image_UpdatePixelData(vfxGlow, colorArray);
	//free(colorArray);

	CP_Image_Draw(vfxGlow[color], posX, posY, width + (GLOW_OFFSET * sinf(CP_System_GetSeconds() * pulseRate)),
		height + (GLOW_OFFSET * sinf(CP_System_GetSeconds() * pulseRate)), 255);
}

// WILL REMOVE!!!!!!
//void Create_Glow_File(CP_Color color)
//{
//	// @TODO: Store new color data after generation
//	int width = CP_Image_GetWidth(vfxGlow[0]);
//	int height = CP_Image_GetHeight(vfxGlow[0]);
//	int channels = 4;
//	int arraySize = width * height;
//
//	CP_Color* colorArray = (CP_Color*)malloc(arraySize * sizeof(CP_Color));
//
//	CP_Image_GetPixelData(vfxGlow[0], colorArray);
//
//	if (colorArray != NULL)
//	{
//		for (int i = 0; i < arraySize; i++)
//		{
//			colorArray[i] = CP_Color_Create(color.r, color.g, color.b, 255 - CP_Math_ClampInt(colorArray[i].a * 2,0,255));
//		}
//	}
//
//	//CP_Image_UpdatePixelData(vfxGlow, colorArray);
//
//	uint8_t* pixels = (uint8_t*)malloc(arraySize * channels);
//	if (!pixels) return;
//
//	for (int y = 0; y < height; y++) {
//		for (int x = 0; x < width; x++) {
//			int index = (y * width + x) * channels;
//			pixels[index + 0] = (uint8_t)colorArray[y * width + x].r;       // Red
//			pixels[index + 1] = colorArray[y * width + x].g;                // Green
//			pixels[index + 2] = (uint8_t)colorArray[y * width + x].b;       // Blue
//			pixels[index + 3] = colorArray[y * width + x].a;              // Alpha (255 = opaque)
//		}
//	}
//	
//	int stride = width * channels;
//	stbi_write_png("output.png", width, height, channels, pixels, stride);
//	
//	free(colorArray);
//	free(pixels);
//}



void ParticleSystem_Emit(ParticleSystem* ps, float x, float y, float vx, float vy, float life, float size, CP_Color color = CP_Color_Create(255,255,255,255))
{
	for (int i = 0; i < MAX_PARTICLES; i++) {

		if (!(ps->particles[i].active)) 
		{
			ps->particles[i].x = x;
			ps->particles[i].y = y;
			ps->particles[i].vx = vx;
			ps->particles[i].vy = vy;
			ps->particles[i].life = life;
			ps->particles[i].maxLife = life;
			ps->particles[i].size = size;
			ps->particles[i].active = 1;
			ps->particles[i].color = color;
			(ps->count)++;
			break;
		};
		
	}
}

void ParticleSystem_Update(ParticleSystem* ps)
{
	for (int i = 0; i < MAX_PARTICLES; i++) {
		Particle* p = &ps->particles[i];
		if (!(p->active)) continue;
		else
		{
			p->x += p->vx * CP_System_GetDt();
			p->y += p->vy * CP_System_GetDt();

			p->life -= CP_System_GetDt();
		}

		if (p->life <= 0.0f)
		{
			p->active = 0;
			(ps->count)--;
		}
	}
}

ParticleSystem bubbleParticleSystem;
void Generate_Bubbles(float posX, float posY, float particleSize, float width, float height, float generateAmount, float flySpeed, float deathTime, CP_Color color)
{
	
	while (bubbleParticleSystem.count < generateAmount)
	{
		ParticleSystem_Emit(&bubbleParticleSystem, posX + CP_Random_RangeFloat(-width / 2.0f, width / 2.0f),
			posY + CP_Random_RangeFloat(-height / 2.0f, height / 2.0f), 0, 
			- CP_Random_RangeFloat(flySpeed * 0.2f, flySpeed), 
			CP_Random_RangeFloat(deathTime * 0.2f, deathTime),
			CP_Random_RangeFloat(particleSize * 0.2f, particleSize));
	}

	ParticleSystem_Update(&bubbleParticleSystem);
	
	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(bubbleParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));
			CP_Settings_Fill(clr);
			CP_Graphics_DrawCircle(p->x, p->y, p->size);
		}

	}
}

ParticleSystem ExplosionParticleSystem;
int toGenerateExplosionAmount = 0;
void Generate_Explosion(float posX, float posY, float speed, float deathTime, CP_Color color, int generateOnly)
{
	while (toGenerateExplosionAmount)
	{
		ParticleSystem_Emit(&ExplosionParticleSystem, posX, posY, 0, 0, deathTime, 0, color);
		toGenerateExplosionAmount--;
	}

	if (generateOnly)
		return;

	ParticleSystem_Update(&ExplosionParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(ExplosionParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(p->color.r, p->color.g, p->color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));
			p->size += speed;
			CP_Settings_NoFill();
			//CP_Settings_EllipseMode(CP_POSITION_CENTER);
			CP_Settings_Stroke(clr);
			CP_Settings_StrokeWeight(CP_Math_LerpFloat(5, 50, p->life / p->maxLife));
			CP_Graphics_DrawCircle(p->x, p->y, p->size);
			
		}
	}

	CP_Settings_NoStroke();
}

ParticleSystem GroundPlaceParticleSystem;
float groundPlacePosX = 0;
float groundPlacePosY = 0;
int groundPlaceToGenerateAmount = 0;

void Generate_GroundPlace(float size, float speed, float deathTime, CP_Color color)
{
	while (groundPlaceToGenerateAmount)
	{
		int angleDeg = CP_Random_RangeInt(0, 360); // Random range between 0 to 360 degrees
		ParticleSystem_Emit(&GroundPlaceParticleSystem, groundPlacePosX, groundPlacePosY, 
			sinf(CP_Math_Radians(angleDeg)) * speed, cosf(CP_Math_Radians(angleDeg)) * speed, 
			CP_Random_RangeFloat(deathTime / 2,deathTime), size, color);
		groundPlaceToGenerateAmount--;
	}

	ParticleSystem_Update(&GroundPlaceParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(GroundPlaceParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(p->color.r, p->color.g, p->color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));

			p->vx += (p->vx > 0 ? - CP_System_GetDt() : CP_System_GetDt()) * speed * 2.0f;
			p->vy += (p->vy > 0 ? - CP_System_GetDt() : CP_System_GetDt()) * speed * 2.0f;

			CP_Settings_Fill(clr);
			CP_Settings_NoStroke();
			CP_Graphics_DrawRect(p->x, p->y, p->size, p->size);
		}
	}
}

ParticleSystem FlamesFlickerParticleSystem;
float flamesFlickerGenerateTimer = 0;
int isFlamesRunning = 0;
void Generate_FlamesFlicker(float posX, float posY, float size, float speed, float deathTime, float generateAmount, float generateRate, CP_Color color)
{
	while (FlamesFlickerParticleSystem.count < generateAmount && flamesFlickerGenerateTimer <= 0 && isFlamesRunning)
	{
		flamesFlickerGenerateTimer = CP_Random_RangeFloat(0, generateRate);
		ParticleSystem_Emit(&FlamesFlickerParticleSystem,CP_Random_RangeFloat(-20.0f, 20.0f) + posX, posY,
			0,-speed, CP_Random_RangeFloat(deathTime / 2, deathTime), size, color);
	}

	if (flamesFlickerGenerateTimer > 0)
	{
		flamesFlickerGenerateTimer -= CP_System_GetDt();
	}

	ParticleSystem_Update(&FlamesFlickerParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(FlamesFlickerParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(CP_Math_LerpInt(p->color.r, 0, 1 - p->life / p->maxLife), 
				CP_Math_LerpInt(p->color.g, 0, 1 - p->life / p->maxLife),
				CP_Math_LerpInt(p->color.b, 0, 1 - p->life / p->maxLife),
				CP_Math_LerpInt(0, 255, p->life / p->maxLife));

			//p->vx += (p->vx > 0 ? -CP_System_GetDt() : CP_System_GetDt()) * speed * 2.0f;
			//p->vy += (p->vy > 0 ? -CP_System_GetDt() : CP_System_GetDt()) * speed * 2.0f;

			p->size = CP_Math_LerpFloat(0, size, p->life / p->maxLife);

			CP_Settings_Fill(clr);
			CP_Settings_NoStroke();
			CP_Graphics_DrawRect(p->x, p->y, p->size, p->size);
		}
	}
}

ParticleSystem AddPopupParticleSystem;
int addPopupToGenerateAmount = 0;
void Generate_AddPopup(float posX, float posY, float size, float speed, float deathTime, CP_Color color)
{
	while (addPopupToGenerateAmount)
	{
		ParticleSystem_Emit(&AddPopupParticleSystem, posX, posY, 0, -speed, deathTime, size, color);
		addPopupToGenerateAmount--;
	}

	ParticleSystem_Update(&AddPopupParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(AddPopupParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));
			CP_Settings_Fill(clr);
			CP_Settings_TextSize(size);
			CP_Font_DrawText("+1", p->x, p->y);
			CP_Image_Draw(vfxCoin, p->x - size, p->y, CP_Image_GetWidth(vfxCoin), CP_Image_GetHeight(vfxCoin), CP_Math_LerpInt(0, 255, p->life / p->maxLife));
		}

	}
}

ParticleSystem triangleParticleSystem;
void Generate_Triangles(float posX, float posY, float particleSize, float width, float generateAmount, float flySpeed, float deathTime, CP_Color color, bool emit)
{

	while (emit && triangleParticleSystem.count < generateAmount)
	{
		ParticleSystem_Emit(&triangleParticleSystem, posX + CP_Random_RangeFloat(-width / 2.0f, width / 2.0f),
			posY, 0,
			-CP_Random_RangeFloat(flySpeed * 0.2f, flySpeed),
			CP_Random_RangeFloat(deathTime * 0.2f, deathTime),
			CP_Random_RangeFloat(particleSize * 0.2f, particleSize));
	}

	ParticleSystem_Update(&triangleParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(triangleParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 180, p->life / p->maxLife));
			CP_Settings_Fill(clr);

			float s = p->size;
			float shaftH = s * 0.8f; // the rectangle below the triangle
			float shaftW = s * 0.25f;

			float baseY = p->y - shaftH;

			CP_Graphics_DrawTriangle(p->x, baseY - s, p->x - s * 0.577f, baseY, p->x + s * 0.577f, baseY); // arrow head
			CP_Graphics_DrawQuad(p->x - shaftW, baseY, p->x + shaftW, baseY, p->x + shaftW, p->y, p->x - shaftW, p->y); // arrow body
		}

	}
}

ParticleSystem CrossParticleSystem;
void Generate_Cross(float posX, float posY, float particleSize, float width, float generateAmount, float flySpeed, float deathTime, CP_Color color, bool emit)
{

	while (emit && CrossParticleSystem.count < generateAmount)
	{
		ParticleSystem_Emit(&CrossParticleSystem, posX + CP_Random_RangeFloat(-width / 2.0f, width / 2.0f),
			posY, 0,
			-CP_Random_RangeFloat(flySpeed * 0.2f, flySpeed),
			CP_Random_RangeFloat(deathTime * 0.2f, deathTime),
			CP_Random_RangeFloat(particleSize * 0.2f, particleSize));
	}

	ParticleSystem_Update(&CrossParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(CrossParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 180, p->life / p->maxLife));
			CP_Settings_Fill(clr);

			float s = p->size;
			float shaftH = s * 1.6f; // the rectangle below the triangle
			float shaftW = s * 0.25f;

			float baseY = p->y - shaftH;

			CP_Graphics_DrawQuad(p->x - shaftW, baseY, p->x + shaftW, baseY, p->x + shaftW, p->y, p->x - shaftW, p->y); // UD body
			CP_Graphics_DrawQuadAdvanced(p->x - shaftW, baseY, p->x + shaftW, baseY, p->x + shaftW, p->y, p->x - shaftW, p->y, 90); // LR body
		}

	}
}

int isDrawWarningText = 0;
void Generate_AddWarningText(float posX, float posY, float size, float speed, float deathTime, const char* text, CP_Color color)
{
	static float positionX = 0;
	static float positionY = 0;
	static float sizeWarning = 0;
	static float speedWarning = 0;
	static float timer = 0;
	static float maxTimer = 0;
	static char textWarning[40];
	static CP_Color colorWarning = color;

	if (isDrawWarningText)
	{
		positionX = posX;
		positionY = posY;
		sizeWarning = size;
		speedWarning = speed;
		maxTimer = deathTime;
		strcpy_s(textWarning, text);

		timer = deathTime;
		isDrawWarningText = 0;
	}

	if (timer > 0)
	{
		positionY -= CP_System_GetDt() * speedWarning;
		CP_Color clr = CP_Color_Create(colorWarning.r, colorWarning.g, colorWarning.b, CP_Math_LerpInt(0, 255, timer / maxTimer));

		CP_Settings_Fill(clr);
		CP_Settings_TextSize(sizeWarning);
		CP_Font_DrawText(textWarning, positionX, positionY);
		timer -= CP_System_GetDt();
	}
}

int isDrawGlobalText = 0;
void Generate_AddGlobalText(float posX, float posY, float size, float speed, float deathTime, const char* text, CP_Color color)
{
	static float positionXG = 0;
	static float positionYG = 0;
	static float sizeGlobal = 0;
	static float speedGlobal = 0;
	static float timerG = 0;
	static float maxTimerG = 0;
	static char textGlobal[70];
	static CP_Color colorGlobal = color;

	if (isDrawGlobalText)
	{
		
		positionXG = posX;
		positionYG = posY;
		sizeGlobal = size;
		speedGlobal = speed;
		maxTimerG = deathTime;
		strcpy_s(textGlobal, text);

		timerG = deathTime;
		isDrawGlobalText = 0;
	}

	if (timerG > 0)
	{
		positionYG -= CP_System_GetDt() * speedGlobal;
		CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 255, timerG / maxTimerG));

		CP_Settings_Fill(clr);
		CP_Settings_TextSize(sizeGlobal);
		CP_Font_DrawText(textGlobal, positionXG, positionYG);
		timerG -= CP_System_GetDt();
	}
}


ParticleSystem CoinSprayParticleSystem;
int coinSprayToGenerateAmount = 0;
void Generate_CoinSpray(float posX, float posY, float size, float deathTime, CP_Color color, int toGenerateOnly)
{
	while (coinSprayToGenerateAmount)
	{
		ParticleSystem_Emit(&CoinSprayParticleSystem, posX, posY,CP_Random_RangeFloat(-300.0f, 300.0f) ,CP_Random_RangeFloat(100.0f, 400.0f), deathTime, size, color);
		coinSprayToGenerateAmount--;
	}

	if (toGenerateOnly)
	{
		return;
	}

	ParticleSystem_Update(&CoinSprayParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(CoinSprayParticleSystem.particles[i]);
		if (p->active)
		{
			//p->vx += CP_System_GetDt() * p->vx * 0.5f;
			//p->y += p->vy * p->vx * p->vx;
			//p->x += p->vx;

			p->vy += CP_System_GetDt() * 300.0f;	// vy is velocity

			CP_Color clr = CP_Color_Create(p->color.r, p->color.g, p->color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));
			CP_Settings_Fill(clr);
			CP_Graphics_DrawEllipse(p->x, p->y,CP_Math_LerpFloat(0.0f, p->size,fabsf(sinf(CP_System_GetSeconds() * 5.0f))), p->size);
		}
	}
}

// "Post Processing" Functions

int isShaking = 0;
void PostEffect_ScreenShake(float duration, float strength)
{
	static float shakeDurationStart = 0;

	if (isShaking)
	{
		shakeDurationStart = duration;
		isShaking = 0;
	}
	if (shakeDurationStart > 0)
	{
		float time = CP_System_GetSeconds();
		float offsetX = CP_Math_LerpFloat((shakeDurationStart / duration) * -strength,
						(shakeDurationStart / duration) * strength,
			fabsf(sinf(time * CP_Random_RangeFloat(0, shakeDurationStart))));
		float offsetY = CP_Math_LerpFloat((shakeDurationStart / duration) * -strength,
			(shakeDurationStart / duration) * strength,
			fabsf(cosf(time * CP_Random_RangeFloat(0, shakeDurationStart))));

		shakeDurationStart -= CP_System_GetDt();
		CP_Settings_Translate(offsetX, offsetY);
	}
	else
	{
		CP_Settings_ResetMatrix();
	}
}

void PostEffect_Vignette(float pulseRate)
{
	CP_Image_Draw(vfxVignette, CP_System_GetWindowWidth() / 2.0f, CP_System_GetWindowHeight() / 2.0f,
		CP_System_GetWindowWidth() * 1.5f, CP_System_GetWindowHeight() * 1.5f,
		CP_Math_LerpInt(0, 70, fabsf(sinf(CP_System_GetSeconds() * pulseRate))));
}


