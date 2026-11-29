# Živé debugování Pharaoh.exe v Ghidře

Datum měření: 2026-11-17  
Cíl: `C:\Program Files (x86)\GOG.com\Pharaoh\Pharaoh.exe`  
Debugger: Ghidra 12.1.4 Debugger + lokální `dbgeng`/pybag 2.2.16  
Architektura: PE32 x86 pod WOW64

## Ověřená konfigurace

- `dbgeng.dll`: `C:\Windows\System32`
- obraz byl při spuštění zpřístupněn cestou bez mezer:
  `C:\Users\Daniel\Documents\Codex\2026-11-17\ud\work\pharaoh_game\Pharaoh.exe`
- tato cesta je adresářový junction na původní GOG instalační složku;
- Pharaoh používá relativní cesty, proto musí být CWD instalační adresář;
- základní launcher Ghidry 12.1.4 CWD nepředává. Pro měření bylo dočasně vloženo
  `os.chdir(os.path.dirname(os.path.abspath(target)))` před `ghidra_trace_create()`
  v `data/support/local-dbgeng.py`. Po měření byla změna vrácena.

Profil `dbgeng extra options` byl také vyzkoušen. Jeho wrapper `CreateProcess2`
selhal před startem cíle (`GetLastError() = 2`), přestože soubor i adresář existovaly.
Pro reprodukovatelný běh se proto osvědčil základní profil s explicitním CWD.

## Breakpointy a potvrzené zásahy

| ID | Adresa | Význam | Pozorování |
|---:|---:|---|---|
| 0 | `0x00562FEA` | PE/CRT entry | živý zásah; obraz na `0x00400000` |
| 1 | `0x00413ED0` | skutečný WinMain | živý zásah; návrat do entry na `0x005630B8` |
| 2 | `0x004147F0` | načtení nastavení | živý zásah |
| 3 | `0x004CEC40` | textové katalogy | živý zásah |
| 4 | `0x004CF960` | okno/grafika | staticky připraven; opravený běh vstup do fáze potvrzuje logem |

Při startu jsou před aplikačními breakpointy dva očekávané systémové stop body:
počáteční `INT3` v ntdll a WOW64 breakpoint s kódem `0x4000001F`.

## WinMain: registry a zásobník

Na `EIP=0x00413ED0`:

```text
EAX=00400000  EBX=002fb000  ECX=00000000  EDX=001aff20
ESI=00000000  EDI=00562fea  EIP=00413ed0  ESP=001afef4
EBP=001aff7c  EFL=00000246
```

`dd @esp L5`:

```text
001afef4  005630b8 00400000 00000000 01460933
001aff04  0000000a
```

Z toho plyne klasická 32bitová signatura:

```c
int WINAPI pharaoh_WinMain(
    HINSTANCE hInstance,      /* 0x00400000 */
    HINSTANCE hPrevInstance,  /* NULL */
    LPSTR     lpCmdLine,       /* 0x01460933 v měřeném běhu */
    int       nCmdShow);       /* 10 = SW_SHOWDEFAULT */
```

## Důkaz pracovního adresáře a grafické chybové větve

První běh bez opraveného CWD zapsal `status.txt` vedle Ghidra launcheru:

```text
Err:Could not read sierra.ini
ERR:Exited Pharaoh, 'Pharaoh_Text.eng' or 'Pharaoh_MM.eng' files not found or too large.
```

Po nastavení CWD na instalační složku se `status.txt` zapsal do složky hry a
potvrdil následující pořadí:

```text
OK :Game text loaded.
OK :Not active.
OK :DD 256 cols switching to full screen.
OK :DD SetCooperative Level.
ERR:DD SetMode failed err :
ERR:GFX DirectDraw not enabled.
ERR:gfxBegin failed.
ERR:Exited Pharaoh, couldn't start direct draw.
```

To živě potvrzuje úspěšné dokončení nastavení/textových katalogů, single-instance
větve a vstup do DirectDraw inicializace. Selhání `SetDisplayMode` je omezení
legacy fullscreen DirectDraw v tomto ladicím/desktopovém režimu; nejde o selhání
parseru nebo chybějících herních dat.

## Doporučené pokračování

1. Pro další průchod použít windowed DirectDraw wrapper (např. dgVoodoo/DDrawCompat)
   nebo VM s Windows XP/7 a nativním 16/32bitovým fullscreen režimem.
2. Znovu osadit breakpointy `0x004CF960`, `0x004D0220`, `0x004D0060`,
   `0x00414420` a `0x005394F0`.
3. Po každém stopu uložit registry, `dd @esp`, call stack a posledních 40 řádků
   `status.txt`.
4. Wrappery DirectDraw/Miles/Bink v rekonstrukci držet za rozhraním; parsování
   nastavení, katalogů a DAT lze testovat bez grafického backendu.

