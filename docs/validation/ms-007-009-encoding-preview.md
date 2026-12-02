# MS-007–009 encoding preview validation

All gates pending. Keep MS-006 preview3 rollback package and private profile backup. Review before building.

| ID | Gate |
|---|---|
| N01 | OBS 33 compilation, linkage, plugin load |
| N02 | Two horizontal outputs unchanged; standalone horizontal with independent AAC |
| N03 | Native wrong encoder/FPS/resolution, missing/ambiguous canvas or scene override fails closed |
| N04 | Main stopped refuses native; main running, ready Aitum Vertical binds x264; log portrait dimensions |
| N05 | Private test ingest verifies vertical composition, aspect ratio, 30 FPS and audio |
| N06 | Stop/restart native independently with main live; no stale encoder |
| N07 | Second output sharing native config refuses without disrupting first |
| N08 | Disposable bad ingest, reconnect and restart; horizontal unaffected |
| N09 | Main stop during native connect/reconnect and active streaming; no hang/orphan |
| N10 | Private test only: canvas removal/channel loss, profile/collection transitions and exit; record limitations |
| N11 | Main Twitch sync-starts both YouTube streams; verify three ingests |
| N12 | Main stop, sync-stop, disabled targets, duplicate start prevention |
| N13 | Independent destination failure/stop, 15–30 minute soak, CPU/network/lag |
| N14 | MS-006 persistence, unavailable encoder and active edit/import guard regression |

Configure main OBS x264 CBR 30 FPS, horizontal YouTube reuse main encoders or independent, vertical Aitum Vertical independent x264, blank resolution or exact dimensions, 1x FPS, CBR 6000 kbps starting point, keyframe 2 s, veryfast; reuse main audio or independent AAC. Enable sync start/stop for both YouTube targets. Disable provider's own stream start to avoid duplicate ingest. Use distinct keys; no credentials in diagnostics. No native video lifetime guarantee for arbitrary providers, and no runtime pass claimed.
