# LostTomb Web – pravidla překladu

Cíl: hratelný LostTomb v prohlížeči. Zachovává herní logiku C rekonstrukce
(`game/`), ale nekopíruje ji 1:1 (bez emulace paměti, offsetů a Win32).

## Zásady

- Čisté ES moduly, žádné externí knihovny, žádný bundler.
- UI = HTML/CSS (`index.html`, `css/`, `js/ui/`); herní mapa = `<canvas>` (`js/render/`).
- Originální soubory hry čte prohlížeč ze složky, kterou vybere hráč
  (File System Access API, Chrome/Edge). Do gitu nikdy nejdou.
- Každá funkce má nad sebou stručný JSDoc komentář (1–2 věty, co dělá).
- Funkce camelCase, třídy PascalCase, konstanty UPPER_SNAKE. Žádná hex čísla
  bez jména: pojmenovaná konstanta nebo enum objekt (`BuildingType.Firehouse`).
- **Nikde žádné nativní adresy** (`0x004D58B0` apod.) – ani v kódu, komentářích,
  dokumentaci či `porting-map.csv`. Odkazuje se jménem C funkce a souborem.
  Datové konstanty formátů piš desítkově nebo jako pojmenovanou konstantu;
  hex jen tam, kde je to bitová maska/barva a dává smysl (`UNCOMPRESSED_FLAG`).
- Moderní JS: `const`/`let`, třídy s `#private` poli, `async`/`await`,
  destrukturalizace, `?.`/`??`, `for…of`, šablonové řetězce, žádné `var`
  ani callbackové pyramidy.
- Simulace (`js/sim/`) nesahá na DOM ani canvas: dostane `state`, vrátí/změní
  `state`. Díky tomu jde testovat v Node (`npm test`).
- Žádné globální proměnné; sdílený stav jde přes `context` / `state`.

## Responzivní UI (ne hitboxy)

- Z C UI kódu se přebírá jen **logika**: jaké akce okno nabízí, kdy je
  tlačítko aktivní, jaký text/hodnotu ukazuje. Nepřebírají se pixelové
  souřadnice, obdélníky tlačítek, ruční hit-testy ani pevné 640×480/1024×768.
- Ovládací prvky jsou sémantické HTML (`<button>`, `<input type=range>`,
  `<select>`, `<dialog>`, seznamy); klik, fokus a klávesnice řeší prohlížeč.
- Rozložení přes CSS grid/flex, velikosti přes `clamp()`/`rem`; musí fungovat
  od úzkého okna po širokoúhlý monitor (`@media` pro úzké obrazovky).
- Canvas mapy sleduje velikost svého prvku (`ResizeObserver`) a ostří na
  `devicePixelRatio`. Hit-test zůstává jen na mapě (dlaždice pod kurzorem).
- Originální grafika (rámy, ikony) se smí použít jako vzhled, ne jako layout.

## Struktura

| Složka | Obsah | C předloha |
|---|---|---|
| `js/core/` | stav hry, smyčka, event bus | `game/core`, `game/runtime` |
| `js/platform/` | herní složka, ukládání | `game/platform` |
| `js/assets/` | parsery `.sg3/.555`, `.eng`, `.map`, `.pak` | `game/assets` |
| `js/render/` | canvas mapa, sprity | `game/rendering` |
| `js/ui/` | HTML obrazovky a panely | `game/ui` |
| `js/sim/` | simulace: budovy, chodci, ekonomika, … | `game/building`, `walker`, `city`, `commerce`, … |

## Postup překladu (dávka)

1. Kořenový agent vybere spojenou skupinu C funkcí (10–30) a cílový JS modul.
2. Překladatel (Haiku) dostane brief podle šablony níže, napíše JS + test.
3. `npm test` musí projít; kořenový agent zkontroluje a zapíše řádky do
   `porting-map.csv` (C adresa/jméno → JS soubor/funkce, stav).

## Šablona briefu pro překladatele

```
Přelož do JS modulu web/js/<cesta>.js tyto C funkce: <jména> z <C soubory>.
Pravidla: web/PORTING.md. Čti jen uvedená těla funkcí (rg -n, ohraničené výřezy).
Zachovej logiku, ne paměťový layout: struktury -> objekty, pole -> pole/TypedArray,
globály -> pole na `state`. Každá funkce: JSDoc 1-2 věty. Bez externích knihoven.
UI: přenes jen akce/stavy, ne souřadnice a hit-testy; layout = HTML + CSS grid/flex.
Přidej test do web/tests/<modul>.test.js. Spusť `npm test` ve web/.
Vrať: změněné soubory, počet funkcí, výsledek testů, nejasnosti (max 10 řádků).
```

Stav: `porting-map.csv` (`CName,CSource,JsFile,JsName,Status,Note`; Status =
`todo|ported|tested|skipped`).
