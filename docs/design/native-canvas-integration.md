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
