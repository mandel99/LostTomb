# LostTomb Web

Browser version of LostTomb in plain JavaScript (ES modules, no libraries).

Running locally (the File System Access API needs localhost and Chrome/Edge):

    cd web
    python -m http.server 8080

Open http://localhost:8080 and pick the folder of an installed game.

Tests: `npm test` (Node 22 or newer). Porting rules: [PORTING.md](PORTING.md).
