# SdlStreetFighter

Dwuwymiarowa gra bijatyka (beat 'em up) napisana w C++ z użyciem biblioteki SDL2. Postać gracza walczy na ulicy z kilkoma przeciwnikami, wykonuje ciosy i kombinacje, a za trafienia zdobywa punkty. Cała grafika to animowane sprite'y w formacie BMP.

## Spis treści

- [Funkcje](#funkcje)
- [Sterowanie](#sterowanie)
- [Kombinacje](#kombinacje)
- [Wymagania i budowanie](#wymagania-i-budowanie)
- [Struktura repozytorium](#struktura-repozytorium)

## Funkcje

- Chodzenie po ulicy w czterech kierunkach, kamera podąża za postacią.
- Zwykły cios i kopnięcie oraz animacje otrzymywania obrażeń i śmierci.
- System kombinacji klawiszy z ograniczeniem czasu między naciśnięciami (bufor ostatnich akcji).
- Do 3 przeciwników jednocześnie, w dwóch typach z różnym zachowaniem (`enemyCombat`, `enemyRino`). Przeciwnicy ruszają za graczem, gdy podejdzie w ich zasięg, i atakują z bliska.
- Punkty i bonusy za trafienia, szczególnie za kombinacje.
- Tryb deweloperski z podglądem informacji pomocniczych.
- Okno pełnoekranowe (rozmiar dopasowany do pulpitu).

## Sterowanie

| Klawisz | Akcja |
| --- | --- |
| `W` / `S` / `A` / `D` | ruch w górę / w dół / w lewo / w prawo |
| `P` | cios |
| `K` | kopnięcie |
| `M` | włączenie i wyłączenie widoku deweloperskiego |
| `N` | nowa gra |
| `Esc` | wyjście |

## Kombinacje

Klawisze trzeba nacisnąć kolejno, a odstęp między nimi nie może przekroczyć 0,3 s.

| Sekwencja | Efekt |
| --- | --- |
| `K` `K` `K` | kombinacja kopnięć (kickcombo) |
| `P` `K` `P` | kombinacja ciosów niskich (lowpunchcombo) |
| `D` `D` | doskok w prawo |
| `A` `A` | doskok w lewo |

## Wymagania i budowanie

Projekt jest przygotowany dla **Windows** i **Visual Studio** (toolset v143, czyli VS 2022). Biblioteka SDL2 2.0.10 jest dołączona do repozytorium (`SDL2-2.0.10/`, `libSDL2.a`, `SDL2.dll`), więc nie trzeba jej instalować osobno.

1. Otwórz plik `szablon2vs19.sln` w Visual Studio.
2. Wybierz konfigurację `x64` (`Debug` lub `Release`).
3. Zbuduj i uruchom projekt (`F5`).

Gra wczytuje grafiki ze ścieżek względnych (`./images/...`, `./cs8x8.bmp`), więc musi być uruchamiana z katalogu głównego projektu. Plik `SDL2.dll` musi leżeć obok pliku wykonywalnego (dla konfiguracji `x64/Debug` jest już w repozytorium).

## Struktura repozytorium

```
.
├── main.cpp                  # cały kod gry
├── images/                   # sprite'y (BMP) animacji: idle, move, punch, kick,
│                             # kickcombo, lowpunchcombo, dash, punched, dead
│                             # oraz tło i ulica; każdy ma wariant "Flipped"
├── cs8x8.bmp                 # czcionka bitmapowa do wyświetlania tekstu
├── SDL2-2.0.10/              # nagłówki i biblioteki SDL2
├── szablon2vs19.sln          # rozwiązanie Visual Studio
└── szablon2vs19.vcxproj      # projekt Visual Studio
```
