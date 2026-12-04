# MS-006 / MS-007 — Native canvas integration

## Goal

Twitch horizontal and YouTube horizontal share the existing OBS x264 encoder; YouTube vertical uses an independently encoded native vertical canvas. Baseline is OBS 33, Ubuntu 26.04 AMD64, 30 FPS. Enhanced Broadcasting and hardware optimization are out of scope.

## Implementation sequence

1. Verify native canvas API declarations and ownership contracts against installed OBS 33 SDK. Discover canvases after frontend initialization; prefer a stable identity if supported, otherwise explicit name matching with ambiguity rejection.
2. Extend the video encoder configuration (not merely the destination) with a backward-compatible canvas selector; absent selection means legacy behavior. Add UI selection and persistence. Existing scene-specific and main encoder sharing modes remain intact.
3. Introduce a canvas binding abstraction that resolves references at output startup, rejects missing/removed/uninitialized canvases and never silently falls back to horizontal. Validate shared encoder identity includes canvas binding; never rebind an active encoder across canvases.
4. Verify how the canvas provider starts, resets and destroys video. Retaining an obs_canvas_t reference alone does not establish video_t lifetime. If the native API cannot guarantee a stable active video lifetime, implement an explicit provider lifecycle contract before enabling streaming. Stop or reject unsafe canvas/profile changes.
5. Bind an independent encoder to native vertical video only after lifetime checks. Release output/encoder before releasing the canvas binding. Preserve existing audio routing.

## Acceptance gates

- Existing horizontal profiles load and stream unchanged.
- Native vertical canvas is discoverable and selectable; choice survives restart.
- Missing canvas, incompatible shared encoder and uninitialized video produce actionable errors without fallback or crash.
- Two horizontal outputs plus independent vertical output receive expected scene and aspect ratio, using separate YouTube keys for the same broadcast when account supports it.
- Stop/restart, independent output failure, OBS shutdown, profile/scene collection changes and canvas removal/reset are safe; no dangling references or duplicate outputs.
- Verify encoder reuse with logs or instrumentation, 30 FPS, actual ingest resolution, and sustained streaming. No credentials in diagnostics.

## Deferred

Unified orchestration refinements, credential hardening, packaging permissions, CI and hardware benchmarking. No native canvas implementation or runtime validation is claimed by this design record.

## MS-006 preview implementation

Canvas names are enumerated when the editor loads its video configuration; duplicate names are excluded, and saved missing/ambiguous selections are displayed rather than silently replaced. Selection lives in the video encoder configuration and therefore applies to all targets sharing that configuration. The selector is disabled for main/recording encoder reuse and for active targets/encoder configurations represented in the editor snapshot. Named canvas destinations are deliberately refused at startup before output creation. This is a discovery/persistence preview only, not a usable vertical output. Name-based identity does not survive rename automatically; stable identity and actual SDK compilation, editor behavior, active editing and profile persistence require validation. Native video lifetime and encoder binding remain MS-007 gates.

## MS-007–009 initial encoding preview

Scoped to the audited Aitum Vertical provider, independent obs_x264, portrait 30 FPS, divisor 1, no scaling (blank resolution or exact canvas output). Main OBS stream must already be active. A strong canvas ref is retained before binding; exact unique name, initialized video and channel 0 are checked, occupied encoder IDs rejected, parent video verified. Output is released before the canvas ref. Main stream is a startup prerequisite; the local media lease described below independently protects media through asynchronous teardown. Native output teardown is requested on main stopping/stopped, collection changing/cleanup, profile events and exit. A guard timer detects removal, changed video identity or empty channel. This is a constrained candidate, not a general provider lease; avoid profile/collection or canvas-size changes and plugin unload during live production use pending validation.

Source audit: OBS tag 33.0.0 libobs/obs-canvas.c (reset refuses active own mix; removal marks object), libobs/obs.c (global reset refuses active video), libobs/obs-encoder.c (set_video refuses active/initialized encoder), libobs/obs-output.c (destruction waits and releases encoders). Provider heysus-me/obs-vertical-canvas 7d894b41000bfc667b3ce6f41462d4d8316db467 StartVideo initializes only absent video, DestroyVideo detaches provider encoders, ClearScenes/StopOutputs clear channel. No provider change. Actual installed SDK and lifecycle behavior remain gates. Other providers, shared native encoders, scaled/hardware native output, standalone native startup and alternate FPS deferred.

MS-008 candidate allows two legacy outputs plus separate native destination; actual three-ingest acceptance pending. MS-009 sync-start occurs on STREAMING_STARTED after main encoders are available; sync-stop on STREAMING_STOPPING, native always stops with main regardless of sync flag. Dock Start all/Stop all remains additional destinations only. Queued callbacks carry output generation guard. No atomic group start or rollback of unrelated outputs.

## Async native teardown and media lease (PR #3 follow-up)

OBS 33.0.0 RTMP stop/destruction can join the connect thread even during initial connection (when obs_output_active may be false). Native stop, main stop, disable, channel loss and natural terminal callbacks now detach the output and service after disconnecting callbacks and advancing the generation, then drain them on a joinable worker. The destination remains busy/Stopping until completion; the UI timer polls completion, joins, releases the local media lease and retained canvas, then restores Idle. No worker touches UI/global configuration. Shutdown, profile/collection destruction and widget destruction deliberately join outstanding teardown before OBS can invalidate resources. Thread-creation failure falls back to synchronous drain rather than leak media. Existing legacy horizontal stop behavior is not changed.

A registered local raw AV output (no network, discards frames) pins the selected native mix and OBS audio before native RTMP starts. OBS 33 libobs/obs-output.c hook_data_capture calls start_raw_video; libobs/obs.c increments raw_active after successful raw connect; canvas and global video reset reject active mixes, and audio reset rejects active audio. The preview refuses a previously active native mix so it can confirm its own lease activated it. This adds a single-native-output restriction, RTMP-only native mode and no native stream delay. The pin persists until RTMP output and service drain, including connecting/reconnecting and main stop. Strong canvas ref protects object lifetime. Direct forced plugin unload or concurrent third-party reset outside the audited frontend contract is not supported. No runtime proof yet; pin overhead and actual OBS frontend interactions require testing.

Profile-switch ordering (Copilot discussion_r4778138390): OBS 33 emits PROFILE_CHANGING before ActivateProfile, which calls ResetProfileData/ResetVideo before PROFILE_CHANGED. Native teardown must drain and release its raw AV lease at PROFILE_CHANGING, not merely PROFILE_CHANGED, to allow new profile video settings to take effect. The barrier applies even while the main stream is already stopped and native teardown is still pending. PROFILE_CHANGED remains a defensive fallback; normal main stop remains asynchronous.

Manual follow-up review: OBS 33 `start_raw_audio` does not propagate `audio_output_connect` failure to `obs_output_begin_data_capture`. Supersede the combined raw AV lease implementation with a raw video-only output and a separate checked `audio_output_connect` on mix 0 (discard callback). Both must be acquired before RTMP starts and remain owned until network output/service destruction. A failed audio connect unwinds the video lease through the startup cleanup guard. The ordinary profile creation path emits PROFILE_LIST_CHANGED before ActivateProfile, already included in the barrier. Runtime validation remains pending.
