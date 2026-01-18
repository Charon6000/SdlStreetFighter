#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>
#include <stdlib.h>
#include <time.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

// szerokoœæ i wysokoœæ okna dla wersji okienkowej
#define SCREEN_WIDTH	1920
#define SCREEN_HEIGHT	1080

#define StartPointScale 1/4

// Movement buttons
#define UP SDLK_w
#define DOWN SDLK_s
#define LEFT SDLK_a
#define RIGHT SDLK_d

// Action Buttons
#define PUNCH SDLK_p
#define KICK SDLK_k
#define KICKCOMBO SDLK_l

#define DEVBUTTON SDLK_m

#define SPEED 10

#define MaxBuforSize 5
#define COMBOS_COUNT 4
#define MAX_ENEMIES_COUNT 3
#define ATTACK_ENEMY_RANGE 50
#define FOLLOW_ENEMY_RANGE 200

//Structure of an object to render
struct Object
{
	SDL_Surface* screen;
	SDL_Surface* sprite;
	int x, y;
};

enum Action {
	idle = 1, move, kick , punch, kickcombo, lowpunchcombo, dashrightcombo, dashleftcombo, punched, dead
};

enum PersonKind {
	player=1, enemyCombat, enemyRino 
};

// Struktura dla postaci walczących w grze
struct Person
{
	SDL_Surface* screen;
	SDL_Surface* sprite;

	SDL_Surface* idle;
	SDL_Surface* idleFlipped;
	SDL_Surface* kick;
	SDL_Surface* kickFlipped;
	SDL_Surface* punch;
	SDL_Surface* punchFlipped;
	SDL_Surface* move;
	SDL_Surface* moveFlipped;
	SDL_Surface* kickcombo;
	SDL_Surface* kickcomboFlipped;
	SDL_Surface* lowpunchcombo;
	SDL_Surface* lowpunchcomboFlipped;
	SDL_Surface* punched;
	SDL_Surface* punchedFlipped;
	SDL_Surface* dead;
	SDL_Surface* deadFlipped;

	float frameCounter = 0;

	Action action;
	PersonKind type;
	int x, y;
	bool flipped = false;
};

struct Camera {
	int x, y;
};

struct Pos {
	int x, y;
};

struct WinManager
{
	SDL_Surface* charset;
	SDL_Surface* screen;
	SDL_Texture* scrtex;
	SDL_Renderer* renderer;
	SDL_Window* window;

	Camera* camera;
	Pos* startPoint;
	Pos* endPoint;

	double fps;
	int points, bonus;
	bool devMode = false;
};

struct Combo {
	Action action;
	char* keysList;
	//SDL_Surface** framesList;
	double separationTime;
	bool active;
};

struct notedEvent {
	char key;
	float separationTime;
	float clickedTime;
};

SDL_Surface* getSprite(char* address, WinManager* winM)
{
	SDL_Surface* sprite = SDL_LoadBMP(address);
	if (sprite == NULL) {
		printf("SDL_LoadBMP(%c) error: %s\n",address, SDL_GetError());
		SDL_Quit();
		return NULL;
	};
	return sprite;
}

SDL_Surface* getFighterAnimSprite(Person* fighter)
{
	switch (fighter->action)
	{
	case idle:
		if (fighter->flipped)
			return fighter->idleFlipped;
		return fighter->idle;
		break;
	case move:
		if (fighter->flipped)
			return fighter->moveFlipped;
		return fighter->move;
		break;
	case kick:
		if (fighter->flipped)
			return fighter->kickFlipped;
		return fighter->kick;
		break;
	case punch:
		if (fighter->flipped)
			return fighter->punchFlipped;
		return fighter->punch;
	case lowpunchcombo:
		if (fighter->flipped)
			return fighter->lowpunchcomboFlipped;
		return fighter->lowpunchcombo;
		break;

	case kickcombo:
		if (fighter->flipped)
			return fighter->kickcomboFlipped;
		return fighter->kickcombo;
		break;

	case punched:
		if (fighter->flipped)
			return fighter->punchedFlipped;
		return fighter->punched;
		break;

	case dead:
		if (fighter->flipped)
			return fighter->deadFlipped;
		return fighter->dead;
		break;

	default:
		return fighter->sprite;
		break;
	}
}

// narysowanie napisu txt na powierzchni screen, zaczynaj¹c od punktu (x, y)
// charset to bitmapa 128x128 zawieraj¹ca znaki
void DrawString(SDL_Surface* screen, int x, int y, const char* text,
	SDL_Surface* charset) {
	int px, py, c;
	SDL_Rect s, d;
	s.w = 8;
	s.h = 8;
	d.w = 8;
	d.h = 8;
	while (*text) {
		c = *text & 255;
		px = (c % 16) * 8;
		py = (c / 16) * 8;
		s.x = px;
		s.y = py;
		d.x = x;
		d.y = y;
		SDL_BlitSurface(charset, &s, screen, &d);
		x += 8;
		text++;
	};
};

// narysowanie na ekranie screen powierzchni sprite w punkcie (x, y)
// (x, y) to punkt œrodka obrazka sprite na ekranie
void DrawSurface(Object* object, Camera* camera) {
	SDL_Rect dest;
	dest.x = object->x - object->sprite->w / 2 - camera->x;
	dest.y = object->y - object->sprite->h / 2 - camera->y;
	dest.w = object->sprite->w;
	dest.h = object->sprite->h;
	SDL_BlitSurface(object->sprite, NULL, object->screen, &dest);
};

// rysowanie pojedynczego pixela
void DrawPixel(SDL_Surface* surface, int x, int y, Uint32 color) {
	int bpp = surface->format->BytesPerPixel;
	Uint8* p = (Uint8*)surface->pixels + y * surface->pitch + x * bpp;
	*(Uint32*)p = color;
};

// rysowanie linii o dlugosci l w pionie (gdy dx = 0, dy = 1) 
// beda poziomie (gdy dx = 1, dy = 0)
void DrawLine(SDL_Surface* screen, int x, int y, int l, int dx, int dy, Uint32 color) {
	for (int i = 0; i < l; i++) {
		DrawPixel(screen, x, y, color);
		x += dx;
		y += dy;
	};
};

// rysowanie prostokata o dlugosci boków l i k
void DrawRectangle(SDL_Surface* screen, int x, int y, int l, int k,
	Uint32 outlineColor, Uint32 fillColor) {
	int i;
	DrawLine(screen, x, y, k, 0, 1, outlineColor);
	DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
	DrawLine(screen, x, y, l, 1, 0, outlineColor);
	DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
	if (fillColor != NULL)
	{
		for (i = y + 1; i < y + k - 1; i++)
			DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
	}
};

// Czysci pamiec podreczna
void ClearMemory(WinManager* winM)
{
	SDL_FreeSurface(winM->charset);
	SDL_FreeSurface(winM->screen);
	SDL_DestroyTexture(winM->scrtex);
	SDL_DestroyRenderer(winM->renderer);
	SDL_DestroyWindow(winM->window);
}

void DrawInfo(WinManager* winM, int foreground, int background, double worldTime, double fps, notedEvent** bufor)
{
	// tekst informacyjny
	DrawRectangle(winM->screen, 4, 4, SCREEN_WIDTH - 8, 36, foreground, background);
	char text[128];

	if (winM->devMode)
	{
		for (size_t i = 0; i < MaxBuforSize; i++)
		{
			if (bufor[i]->key != NULL && bufor[i]->separationTime != NULL)
			{
				sprintf(text, "%c %.2f", bufor[i]->key, bufor[i]->separationTime);
				DrawString(winM->screen, i * 100 + 10, 30, text, winM->charset);
			}
		}
		return;
	}

	sprintf(text, "Points : %i", winM->points);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 20, text, winM->charset);

	sprintf(text, "Timer : %.1lf s", worldTime);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 10, text, winM->charset);

	sprintf(text, "%.0lf fps", fps);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 30,text, winM->charset);

	sprintf(text, "ESC - quit | ABCDCE");
	DrawString(winM->screen, 10 , 10, text, winM->charset);

	sprintf(text, "%c \030, %c \031, %c \032, %c \033 ", UP, DOWN, RIGHT, LEFT);
	DrawString(winM->screen, 10, 30, text, winM->charset);
}

void DrawFighter(Person* object, Camera* camera, WinManager* winM, int foreground) {
	
	if (object->type == enemyCombat && object->frameCounter <= 0 && object->action != idle)
	{
		object->action = idle;
		object->frameCounter = winM->fps;
	}
	else if (object->frameCounter > 0)
	{
		object->frameCounter -= 1;
	}
	else if (object->action != idle)
	{
		object->frameCounter = 0;
		object->action = idle;
	}

	object->sprite = getFighterAnimSprite(object);
	SDL_Rect dest;
	dest.x = object->x - object->sprite->w / 2 - camera->x;
	dest.y = object->y - object->sprite->h / 2 - camera->y;
	dest.w = object->sprite->w;
	dest.h = object->sprite->h;
	SDL_BlitSurface(object->sprite, NULL, object->screen, &dest);
	//DrawRectangle(winM->screen, 4, 4, SCREEN_WIDTH - 8, 36, foreground, background);
	if(winM->devMode)
		DrawRectangle(winM->screen, dest.x, dest.y, dest.w, dest.h, foreground, NULL);
};

bool CheckCollision(Person* p1, Person* p2)
{
	float d = (p1->x - p2->x) * (p1->x - p2->x);
	float mind = p1->sprite->w / 2 + p2->sprite->w / 2;
	if (d < mind * mind)
		return true;
	return false;
}

// FUNKCJE INICJALIZUJACE

Object* InitObject(int x, int y, char* address, WinManager* winM)
{
	Object* object = (Object*)malloc(sizeof(Object));

	//Pobranie obrazka pod³ogi
	SDL_Surface* sprite = SDL_LoadBMP(address);
	if (sprite == NULL) {
		printf("SDL_LoadBMP(./images/ulica.bmp) error: %s\n", SDL_GetError());
		ClearMemory(winM);
		SDL_Quit();
		return object;
	};

	object->y = y;
	object->x = x;
	object->screen = winM->screen;
	object->sprite = sprite;
	return object;
}

Person* InitPerson(int x, int y, WinManager* winM, PersonKind type)
{
	Person* person = (Person*)malloc(sizeof(Person));

	person->y = y;
	person->x = x;
	person->screen = winM->screen;
	person->flipped = false;

	//Pobranie obrazka osoby
	person->idle = getSprite("./images/idle.bmp", winM);
	person->idleFlipped = getSprite("./images/idleFlipped.bmp", winM);

	person->move = getSprite("./images/move.bmp", winM);
	person->moveFlipped = getSprite("./images/moveFlipped.bmp", winM);

	person->kick = getSprite("./images/kick.bmp", winM);
	person->kickFlipped = getSprite("./images/kickFlipped.bmp", winM);

	person->punch = getSprite("./images/punch.bmp", winM);
	person->punchFlipped = getSprite("./images/punchFlipped.bmp", winM);

	person->kickcombo = getSprite("./images/kickcombo.bmp", winM);
	person->kickcomboFlipped = getSprite("./images/kickcomboFlipped.bmp", winM);

	person->lowpunchcombo = getSprite("./images/lowpunchcombo.bmp", winM);
	person->lowpunchcomboFlipped = getSprite("./images/lowpunchcomboFlipped.bmp", winM);

	person->punched = getSprite("./images/punched.bmp", winM);
	person->punchedFlipped = getSprite("./images/punchedFlipped.bmp", winM);

	person->dead = getSprite("./images/dead.bmp", winM);
	person->deadFlipped = getSprite("./images/deadFlipped.bmp", winM);

	person->action = idle;
	person->sprite = person->idle;
	person->type = type;

	return person;
}

notedEvent* InitNotedEvent(double worldTime, char key, notedEvent** bufor)
{
	notedEvent* notedel = (notedEvent*)malloc(sizeof(notedEvent));
	notedel->clickedTime = worldTime;
	notedel->key = key;
	if (bufor[0])
		notedel->separationTime = worldTime - bufor[0]->clickedTime;
	return notedel;
}

Combo** InitComboList()
{
	Combo** comboList = (Combo**)malloc(sizeof(Combo*) * COMBOS_COUNT);
	for (size_t i = 0; i < COMBOS_COUNT; i++)
	{
		comboList[i] = (Combo*)malloc(sizeof(Combo));
		comboList[i]->active = false;
	}
	return comboList;
}

notedEvent** InitBufor()
{
	notedEvent** bufor = (notedEvent**)malloc(sizeof(notedEvent*) * MaxBuforSize);
	for (size_t i = 0; i < MaxBuforSize; i++)
	{
		bufor[i] = (notedEvent*)malloc(sizeof(*bufor[i]));
		bufor[i]->key = 'x';
		bufor[i]->separationTime = 0;
		bufor[i]->clickedTime = 0;
	}
	return bufor;
}

// FUNKCJE POMOCNICZE

void OverriteBufor(notedEvent** bufor, notedEvent* notedel)
{
	for (size_t i = MaxBuforSize-1; i > 0; i--)
	{
		bufor[i] = bufor[i-1];
	}
	bufor[0] = notedel;
}

void AddCombo(Combo** comboList, Action action, char* keyList, float separationTime)
{
	for (size_t i = 0; i <COMBOS_COUNT; i++)
	{
		if (!comboList[i]->active)
		{
			comboList[i] = (Combo*)malloc(sizeof(Combo));
			comboList[i]->action = action;
			comboList[i]->keysList = keyList;
			comboList[i]->separationTime = separationTime;
			comboList[i]->active = true;
			return;
		}
	}
}

bool fighterInCameraCatchX(Person* fighter, Camera* camera)
{
	float dx = (fighter->x- SCREEN_WIDTH / 2 * StartPointScale - camera->x) * (fighter->x - SCREEN_WIDTH/2*StartPointScale - camera->x);
	if (dx < SPEED * SPEED * 10)
		return true;
	return false;
}

bool fighterInCameraCatchY(Person* fighter, Camera* camera)
{
	float dy = fighter->y - camera->y;
	if (dy < SPEED* 15)
		return true;
	return false;
}

bool FighterInEnemyRange(Person* fighter, Person* enemy, int range)
{
	float d = (fighter->x - enemy->x) + (fighter->y - enemy->y);
	if (d * d > range * range)
		return false;
	return true;
}

// ACTION FUNCTIONS

void MoveFighterUP(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		if (camera->y > endPoint->y && fighterInCameraCatchY(fighter, camera))
		{
			if (fighter->type == player)
				camera->y -= SPEED;
			fighter->y -= SPEED;
		}
		else if (fighter->y > endPoint->y + SCREEN_HEIGHT / 2 * StartPointScale)
			fighter->y -= SPEED;
		else return;
	}
}

void MoveFighterDown(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		if (camera->y * 2 < startPoint->y + SCREEN_HEIGHT * StartPointScale && !fighterInCameraCatchY(fighter, camera))
		{
			if (fighter->type == player)
				camera->y += SPEED;
			fighter->y += SPEED;
		}
		else if (fighter->y < startPoint->y - fighter->sprite->h / 4)
			fighter->y += SPEED;\
		else return;
	}
}

void MoveFighterLeft(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		fighter->flipped = true;
		if (camera->x > startPoint->x + SCREEN_WIDTH / 2 && fighterInCameraCatchX(fighter, camera))
		{
			if (fighter->type == player)
				camera->x -= SPEED;
			fighter->x -= SPEED;
		}
		else if (fighter->x > startPoint->x + SCREEN_WIDTH / 2 + fighter->sprite->w)
			fighter->x -= SPEED;
		else return;
	}
}

void MoveFighterRight(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		fighter->flipped = false;
		if (camera->x < endPoint->x - SCREEN_WIDTH * StartPointScale && fighterInCameraCatchX(fighter, camera))
		{
			if(fighter->type == player)
				camera->x += SPEED;
			fighter->x += SPEED;
		}
		else if (fighter->x < endPoint->x - fighter->sprite->w)
			fighter->x += SPEED;
		else return;
	}
}

Person** InitEnemiesList(WinManager* winM, Pos* startPoint, Pos* endPoint, Person* fighter, Camera* camera)
{
	Person** enemies = (Person**)malloc(sizeof(Person*) * MAX_ENEMIES_COUNT);
	if (MAX_ENEMIES_COUNT < 1)
		return enemies;
	int maxX = endPoint->x - fighter->x - fighter->sprite->w;
	PersonKind type;
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
	{
		enemies[i] = (Person*)malloc(sizeof(Person));
		if (i % 2==0)
			type = enemyCombat;
		else
			type = enemyRino;
		enemies[i] = InitPerson(fighter->x + maxX/MAX_ENEMIES_COUNT * (i+1), fighter->y, winM, type);
	}
	return enemies;
}

void Punch(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = punch;
	if(!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 2);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 2);
	fighter->frameCounter = fps/3;
}

void Kick(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = kick;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	fighter->frameCounter = fps* 1.5;
}

void KickCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = kickcombo;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	fighter->frameCounter = fps * 1.5;
}

void LowPunchCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = lowpunchcombo;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	MoveFighterUP(fighter, camera, endPoint, startPoint, 2);
	fighter->frameCounter = fps * 1.5;
}

void DashRightCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = dashrightcombo;
	bool flipped = fighter->flipped;
	MoveFighterRight(fighter, camera, endPoint, startPoint, 10);

	fighter->flipped = flipped;
	fighter->frameCounter = fps / 2;
}

void DashLeftCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = dashleftcombo;
	bool flipped = fighter->flipped;
	MoveFighterLeft(fighter, camera, endPoint, startPoint, 10);

	fighter->flipped = flipped;
	fighter->frameCounter = fps / 2;
}

bool ValidAction(Person* fighter)
{
	if (fighter->frameCounter > 0)
		return false;
	return true;
}

bool ValidCombo(Person* fighter, Action action)
{
	if (fighter->action == action)
		return false;
	return true;
}

// Behavoirs

void EnemyGetHit(char key, WinManager* winM, Person* fighter, Person* enemy, double fps)
{
	if (CheckCollision(fighter, enemy))
	{
		enemy->flipped = !fighter->flipped;
		switch (key)
		{
		case PUNCH:
			if (enemy->action == punched)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += punch * winM->bonus;
			enemy->action = punched;
			enemy->frameCounter = fps;
			break;

		case KICK:
			if (enemy->action == punched)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += kick * winM->bonus;
			enemy->action = punched;
			enemy->frameCounter = fps*2;
			break;
		default:
			break;
		}
	}
}

void EnemyComboHit(Action action, WinManager* winM, Person* fighter, Person* enemy, double fps)
{
	if (CheckCollision(fighter, enemy))
	{
		enemy->flipped = !fighter->flipped;
		switch (action)
		{
		case kickcombo:
			if (enemy->action == dead)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += kickcombo * winM->bonus;
			enemy->action = dead;
			enemy->frameCounter = fps;
			if (enemy->flipped)
			{
				MoveFighterRight(enemy, winM->camera, winM->endPoint, winM->startPoint, 10);
				enemy->flipped = true;
			}
			else
			{
				MoveFighterLeft(enemy, winM->camera, winM->endPoint, winM->startPoint, 10);
				enemy->flipped = true;
			}
			break;

		case lowpunchcombo:
			printf("%i\n", enemy->action);
			if (enemy->action == dead)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += lowpunchcombo * winM->bonus;
			enemy->action = dead;
			enemy->frameCounter = fps * 2;
			MoveFighterUP(enemy, winM->camera, winM->endPoint, winM->startPoint, 6);
			break;
		default:
			break;
		}
	}
}

// INPUT CONTROL FUNCTIONS

void Movement(char key, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{ 
	fighter->action = move;
	fighter->frameCounter = fps / 3;
	switch (key)
	{
		case UP:
			MoveFighterUP(fighter, camera, endPoint, startPoint, 1);
			break;
		case DOWN:
			MoveFighterDown(fighter, camera, endPoint, startPoint, 1);
			break;
		case LEFT:
			MoveFighterLeft(fighter, camera, endPoint, startPoint, 1);
			break;
		case RIGHT:
			MoveFighterRight(fighter, camera, endPoint, startPoint, 1);
			break;
		default:
			break;
	}
}

void Combat(char key, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList)
{
	if (!ValidAction(fighter))
		return;

	switch (key)
	{
		case PUNCH:
			Punch(fighter, camera, endPoint, startPoint, fps);
			break;

		case KICK:
			Kick(fighter, camera, endPoint, startPoint, fps);
			break;

		default:
			break;
	}

	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
		EnemyGetHit(key, winM, fighter, enemiesList[i], fps);
}

void ActivateCombo(Action action, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList)
{
	if (!ValidCombo(fighter, action))
		return;
	switch (action)
	{
		case kickcombo:
			KickCombo(fighter, camera, endPoint, startPoint, fps);
			break;
		case lowpunchcombo:
			LowPunchCombo(fighter, camera, endPoint, startPoint, fps);
			break;
		case dashrightcombo:
			DashRightCombo(fighter, camera, endPoint, startPoint, fps);
			break;
		case dashleftcombo:
			DashLeftCombo(fighter, camera, endPoint, startPoint, fps);
			break;
		default:
			break;
	}
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
		EnemyComboHit(action, winM, fighter, enemiesList[i], fps);
}

bool CheckCombo(Combo* combo, notedEvent** bufor)
{
	for (size_t j = 0; j < strlen(combo->keysList); j++)
	{
		if (combo->keysList[j] != bufor[j]->key || (j != strlen(combo->keysList)-1 && combo->separationTime < bufor[j]->separationTime))
			return false;
	}
	return true;
}

bool CheckCombosPattern(Combo** comboList, notedEvent** bufor, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList)
{
	for (size_t i = 0; i < COMBOS_COUNT; i++)
	{
		if (CheckCombo(comboList[i], bufor))
		{
			ActivateCombo(comboList[i]->action, fighter, camera, endPoint, startPoint, fps, winM, enemiesList);
			return true;
		}
	}
	return false;
}

void EnemyCombatBehaviour(Person* fighter, Person* enemy, WinManager* winM)
{
	if (enemy->action == punched || enemy->action == dead)
		return;
	bool inFollowRange = FighterInEnemyRange(fighter, enemy, SCREEN_WIDTH / 2 * StartPointScale);
	bool inCloseRange = FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE);
	if (inFollowRange && !inCloseRange && ValidAction(enemy))
	{
		enemy->action = move;
		enemy->frameCounter = winM->fps / 10;

		if (fighter->x > enemy->x)
		{
			enemy->flipped = false;
			MoveFighterRight(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else
		{
			enemy->flipped = true;
			MoveFighterLeft(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}

		if (fighter->y < enemy->y)
		{
			MoveFighterUP(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else
		{
			MoveFighterDown(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
	}
	else if (inCloseRange && ValidAction(enemy) && enemy->action != punch)
	{
		enemy->action = punch;
		enemy->frameCounter = winM->fps*2;
		fighter->action = punched;
		fighter->frameCounter = winM->fps / 2;
		winM->bonus = 1;
	}
}

void EnemyRinoBehaviour(Person* fighter, Person* enemy, WinManager* winM)
{
	if (enemy->action == kick && enemy->x > winM->startPoint->x && enemy->x < winM->endPoint->x)
	{
		if (enemy->flipped && fighter->frameCounter <=0)
		{
			MoveFighterLeft(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else if(fighter->frameCounter <= 0)
		{
			MoveFighterRight(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		
		if (FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE))
		{
			fighter->action = dead;
			fighter->frameCounter = winM->fps;
			winM->bonus = 1;
		}
		return;
	}
	else if (enemy->action == kick)
	{
		enemy->frameCounter = 0;
		return;
	}

	bool inFollowRange = FighterInEnemyRange(fighter, enemy, SCREEN_WIDTH / 2 * StartPointScale);
	bool inCloseRange = FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE);
	if (inFollowRange && !inCloseRange && ValidAction(enemy))
	{
		enemy->action = move;
		enemy->frameCounter = winM->fps/5;

		if (fighter->x > enemy->x)
			enemy->flipped = false;
		else
			enemy->flipped = true;

		if (fighter->y < enemy->y)
		{
			MoveFighterUP(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else if (fighter->y > enemy->y)
		{
			MoveFighterDown(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else
			enemy->action = kick;
	}
}

void EnemyBehaviour(Person* fighter, Person* enemy, WinManager* winM)
{
	switch (enemy->type)
	{
		case enemyCombat:
			EnemyCombatBehaviour(fighter, enemy, winM);
			break;
		case enemyRino:
			EnemyRinoBehaviour(fighter, enemy, winM);
			break;
		default:
			break;
	}
}

// obsluga zdarzen (o ile jakies zaszly)
void CheckEvent(WinManager* winM, int foreground, int background, Camera* camera, SDL_Event& event, int* quit, int* game, Object* platform, Person* fighter, Pos* startPoint, Pos* endPoint, double fps, double worldTime, notedEvent** bufor, Combo** comboList, Person** enemiesList)
{
	//printf("%i %i %i %i  %i %i\n", fighter->x, fighter->y, camera->x, camera->y, endPoint->y - SCREEN_HEIGHT * StartPointScale, startPoint->y);

	while (SDL_PollEvent(&event)) {
		/*if (fighter->frameCounter > 0 && event.key.keysym.sym != SDLK_ESCAPE && event.key.keysym.sym != SDLK_n)
			return;*/
		// Dla przytrzymania przycisku
		if (event.key.repeat != 0 && event.type == SDL_KEYDOWN)
		{
				Movement(event.key.keysym.sym, fighter, camera, endPoint, startPoint, fps);
		}
		else // Dla pojedynczego klikniecia przycisku
		{
			notedEvent* notedkey = InitNotedEvent(worldTime, event.key.keysym.sym, bufor);
			switch (event.type)
			{
				case SDL_KEYDOWN:
					OverriteBufor(bufor, notedkey);
					printf("%f %c\n", bufor[0]->separationTime, bufor[0]->key);
					if (CheckCombosPattern(comboList, bufor, fighter, camera, endPoint, startPoint, fps, winM, enemiesList))
						return;

					if (event.key.keysym.sym == SDLK_ESCAPE)
						*quit = 1;
					else if (event.key.keysym.sym == SDLK_n)
					{
						*game = 1;
						fighter->frameCounter = 0;
						fighter->flipped = false;
					}
					else if (event.key.keysym.sym == DEVBUTTON) winM->devMode = !winM->devMode;
					else Combat(event.key.keysym.sym, fighter, camera, endPoint, startPoint, fps, winM, enemiesList);

					if(fighter->action == idle)
						Movement(event.key.keysym.sym, fighter, camera, endPoint, startPoint, fps);
					break;
				case SDL_QUIT:
					*quit = 1;
					break;
				case SDL_KEYUP:
					if (event.key.keysym.sym == UP || event.key.keysym.sym == DOWN || event.key.keysym.sym == LEFT || event.key.keysym.sym == RIGHT)
						fighter->action = idle;
					break;
				default:
					break;
			}
		}
	};
}

//Ustawia wlasnosci okna i wyswietlania
void SetRenderedWindow(int* rc, WinManager* winM)
{
	// tryb pe³noekranowy
	/**rc = SDL_CreateWindowAndRenderer(0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP,
		window, renderer);*/

		// tryb okienkowy
	*rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0,
		&winM->window, &winM->renderer);

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(winM->renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetRenderDrawColor(winM->renderer, 0, 0, 0, 255);

	SDL_SetWindowTitle(winM->window, "Beat Them Up");


	winM->screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT * StartPointScale, 32,
		0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	winM->scrtex = SDL_CreateTexture(winM->renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT * StartPointScale);


	// wy³¹czenie widocznoœci kursora myszy
	SDL_ShowCursor(SDL_DISABLE);

}

//Petla wykonujaca sie co klatke
void UpdateLoop(WinManager* winM, Person* fighter, Object* platform, Object* domek, int* quit, Combo** comboList)
{
	srand(time(NULL));
	SDL_Event event;
	int t1, t2, frames, game;
	double delta, worldTime, fpsTimer;

	int czarny = SDL_MapRGB(winM->screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(winM->screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(winM->screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(winM->screen->format, 0x11, 0x11, 0xCC);

	t1 = SDL_GetTicks();
	frames = 0;
	fpsTimer = 0;
	winM->fps = 0;
	worldTime = 0;
	winM->points = 0;
	winM->bonus = 1;
	game = 0;

	winM->camera = (Camera*)malloc(sizeof(Camera));
	winM->camera->x = SCREEN_WIDTH / 2;
	winM->camera->y = SCREEN_HEIGHT / 2 - platform->sprite->h/3;

	winM->startPoint = (Pos*)malloc(sizeof(Pos));
	winM->endPoint = (Pos*)malloc(sizeof(Pos));

	winM->startPoint->x = -fighter->sprite->w / 2;
	winM->startPoint->y = platform->y + platform->sprite->h/4;

	winM->endPoint->x = platform->x + platform->sprite->w/2 - fighter->sprite->w/2;
	winM->endPoint->y = platform->y  - fighter->sprite->h - platform->sprite->h;

	// Ustaw poczatkowa pozycje gracza
	fighter->x = winM->startPoint->x + fighter->sprite->w*2 + SCREEN_WIDTH / 2;
	fighter->y = winM->camera->y + SCREEN_HEIGHT / 2 * StartPointScale;

	// Ustworz wrogow
	Person** enemies = InitEnemiesList(winM, winM->startPoint, winM->endPoint, fighter, winM->camera);

	notedEvent** bufor = InitBufor();

	while (!game && *quit == 0)
	{
		// w tym momencie t2-t1 to czas w milisekundach,
		// jaki uplyna³ od ostatniego narysowania ekranu
		// delta to ten sam czas w sekundach
		t2 = SDL_GetTicks();
		delta = (t2 - t1) * 0.001;
		t1 = t2;
		worldTime += delta;
		fpsTimer += delta;
		if (fpsTimer > 0.5) {
			winM->fps = frames * 2;
			frames = 0;
			fpsTimer -= 0.5;
		};

		for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
			EnemyBehaviour(fighter, enemies[i], winM);

		// Wizualizacja
		
		SDL_FillRect(winM->screen, NULL, niebieski);

		DrawSurface(domek, winM->camera);

		DrawSurface(platform, winM->camera);

		// Narysuj wszystkich przeciwnikow
		for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
			DrawFighter(enemies[i], winM->camera, winM, zielony);

		DrawFighter(fighter, winM->camera, winM, zielony);

		DrawInfo(winM, zielony, czarny, worldTime, winM->fps, bufor);
		CheckEvent(winM, zielony, czarny, winM->camera, event, quit, &game, platform, fighter, winM->startPoint, winM->endPoint, winM->fps, worldTime, bufor, comboList, enemies);

		SDL_UpdateTexture(winM->scrtex, NULL, winM->screen->pixels, winM->screen->pitch);
		SDL_RenderClear(winM->renderer);
		SDL_RenderCopy(winM->renderer, winM->scrtex, NULL, NULL);
		SDL_RenderPresent(winM->renderer);

		frames++;
	};
}

// main
#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char** argv) {
	int  rc;

	WinManager* winM = (WinManager*)malloc(sizeof(WinManager));
	winM->devMode = false;
	if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
	{
		printf("SDL_Init error: %s\n", SDL_GetError());
		return 1;
	}

	SetRenderedWindow(&rc, winM);

	if (rc != 0) {
		SDL_Quit();
		printf("SDL_CreateWindowAndRenderer error: %s\n", SDL_GetError());
		return 1;
	};

	 
	// wczytanie obrazka z tekstem
	winM->charset = getSprite("./cs8x8.bmp", winM);
	SDL_SetColorKey(winM->charset, true, 0x000000);

	//Stworzenie objektu ulicy
	Object* platform = InitObject(SCREEN_WIDTH/1.5, SCREEN_HEIGHT * StartPointScale, "./images/street.bmp", winM);

	//Stworzenie objektu rla
	Object* domek = InitObject(SCREEN_WIDTH/1.5, SCREEN_HEIGHT * StartPointScale, "./images/background.bmp", winM);

	//Stworzenie objektu gracza
	Person* fighter = InitPerson(SCREEN_WIDTH / 2, SCREEN_HEIGHT * StartPointScale / 2, winM, player);

	platform->y =  platform->y * 2.7;
	domek->y = domek->y*2.7 - domek->sprite->h + platform->sprite->h/4;

	Combo** comboList = InitComboList();

	AddCombo(comboList, kickcombo, "kkk", 0.3);
	AddCombo(comboList, lowpunchcombo, "pkp", 0.3);
	AddCombo(comboList, dashrightcombo, "dd", 0.3);
	AddCombo(comboList, dashleftcombo, "aa", 0.3);

	int quit = 0;

	while (!quit)
		UpdateLoop(winM, fighter, platform, domek, &quit, comboList);

	// zwolnienie powierzchni / freeing all surfaces
	ClearMemory(winM);

	SDL_Quit();
	return 0;
};