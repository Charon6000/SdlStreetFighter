#define _USE_MATH_DEFINES
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

// szerokosc i wysokosc okna dla wersji okienkowej
#define SCREEN_WIDTH	1920
#define SCREEN_HEIGHT	1080

#define StartPointScale 1/4

// Movement buttons
#define UP SDLK_w				// Przycisk chodzenia do gory
#define DOWN SDLK_s				// Przycisk chodzenia w dol
#define LEFT SDLK_a				// Przycisk chodzenia w lewo
#define RIGHT SDLK_d			// Przycisk chodzenia w prawo

// Action Buttons
#define PUNCH SDLK_p			// Przycisk zwyklego uderzenia
#define KICK SDLK_k				// Przycisk zwyklego kopniecia

#define DEVBUTTON SDLK_m		// Przycisk do włączenia widoku deweloperskiego

#define SPEED 10				// Domyślna prędkość postaci

#define MaxBuforSize 5			// Maksymalna liczba przechowywanych akcji w buforze
#define COMBOS_COUNT 4			// Liczba mozliwych kombosow
#define MAX_ENEMIES_COUNT 3		// Maksymalna liczba przeciwnikow
#define ATTACK_ENEMY_RANGE 50	// Odleglosc wroga od gracza oznaczajaca mozliwosc uderzenia
#define FOLLOW_ENEMY_RANGE 300	// Odleglosc wroga od gracza oznaczajaca mozliwosc podarzania
#define ANIM_ON_SEC 15			// Ilosc klatek animacji wjednej sekundzie gry

//Struktura zwyklego obiektu w grze
struct Object
{
	SDL_Surface* screen;		// Ekran na ktorym obiekt jest wyswietlany
	SDL_Surface* sprite;		// Zdjęcie wyświetlane jako obiekt
	int x, y;					// Pozycje x i y obiektu w grze
};

// Enumerator mozliwych akcji postaci 
// Użyty na wzór słownika aby wiedziec ile klatek ma animacja kazdej akcji
enum Action {
	idle = 8, 
	move=6, 
	kick =5, 
	punch=3, 
	kickcombo=14, 
	lowpunchcombo=12, 
	dashrightcombo=1, 
	dashleftcombo=2, 
	punched=4, 
	dead=7
};

// typy postaci w grze
enum PersonKind {
	player=1, 
	enemyCombat, 
	enemyRino 
};

// Struktura dla postaci walczących w grze
struct Person
{
	SDL_Surface* screen;		// Ekran na ktorym wyswietla sie postac
	SDL_Surface* sprite;		// Zdjęcie aktualnie wyswietlane jako postac

	float stunCounter = 0;		// Ilosc klatek na jaka postac jest ogluszona
	int animFrameCounter = 0;	// Aktualnie wyswietlana klatka animacji akcji
	float animStunCounter = 0;	// czas na jaki klatka animacji akcji jest zatrzymana

	Action action;				// Aktualnie wykonywana akcja postaci
	PersonKind type;			// Typ postaci
	int x, y;					// Pozycje x i y postaci w grze
	bool flipped = false;		// Czy postac obraca sie w prawo(true) czy w lewo(false)
};

// Struktura kamery
struct Camera {
	int x, y;					// Pozycja x i y kamery
};

// Struktura konkretnej pozycji 
struct Pos {
	int x, y;
};

// Struktura menadzera wyswietlania
struct WinManager
{
	SDL_Surface* charset;		// Zdjecie do wyswietlania slow
	SDL_Surface* screen;		// Ekran do ktorego menager jest przypisany
	SDL_Texture* scrtex;		// Wyswietlana tekstura
	SDL_Renderer* renderer;		// Renderer danego menadzera
	SDL_Window* window;			// Okno na ktorym menadzer wyswietla

	Camera* camera;				// Kamera menadzera
	Pos* startPoint;			// Minimalna pozycja kamery
	Pos* endPoint;				// Maksymalna pozycja kamery

	double fps;					// Szybkosc wyswietlanych klatek na sekunde
	int points, bonus;			// Zdobyte pkty w grze i bonus
	bool devMode = false;		// Informacja o wlaczonym/wylaczonym trybie deweloperskim
};

// Struktura pojedynczego kombo
struct Combo {
	Action action;				// Akcja przypisana do kombo
	char* keysList;				// Lista wejsc do wlaczenia kombo
	double separationTime;		// Maksymalny dopuszczalny czas pomiedzy wejsciami aby wykryc kombo
	bool active;				// Czy kombo jest wykonywane
};

// Struktura zapisywania wejscia z klawiatury do bufora
struct notedEvent {
	char key;					// Wejscie z klawiatury
	float separationTime;		// Czas odstepu miedzy tym a ostatnim wejsciem
	float clickedTime;			// Sekunda w grze w ktorej wejscie zostalo wpisane
};

// Zwraca zdjecie pod linkiem
SDL_Surface* getSprite(char* address, WinManager* winM)
{
	SDL_Surface* sprite = SDL_LoadBMP(address);
	// Walidacja
	if (sprite == NULL) {
		printf("SDL_LoadBMP(%c) error: %s\n",address, SDL_GetError());
		SDL_Quit();
		return NULL;
	};
	return sprite;
}

// Zwraca nazwę akcji z jej enumeratora
char* getAction(Person* person)
{
	switch (person->action)
	{
	case idle:
		return "idle";
		break;
	case move:
		return "move";
		break;
	case kick:
		return "kick";
		break;
	case punch:
		return "punch";
		break;
	case kickcombo:
		return "kickcombo";
		break;
	case lowpunchcombo:
		return "lowpunchcombo";
		break;
	case dashrightcombo:
		return "dashrightcombo";
		break;
	case dashleftcombo:
		return "dashleftcombo";
		break;
	case punched:
		return "punched";
		break;
	case dead:
		return "dead";
		break;
	}
}

// Zwraca link do zdjęcia zależnie od akcji postaci
void getActionSpriteAdress(Person* person, char spriteAdress[100])
{
	if (person->flipped)
		snprintf(spriteAdress, 100, "./images/%s/%sFlipped%i.bmp", getAction(person), getAction(person), person->animFrameCounter);
	else
		snprintf(spriteAdress, 100, "./images/%s/%s%i.bmp", getAction(person), getAction(person), person->animFrameCounter);
}

// Zwraca zdjęcie zależnie od akcji postaci
SDL_Surface* getFighterAnimSprite(Person* fighter, WinManager* winM)
{
	char spriteAdress[100];
	getActionSpriteAdress(fighter, spriteAdress);
	return getSprite(spriteAdress, winM);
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
// (x, y) to punkt srodka obrazka sprite na ekranie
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
	free(winM->camera);
}

// Wypisz dane z naglowku
void DrawInfo(WinManager* winM, Person* fighter, int foreground, int background, double worldTime, notedEvent** bufor)
{
	// tekst informacyjny
	DrawRectangle(winM->screen, 4, 4, SCREEN_WIDTH - 8, 36, foreground, background);
	char text[128];

	// wypisz dane dla deweloperow
	if (winM->devMode)
	{
		sprintf(text, "%s", getAction(fighter));
		DrawString(winM->screen, 10, 10, text, winM->charset);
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

	// wypisz punkty
	sprintf(text, "Points : %i", winM->points);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 20, text, winM->charset);

	// wypisz czas
	sprintf(text, "Timer : %.1lf s", worldTime);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 10, text, winM->charset);

	// wypisz fps
	sprintf(text, "%.0lf fps", winM->fps);
	DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 30,text, winM->charset);

	// wypisz kontkolki
	sprintf(text, "ESC - quit | ABCDE");
	DrawString(winM->screen, 10 , 10, text, winM->charset);

	sprintf(text, "%c \030, %c \031, %c \032, %c \033, %c punch, %c kick", UP, DOWN, RIGHT, LEFT, PUNCH, KICK);
	DrawString(winM->screen, 10, 30, text, winM->charset);
}

// Narysuj postac
void DrawFighter(Person* object, Camera* camera, WinManager* winM, int foreground) {
	
	//kontrola gluszen dla postaci
	if (object->type == enemyCombat && object->stunCounter <= 0 && object->action != idle)
	{
		object->action = idle;
		object->stunCounter = winM->fps;
	}
	else if (object->stunCounter > 0)
	{
		object->stunCounter -= 1;
	}
	else if (object->action != idle)
	{
		object->stunCounter = 0;
		object->action = idle;
	}

	object->animStunCounter--;
	if (object->animStunCounter <= 0)
	{
		object->animFrameCounter++;
		object->animStunCounter = winM->fps / ANIM_ON_SEC;
	}
	
	if (object->animFrameCounter > object->action)
	{
		object->animFrameCounter = 1;
	}

	// Przypisz i wypisz odpowiednie zdjecie do akcji
	object->sprite = getFighterAnimSprite(object, winM);
	SDL_Rect dest;
	dest.x = object->x - object->sprite->w / 2 - camera->x;
	dest.y = object->y - object->sprite->h / 2 - camera->y;
	dest.w = object->sprite->w;
	dest.h = object->sprite->h;
	SDL_BlitSurface(object->sprite, NULL, object->screen, &dest);
	// Narysuj obwodke kolidera dla deweloperow
	if(winM->devMode)
		DrawRectangle(winM->screen, dest.x, dest.y, dest.w, dest.h, foreground, NULL);
};

// Sprawdz czy dwie postacie koliduja ze soba
bool CheckCollision(Person* p1, Person* p2)
{
	float d = (p1->x - p2->x) * (p1->x - p2->x);
	float mind = p1->sprite->w / 2 + p2->sprite->w / 2;
	if (d < mind * mind)
		return true;
	return false;
}

// FUNKCJE INICJALIZUJACE

// Inicjalizacja obiektu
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

// Inicjalizacja osoby
Person* InitPerson(int x, int y, WinManager* winM, PersonKind type)
{
	Person* person = (Person*)malloc(sizeof(Person));

	person->y = y;
	person->x = x;
	person->screen = winM->screen;
	person->flipped = false;
	person->action = idle;
	person->animFrameCounter = 1;
	person->animStunCounter = 666/8;

	//Pobranie obrazka osoby
	char spriteAdress[100];
	getActionSpriteAdress(person, spriteAdress);
	person->sprite = getSprite(spriteAdress, winM);
	person->type = type;

	return person;
}

// Inicjalizacja notowanych wydarzen
notedEvent* InitNotedEvent(double worldTime, char key, notedEvent** bufor)
{
	notedEvent* notedel = (notedEvent*)malloc(sizeof(notedEvent));
	notedel->clickedTime = worldTime;
	notedel->key = key;
	if (bufor[0])
		notedel->separationTime = worldTime - bufor[0]->clickedTime;
	return notedel;
}

// Inicjalizuj kombo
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

// Inicjalizuj bufor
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

// Nadpisz bufor przez nowe wydarzenie
void OverriteBufor(notedEvent** bufor, notedEvent* notedel)
{
	for (size_t i = MaxBuforSize-1; i > 0; i--)
	{
		bufor[i] = bufor[i-1];
	}
	bufor[0] = notedel;
}

// Dodaj kombo do listy kombo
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

// Sprawdza czy gracz moze podazac za kamera w osi X
bool fighterInCameraCatchX(Person* fighter, Camera* camera)
{
	float dx = (fighter->x- SCREEN_WIDTH / 2 * StartPointScale - camera->x) * (fighter->x - SCREEN_WIDTH/2*StartPointScale - camera->x);
	if (dx < SPEED * SPEED * 10)
		return true;
	return false;
}

// Sprawdza czy gracz moze podazac za kamera w osi Y
bool fighterInCameraCatchY(Person* fighter, Camera* camera)
{
	float dy = fighter->y - camera->y;
	if (dy < SPEED* 15)
		return true;
	return false;
}

// Sprawdza czy gracz jest w jakims zasiegu do wroga
bool FighterInEnemyRange(Person* fighter, Person* enemy, int range)
{
	float d = (fighter->x - enemy->x) + (fighter->y - enemy->y);
	if (d * d > range * range)
		return false;
	return true;
}


// Rusz postacia do gory
void MoveFighterUP(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		// Przesun tez kamere jesli postac jest graczem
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

// Rusz postacia w dol
void MoveFighterDown(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		// Przesun tez kamere jesli postac jest graczem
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

// Rusz postacia w lewo
void MoveFighterLeft(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		// Przesun tez kamere jesli postac jest graczem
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

// Rusz postacia w prawo
void MoveFighterRight(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, int times)
{
	for (int i = 0; i < times; i++)
	{
		// Przesun tez kamere jesli postac jest graczem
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

// Inicjalizuj liste wrogow
Person** InitEnemiesList(WinManager* winM, Pos* startPoint, Pos* endPoint, Person* fighter, Camera* camera)
{
	Person** enemies = (Person**)malloc(sizeof(Person*) * MAX_ENEMIES_COUNT);
	if (MAX_ENEMIES_COUNT < 1)
		return enemies;
	// maksymalna wartosc pozycji na osi X dla przeciwnika
	int maxX = endPoint->x - fighter->x - FOLLOW_ENEMY_RANGE - fighter->sprite->w;
	PersonKind type;
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
	{
		enemies[i] = (Person*)malloc(sizeof(Person));
		if (i % 2==0)
			type = enemyCombat;
		else
			type = enemyRino;
		enemies[i] = InitPerson(fighter->x+ FOLLOW_ENEMY_RANGE + maxX/MAX_ENEMIES_COUNT * (i+1), fighter->y, winM, type);
	}
	return enemies;
}

// Operacja uderzenia przez gracza
void Punch(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = punch;
	/*if(!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 2);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 2);*/
	fighter->stunCounter = fps / ANIM_ON_SEC * punch;
}

// Operacja kopniecia przez gracza
void Kick(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = kick;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	fighter->stunCounter = fps/ANIM_ON_SEC * kick;
}

// Operacja kopniecia kombo przez gracza
void KickCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = kickcombo;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	fighter->stunCounter = fps /ANIM_ON_SEC * kickcombo;
}

// Operacja uderzenia podbrutkowego przez gracza
void LowPunchCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = lowpunchcombo;
	if (!fighter->flipped)
		MoveFighterRight(fighter, camera, endPoint, startPoint, 4);
	else
		MoveFighterLeft(fighter, camera, endPoint, startPoint, 4);
	MoveFighterUP(fighter, camera, endPoint, startPoint, 2);
	fighter->stunCounter = fps / ANIM_ON_SEC * lowpunchcombo;
}

// Operacja daszu w prawo przez gracza
void DashRightCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = dashrightcombo;
	bool flipped = fighter->flipped;
	MoveFighterRight(fighter, camera, endPoint, startPoint, 10);

	fighter->flipped = flipped;
	fighter->stunCounter = fps / 2;
}

// Operacja daszu w lewo przez gracza
void DashLeftCombo(Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{
	fighter->action = dashleftcombo;
	bool flipped = fighter->flipped;
	MoveFighterLeft(fighter, camera, endPoint, startPoint, 10);

	fighter->flipped = flipped;
	fighter->stunCounter = fps / 2;
}

// Sprawdz czy mozna wykonac akcje
bool ValidAction(Person* fighter)
{
	if (fighter->stunCounter > 0)
		return false;
	return true;
}

// Sprawdz czy mozna wykonac kombo
bool ValidCombo(Person* fighter, Action action)
{
	if (fighter->action == action)
		return false;
	return true;
}

// Reakcje przeciwnika na akcje
void EnemyGetHit(char key, WinManager* winM, Person* fighter, Person* enemy, double fps, notedEvent** bufor)
{
	if (CheckCollision(fighter, enemy))
	{
		enemy->flipped = !fighter->flipped;
		switch (key)
		{
		case PUNCH:
			if (enemy->action == punched || bufor[0]->separationTime < 0.5)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += punch * winM->bonus;
			enemy->action = punched;
			enemy->stunCounter = fps/ANIM_ON_SEC * (punch + 1);
			break;

		case KICK:
			if (enemy->action == punched || bufor[0]->separationTime < 0.5)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += kick * winM->bonus;
			enemy->action = punched;
			enemy->stunCounter = fps / ANIM_ON_SEC * (kick + 1);
			break;
		default:
			break;
		}
	}
}

// Reakcje przeciwnika na kombo
void EnemyComboHit(Action action, WinManager* winM, Person* fighter, Person* enemy, double fps, notedEvent** bufor)
{
	if (CheckCollision(fighter, enemy))
	{
		enemy->flipped = !fighter->flipped;
		switch (action)
		{
		case kickcombo:
			// zwieksz bonus jesli pod rzad
			if (enemy->action == punched || bufor[0]->separationTime < 0.5)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += kickcombo * winM->bonus;
			enemy->action = punched;
			enemy->stunCounter = fps / ANIM_ON_SEC * (kickcombo + 1);
			if (enemy->flipped)
			{
				MoveFighterRight(enemy, winM->camera, winM->endPoint, winM->startPoint, 10);
				enemy->flipped = !fighter->flipped;
			}
			else
			{
				MoveFighterLeft(enemy, winM->camera, winM->endPoint, winM->startPoint, 10);
				enemy->flipped = !fighter->flipped;
			}
			break;

		case lowpunchcombo:
			// zwieksz bonus jesli pod rzad
			if (enemy->action == dead || bufor[0]->separationTime < 0.5)
				winM->bonus += 1;
			else
				winM->bonus = 1;
			winM->points += lowpunchcombo * winM->bonus;
			enemy->action = dead;
			enemy->stunCounter = fps / ANIM_ON_SEC * (lowpunchcombo + 1);
			MoveFighterUP(enemy, winM->camera, winM->endPoint, winM->startPoint, 6);
			break;
		default:
			break;
		}
	}
}

// Operacje poruszania się
void Movement(char key, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps)
{ 
	fighter->action = move;
	fighter->stunCounter = fps / 3;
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
			fighter->action = idle;
			break;
	}
}

// Operacje walki
void Combat(char key, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList, notedEvent** bufor)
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

	// Sprawdz reakcje przeciwnikow
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
		EnemyGetHit(key, winM, fighter, enemiesList[i], fps, bufor);
}

// Operacje kombo
void ActivateCombo(Action action, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList, notedEvent** bufor)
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

	// Sprawdz reakcje przeciwnikow
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
		EnemyComboHit(action, winM, fighter, enemiesList[i], fps, bufor);
}

// Sprawdz czy dana kombinacja wydarzen jest konkretnym kombo
bool CheckCombo(Combo* combo, notedEvent** bufor)
{
	for (size_t j = 0; j < strlen(combo->keysList); j++)
	{
		if (combo->keysList[j] != bufor[j]->key || (j != strlen(combo->keysList)-1 && combo->separationTime < bufor[j]->separationTime))
			return false;
	}
	return true;
}

// Sprawdz czy dana kombinacja wydarzen jest jakimś kombo
bool CheckCombosPattern(Combo** comboList, notedEvent** bufor, Person* fighter, Camera* camera, Pos* endPoint, Pos* startPoint, double fps, WinManager* winM, Person** enemiesList)
{
	for (size_t i = 0; i < COMBOS_COUNT; i++)
	{
		if (CheckCombo(comboList[i], bufor))
		{
			ActivateCombo(comboList[i]->action, fighter, camera, endPoint, startPoint, fps, winM, enemiesList, bufor);
			return true;
		}
	}
	return false;
}

// Operacje zachowan enemyCombat
void EnemyCombatBehaviour(Person* fighter, Person* enemy, WinManager* winM)
{
	if (enemy->action == punched || enemy->action == dead)
		return;
	bool inFollowRange = FighterInEnemyRange(fighter, enemy, FOLLOW_ENEMY_RANGE);
	bool inCloseRange = FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE);

	// idz do gracza
	if (inFollowRange && !inCloseRange && ValidAction(enemy))
	{
		enemy->action = move;
		enemy->stunCounter = winM->fps / 10;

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
	else if (inCloseRange && ValidAction(enemy) && enemy->action != punch) // zaatakuj gracza
	{
		enemy->action = punch;
		enemy->stunCounter = winM->fps / ANIM_ON_SEC * punch;
		fighter->action = punched;
		fighter->stunCounter = winM->fps / ANIM_ON_SEC * punch;
		winM->bonus = 1;
	}
}

// Operacje zachowan enemyRino
void EnemyRinoBehaviour(Person* fighter, Person* enemy, WinManager* winM)
{
	// w trakcie ataku biegnij w strone gracza i powal go
	if (enemy->action == kick && enemy->x > winM->startPoint->x && enemy->x < winM->endPoint->x)
	{
		if (enemy->flipped && fighter->stunCounter <=0)
		{
			MoveFighterLeft(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		else if(fighter->stunCounter <= 0)
		{
			MoveFighterRight(enemy, winM->camera, winM->endPoint, winM->startPoint, 1);
		}
		
		if (FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE))
		{
			fighter->action = dead;
			fighter->stunCounter = winM->fps / ANIM_ON_SEC * dead;
			winM->bonus = 1;
		}
		return;
	}
	else if (enemy->action == kick)
	{
		enemy->stunCounter = 0;
		return;
	}

	bool inFollowRange = FighterInEnemyRange(fighter, enemy, FOLLOW_ENEMY_RANGE);
	bool inCloseRange = FighterInEnemyRange(fighter, enemy, ATTACK_ENEMY_RANGE);

	// idz na wysokosc gracza i zacznij atakowac
	if (inFollowRange && !inCloseRange && ValidAction(enemy))
	{
		enemy->action = move;
		enemy->stunCounter = winM->fps/2;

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

// Ustaw zachowania dla kazdego rodzaju przeciwnika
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
void CheckEvent(WinManager* winM, Camera* camera, SDL_Event& event, int* quit, int* game, Person* fighter, Pos* startPoint, Pos* endPoint, double worldTime, notedEvent** bufor, Combo** comboList, Person** enemiesList)
{
	//printf("%i %i %i %i  %i %i\n", fighter->x, fighter->y, camera->x, camera->y, endPoint->y - SCREEN_HEIGHT * StartPointScale, startPoint->y);

	while (SDL_PollEvent(&event)) {
		/*if (fighter->stunCounter > 0 && event.key.keysym.sym != SDLK_ESCAPE && event.key.keysym.sym != SDLK_n)
			return;*/
		// Dla przytrzymania przycisku
		if (event.key.repeat != 0 && event.type == SDL_KEYDOWN)
		{
				Movement(event.key.keysym.sym, fighter, camera, endPoint, startPoint, winM->fps);
		}
		else // Dla pojedynczego klikniecia przycisku
		{
			notedEvent* notedkey = InitNotedEvent(worldTime, event.key.keysym.sym, bufor);
			switch (event.type)
			{
				case SDL_KEYDOWN:
					OverriteBufor(bufor, notedkey);
					printf("%f %c\n", bufor[0]->separationTime, bufor[0]->key);
					if (CheckCombosPattern(comboList, bufor, fighter, camera, endPoint, startPoint, winM->fps, winM, enemiesList))
						return;

					if (event.key.keysym.sym == SDLK_ESCAPE)
						*quit = 1;
					else if (event.key.keysym.sym == SDLK_n)
					{
						*game = 1;
						fighter->stunCounter = 0;
						fighter->flipped = false;
					}
					else if (event.key.keysym.sym == DEVBUTTON) winM->devMode = !winM->devMode;
					else Combat(event.key.keysym.sym, fighter, camera, endPoint, startPoint, winM->fps, winM, enemiesList, bufor);

					if(fighter->action == idle)
						Movement(event.key.keysym.sym, fighter, camera, endPoint, startPoint, winM->fps);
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
	// tryb pelnoekranowy
	*rc = SDL_CreateWindowAndRenderer(0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP,
		&winM->window, &winM->renderer);

	// tryb okienkowy
	/**rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0,
		&winM->window, &winM->renderer);*/

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(winM->renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetRenderDrawColor(winM->renderer, 0, 0, 0, 255);

	SDL_SetWindowTitle(winM->window, "Beat Them Up");


	winM->screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT * StartPointScale, 32,
		0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	winM->scrtex = SDL_CreateTexture(winM->renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT * StartPointScale);


	// wylaczenie widocznosci kursora myszy
	SDL_ShowCursor(SDL_DISABLE);

}

void SetDefaultPositions(WinManager* winM, Person* fighter, Object* platform)
{
	winM->camera = (Camera*)malloc(sizeof(Camera));
	winM->camera->x = SCREEN_WIDTH / 2;
	winM->camera->y = SCREEN_HEIGHT / 2 - platform->sprite->h / 3;

	winM->startPoint = (Pos*)malloc(sizeof(Pos));
	winM->endPoint = (Pos*)malloc(sizeof(Pos));

	winM->startPoint->x = -fighter->sprite->w / 2;
	winM->startPoint->y = platform->y + platform->sprite->h / 4;

	winM->endPoint->x = platform->x + platform->sprite->w / 2 - fighter->sprite->w / 2;
	winM->endPoint->y = platform->y - fighter->sprite->h - platform->sprite->h;

	// Ustaw poczatkowa pozycje gracza
	fighter->x = winM->startPoint->x + fighter->sprite->w * 2 + SCREEN_WIDTH / 2;
	fighter->y = winM->camera->y + SCREEN_HEIGHT / 2 * StartPointScale;
}

// Rysuj swiat
void Draw(WinManager* winM, Object* domek, Object* platform, Person* fighter, 
	SDL_Event &event, int* quit, int* game, int zielony, int czarny, int niebieski,
	float worldTime, Combo** comboList, Person** enemies, notedEvent** bufor)
{
	SDL_FillRect(winM->screen, NULL, niebieski);

	DrawSurface(domek, winM->camera);

	DrawSurface(platform, winM->camera);

	// Narysuj wszystkich przeciwnikow
	for (size_t i = 0; i < MAX_ENEMIES_COUNT; i++)
		DrawFighter(enemies[i], winM->camera, winM, zielony);

	DrawFighter(fighter, winM->camera, winM, zielony);

	DrawInfo(winM, fighter, zielony, czarny, worldTime, bufor);
	CheckEvent(winM, winM->camera, event, quit, game, fighter, winM->startPoint, winM->endPoint, worldTime, bufor, comboList, enemies);

	SDL_UpdateTexture(winM->scrtex, NULL, winM->screen->pixels, winM->screen->pitch);
	SDL_RenderClear(winM->renderer);
	SDL_RenderCopy(winM->renderer, winM->scrtex, NULL, NULL);
	SDL_RenderPresent(winM->renderer);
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

	SetDefaultPositions(winM, fighter, platform);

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
		Draw(winM, domek, platform, fighter, event, 
			quit, &game, zielony, czarny, niebieski, 
			worldTime, comboList, enemies, bufor);

		frames++;
	};
}

// main
#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char** argv) {
	int  rc;

	// Tworzenie wyswietlacza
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

	// Stworzenie Listy kombo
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