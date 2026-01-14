#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

// szerokoúÊ i wysokoúÊ okna dla wersji okienkowej
#define SCREEN_WIDTH	1920
#define SCREEN_HEIGHT	1080

#define StartPointScale 6/5

//Structure of an object to render
struct Object
{
	SDL_Surface* screen;
	SDL_Surface* sprite;
	int x, y;
};

struct WinManager

{
	SDL_Surface* charset;
	SDL_Surface* screen;
	SDL_Texture* scrtex;
	SDL_Renderer* renderer;
	SDL_Window* window;
};

// narysowanie napisu txt na powierzchni screen, zaczynajπc od punktu (x, y)
// charset to bitmapa 128x128 zawierajπca znaki
void DrawString(SDL_Surface *screen, int x, int y, const char *text,
                SDL_Surface *charset) {
	int px, py, c;
	SDL_Rect s, d;
	s.w = 8;
	s.h = 8;
	d.w = 8;
	d.h = 8;
	while(*text) {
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
// (x, y) to punkt úrodka obrazka sprite na ekranie
void DrawSurface(Object* object) {
	SDL_Rect dest;
	dest.x = object->x - object->sprite->w / 2;
	dest.y = object->y - object->sprite->h / 2;
	dest.w = object->sprite->w;
	dest.h = object->sprite->h;
	SDL_BlitSurface(object->sprite, NULL, object->screen, &dest);
	};

// rysowanie pojedynczego pixela
void DrawPixel(SDL_Surface *surface, int x, int y, Uint32 color) {
	int bpp = surface->format->BytesPerPixel;
	Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;
	*(Uint32 *)p = color;
	};


// rysowanie linii o d≥ugoúci l w pionie (gdy dx = 0, dy = 1) 
// bπdü poziomie (gdy dx = 1, dy = 0)
void DrawLine(SDL_Surface *screen, int x, int y, int l, int dx, int dy, Uint32 color) {
	for(int i = 0; i < l; i++) {
		DrawPixel(screen, x, y, color);
		x += dx;
		y += dy;
		};
	};

// rysowanie prostokπta o d≥ugoúci bokÛw l i k
void DrawRectangle(SDL_Surface *screen, int x, int y, int l, int k,
                   Uint32 outlineColor, Uint32 fillColor) {
	int i;
	DrawLine(screen, x, y, k, 0, 1, outlineColor);
	DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
	DrawLine(screen, x, y, l, 1, 0, outlineColor);
	DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
	for(i = y + 1; i < y + k - 1; i++)
		DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
	};

//Czyúci pamiÍÊ podrÍcznπ
void ClearMemory(WinManager* winM)
{
	SDL_FreeSurface(winM->charset);
	SDL_FreeSurface(winM->screen);
	SDL_DestroyTexture(winM->scrtex);
	SDL_DestroyRenderer(winM->renderer);
	SDL_DestroyWindow(winM->window);
}

Object* InitObject(int x, int y, char* address, WinManager* winM)
{
	Object* object = (Object*)malloc(sizeof(Object));

	//Pobranie obrazka pod≥ogi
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

// obs≥uga zdarzeÒ (o ile jakieú zasz≥y) / handling of events (if there were any)
void CheckEvent(SDL_Event &event, int* quit, int* game)
{
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_KEYDOWN:
			if (event.key.keysym.sym == SDLK_ESCAPE) *quit = 1;
			else if (event.key.keysym.sym == SDLK_n) *game = 1;
			break;
		case SDL_QUIT:
			*quit = 1;
			break;
		};
	};
}

//Ustawia w≥asnoúci okna i wyúwietlania
void SetRenderedWindow(int* rc, WinManager* winM)
{
	// tryb pe≥noekranowy
	/**rc = SDL_CreateWindowAndRenderer(0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP,
		window, renderer);*/

	// tryb okienkowy
	*rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0,
									 &winM->window, &winM->renderer);

	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(winM->renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetRenderDrawColor(winM->renderer, 0, 0, 0, 255);

	SDL_SetWindowTitle(winM->window, "Beat Them Up");


	winM->screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32,
		0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	winM->scrtex = SDL_CreateTexture(winM->renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		SCREEN_WIDTH, SCREEN_HEIGHT);


	// wy≥πczenie widocznoúci kursora myszy
	SDL_ShowCursor(SDL_DISABLE);

}

//PÍtla wykonujπca siÍ co klatkÍ
void UpdateLoop(WinManager* winM, Object* fighter, Object* platform, Object* domek, int *quit)
{
	SDL_Event event;
	int t1, t2, frames, game;
	double delta, worldTime, fpsTimer, fps;

	char text[128];
	int czarny = SDL_MapRGB(winM->screen->format, 0x00, 0x00, 0x00);
	int zielony = SDL_MapRGB(winM->screen->format, 0x00, 0xFF, 0x00);
	int czerwony = SDL_MapRGB(winM->screen->format, 0xFF, 0x00, 0x00);
	int niebieski = SDL_MapRGB(winM->screen->format, 0x11, 0x11, 0xCC);

	t1 = SDL_GetTicks();
	frames = 0;
	fpsTimer = 0;
	fps = 0;
	worldTime = 0;

	game = 0;

	while (!game && *quit == 0)
	{

		// w tym momencie t2-t1 to czas w milisekundach,
		// jaki uplyna≥ od ostatniego narysowania ekranu
		// delta to ten sam czas w sekundach
		t2 = SDL_GetTicks();
		delta = (t2 - t1) * 0.001;
		t1 = t2;
		worldTime += delta;
		fpsTimer += delta;
		if (fpsTimer > 0.5) {
			fps = frames * 2;
			frames = 0;
			fpsTimer -= 0.5;
		};

		SDL_FillRect(winM->screen, NULL, niebieski);

		DrawSurface(platform);

		DrawSurface(domek);

		DrawSurface(fighter);

		// tekst informacyjny
		DrawRectangle(winM->screen, 4, 4, SCREEN_WIDTH - 8, 36, zielony, czarny);

		sprintf(text, "Timer : %.1lf s", worldTime);
		DrawString(winM->screen, winM->screen->w - (strlen(text) * 8) - 10, 20, text, winM->charset);

		sprintf(text, "%.0lf fps", fps);
		DrawString(winM->screen, 10, 20, text, winM->charset);

		//	      "Esc - exit, \030 - faster, \031 - slower"
		sprintf(text, "Esc - wyjscie, \030 - przyspieszenie, \031 - zwolnienie");
		DrawString(winM->screen, winM->screen->w / 2 - (strlen(text) * 8 / 2), 20, text, winM->charset);

		SDL_UpdateTexture(winM->scrtex, NULL, winM->screen->pixels, winM->screen->pitch);
		//		SDL_RenderClear(renderer);
		SDL_RenderCopy(winM->renderer, winM->scrtex, NULL, NULL);
		SDL_RenderPresent(winM->renderer);

		CheckEvent(event, quit, &game);

		frames++;
	};
}

// main
#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char **argv) {
	int  rc;

	WinManager* winM = (WinManager*)malloc(sizeof(WinManager));

	if(SDL_Init(SDL_INIT_EVERYTHING) != 0) 
	{
		printf("SDL_Init error: %s\n", SDL_GetError());
		return 1;
	}

	SetRenderedWindow(&rc, winM);

	if(rc != 0) {
		SDL_Quit();
		printf("SDL_CreateWindowAndRenderer error: %s\n", SDL_GetError());
		return 1;
		};
	

	// wczytanie obrazka z tekstem
	winM->charset = SDL_LoadBMP("./cs8x8.bmp");
	if(winM->charset == NULL) {
		printf("SDL_LoadBMP(cs8x8.bmp) error: %s\n", SDL_GetError());
		ClearMemory(winM);
		SDL_Quit();
		return 1;
		};
	SDL_SetColorKey(winM->charset, true, 0x000000);

	//Stworzenie objektu pod≥ogi
	Object* platform = InitObject(SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT * StartPointScale, "./images/ulica.bmp", winM);

	//Stworzenie objektu t≥a
	Object* domek = InitObject(SCREEN_WIDTH * StartPointScale, SCREEN_HEIGHT/4, "./images/Domek.bmp", winM);

	//Stworzenie objektu t≥a
	Object* fighter = InitObject(SCREEN_WIDTH /2, SCREEN_HEIGHT * StartPointScale/2, "./images/fighter.bmp", winM);

	int quit = 0;

	while(!quit)
		UpdateLoop(winM, fighter, platform, domek, &quit);

	// zwolnienie powierzchni / freeing all surfaces
	ClearMemory(winM);

	SDL_Quit();
	return 0;
	};
