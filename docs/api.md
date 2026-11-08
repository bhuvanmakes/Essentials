# HTTP API (Pilot 1, provisional)

All JSON responses: `{"ok":true,...}` or `{"ok":false,"error":"..."}`. Paths are absolute (`/a/b`), URL-encoded.

| Method | Path | Params | Notes |
|---|---|---|---|
| GET | `/` | – | Self-contained web UI |
| GET | `/api/status` | – | `sd_ok,total,used,free,busy,heap_free` |
| GET | `/api/list` | `path` | `entries:[{name,dir,size}]`, dotfiles hidden |
| GET | `/api/download` | `path` | Streamed, `Content-Disposition` with UTF-8 name |
| POST | `/api/upload` | `dir`, `size` (bytes hint), multipart field `file` | 409 if exists, 507 if not enough space |
| POST | `/api/mkdir` | `path` | 409 if exists |
| POST | `/api/delete` | `path`, `confirm=yes` | Files or empty folders only; never root |

Errors: 400 invalid input, 404 missing, 409 conflict, 503 SD unavailable, 507 no space, 500 SD failure.
