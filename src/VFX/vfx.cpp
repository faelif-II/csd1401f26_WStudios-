#include "cprocessing.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>

#define GLOW_OFFSET 50.0f
#define MAX_PARTICLES 100

typedef struct Particle {
	float x, y;
	float vx, vy;
	float size;
	float life, maxLife;
	int active;
};

typedef struct ParticleSystem {
	Particle particles[MAX_PARTICLES] = {0};
	int count = 0;
};

const char* vfxGlowPath = "Assets/VFX/VFX_Glow.png";

CP_Image vfxGlow;


void VFX_Init()
{
	vfxGlow = CP_Image_Load(vfxGlowPath);
}

void VFX_Exit()
{
	CP_Image_Free(vfxGlow);
}

void Draw_Glow(float posX, float posY, float width, float height, float pulseRate, CP_Color color)
{
	// @TODO: Store new color data after generation
	int arraySize = CP_Image_GetWidth(vfxGlow) * CP_Image_GetHeight(vfxGlow);

	CP_Color* colorArray = (CP_Color*)malloc(arraySize * sizeof(CP_Color));

	CP_Image_GetPixelData(vfxGlow, colorArray);

	if (colorArray != NULL)
	{
		for (int i = 0; i < arraySize; i++)
		{
			if (colorArray[i].a > 0)
			{
				colorArray[i] = CP_Color_Create(color.r, color.g, color.b, colorArray[i].a);
			}
		}
	}

	CP_Image_UpdatePixelData(vfxGlow, colorArray);
	free(colorArray);
	CP_Image_Draw(vfxGlow, posX, posY, width + (GLOW_OFFSET * sinf(CP_System_GetSeconds() * pulseRate)),
		height + (GLOW_OFFSET * sinf(CP_System_GetSeconds() * pulseRate)), 255);
}



void ParticleSystem_Emit(ParticleSystem* ps, float x, float y, float vx, float vy, float life, float size)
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
void Generate_Explosion(float posX, float posY, float speed, float deathTime, int* toGenerateAmount, CP_Color color)
{
	while (*toGenerateAmount)
	{
		ParticleSystem_Emit(&ExplosionParticleSystem, posX, posY, 0, 0, deathTime, 0);
		(*toGenerateAmount)--;
	}

	ParticleSystem_Update(&ExplosionParticleSystem);

	// Render the particle
	for (int i = 0; i < MAX_PARTICLES; i++)
	{
		Particle* p = &(ExplosionParticleSystem.particles[i]);
		if (p->active)
		{
			CP_Color clr = CP_Color_Create(color.r, color.g, color.b, CP_Math_LerpInt(0, 255, p->life / p->maxLife));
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

// "Post Processing" Functions
void PostEffect_ScreenShake(float duration, float strength, int *isShaking)
{
	static float shakeDurationStart = 0;

	if (*isShaking)
	{
		shakeDurationStart = duration;
		*isShaking = 0;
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
