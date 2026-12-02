# MS-005 — Horizontal streaming baseline

## Evidence

Tested code: `754c548bb51185de716e4485282454fad789ff7a`.
Environment: Ubuntu 26.04 AMD64, OBS 33.0.0 (PPA), GCC 15.2.0, x264 at 30 FPS. Enhanced Broadcasting excluded from the baseline.

- Local CMake configuration and compilation succeeded.
- ELF x86-64 module linked to libobs.so.30 and libobs-frontend-api.so.30; ldd reported no missing libraries.
- Static scan reported no known donation UI markers.
- Debian package `obs-multi-rtmp` version `0.8.0.0+adfree.1` generated; APT simulation required no removals or upgrades; GPL license and locale data included.
- Operator confirmed simultaneous horizontal streams received by Twitch and YouTube, and approved PR #1.

## Limits

Encoder reuse, synchronized start/stop, independent stop, prolonged stability, reconnect and performance statistics have not been separately evidenced. No CI runs were reported for the tested commit. Native additional-canvas binding is not implemented. Stream keys remain plaintext in profile JSON; package permissions need normalization. No general release claim is made.

## Next

MS-006: native canvas discovery, persisted selection and safe failure on missing canvases. MS-007: encoder binding and lifetime management. Keep x264 / 30 FPS as baseline; defer hardware tuning.
