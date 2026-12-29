# HetrixWispStatusProxy

HetrixTools can't send custom headers, but the WISP API needs them. This page sits in between:

```
HetrixTools  --GET-->  games.jooiiee.se/HetrixWispStatusProxy/?key=...
                         |  adds Authorization: Bearer <token>
                         |       Accept: application/vnd.wisp.v1+json
                         v
                       <your-panel-address>/api/client/servers/<id>/resources
                         |  reads "status"
                         v
             200 "SERVER_UP"  /  503 "SERVER_DOWN"  /  502 "PROXY_ERROR"
```

## Setup

1. In the WISP panel, create an API token (account → API Credentials).
2. Paste it into `api_token` in `config.php`.
3. Upload `index.php` and `config.php` to the web server (this folder).
4. Open `https://games.jooiiee.se/HetrixWispStatusProxy/?key=<access_key from config.php>` in a browser.
   You should see `SERVER_UP` (or `SERVER_DOWN` if the server is stopped).
5. In HetrixTools add a **Website** uptime monitor:
   - URL: the address from step 4
   - Keyword: `SERVER_UP` (so only a real "running" answer counts as up)

## What the answers mean

| Answer | HTTP | Meaning |
|---|---|---|
| `SERVER_UP` | 200 | WISP says `running` |
| `SERVER_DOWN` | 503 | WISP says `offline`, `starting`, `stopping` (or anything else) |
| `PROXY_ERROR` | 502 / 500 / 403 | Couldn't ask WISP (bad token, panel down, wrong key, config missing) |

The body also shows the status number and players (`players: 3/20`) when WISP reports them.

## Options (`config.php`)

- `servers`: several servers by name, picked with `&server=<name>`.
- `servers`: use the 8-character short id from the panel URL (`/server/<server-id>`); the API answers 404 for the full UUID.
- `up_statuses`: e.g. `['running', 'starting']` to also count "starting" as up.
- Note: the live API answers `"status": "running"` (a word), not the number shown in the WISP docs. Both are handled.
- `access_key`: set to `''` to drop the `?key=` requirement.
- `cache_seconds`: one panel call is reused this long (default 20 s).
- Env var `WISP_API_TOKEN` overrides the token in the file.
