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
| N16 | Stall disposable RTMP handshake, stop main/native or disable target; verify UI remains responsive, Stopping prevents restart, canvas/video/audio protected until drain, and no orphan output; repeat with exit/profile/collection barrier |
| N17 | Verify local media lease activates native mix before network start, releases after failure/stop, rejects another active native output and does not prevent subsequent idle video reset; check no additional network connection and measure overhead |
| N15 | Stop during pending start/reconnect callbacks; after teardown, drain the UI queue and verify no stale Streaming/Reconnecting state, status timer restart or old stop event affecting a replacement output |
| N18 | With a disposable stalled native RTMP connection, stop main then switch to a test profile with different video settings while native teardown is pending. PROFILE_CHANGING must drain the worker and release the lease before ResetVideo; confirm new profile dimensions/FPS actually apply, no CURRENTLY_ACTIVE reset failure, and no orphan output. Also switch profiles after normal teardown. |

Configure main OBS x264 CBR 30 FPS, horizontal YouTube reuse main encoders or independent, vertical Aitum Vertical independent x264, blank resolution or exact dimensions, 1x FPS, CBR 6000 kbps starting point, keyframe 2 s, veryfast; reuse main audio or independent AAC. Enable sync start/stop for both YouTube targets. Disable provider's own stream start to avoid duplicate ingest. Use distinct keys; no credentials in diagnostics. No native video lifetime guarantee for arbitrary providers, and no runtime pass claimed.

## Review remediation — callback generation ordering

Copilot PR #3 finding (discussion_r4776890178): advancing the generation before disconnecting old signals allowed an in-flight callback to capture the new generation. `ReleaseOutput()` now disconnects every old signal before advancing the generation and before stopping/releasing the output. OBS 33.0.0 `libobs/callback/signal.c` confirms dispatch holds the per-signal mutex while invoking callbacks and disconnect takes that same mutex. UI tasks are explicitly queued, so the UI teardown does not wait for callbacks that synchronously wait on the UI. N15 records the runtime regression gate; compilation and runtime verification remain pending.

## Review remediation — asynchronous teardown

Copilot discussion_r4777928136 is valid: OBS 33 RTMP stop and destroy both may join connecting thread. Native normal stop/drain moves to a joinable worker; UI disconnects all callbacks before advancing generation and detaching resources. Local raw AV lease stays active until output/service released and worker joined. N16 and N17 remain pending; use a disposable stalled ingest and never production credentials. Destructive lifecycle events intentionally wait for drain. Native requires RTMP, no stream delay, exclusive initially inactive canvas video and the main stream active at start. Provider's own vertical stream/record/replay/virtual camera must be stopped. Legacy horizontal stop path remains unchanged.

## Review remediation — pre-profile-change barrier

Copilot discussion_r4778138390: verified OBS 33.0.0 frontend/widgets/OBSBasic_Profiles.cpp emits PROFILE_CHANGING before ActivateProfile; ResetProfileData calls ResetVideo before PROFILE_CHANGED. Added PROFILE_CHANGING to the native destruction barrier, which joins a pending worker and releases the lease before profile activation. PROFILE_CHANGED remains a fallback. N18 is pending; use disposable profiles and ingest. Intentional blocking drain during profile change remains a preview limitation, unlike ordinary main stop.

Manual review follow-up: N17 additionally verifies explicit checked audio lease acquisition and release, including fail-closed behavior if the audio connection cannot be established. OBS 33 raw output startup does not report internal audio-connect failure, so audio is connected separately using the public `audio_output_connect` API. Test failure injection only if practical; do not mark it passed without evidence.
