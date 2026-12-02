# MS-006 preview3 — activity and unavailable encoder regression

Source changes reject the entire edit transaction before widget detachment or global configuration mutation if a busy target's video configuration ID, encoder ID, canvas or scene changes. Shared configs are checked through every busy target, including targets omitted from an import. Start and stop calls from non-UI threads are queued onto the owning Qt thread; global hotkeys enumerate widgets on that thread. The UI snapshot is advisory. Existing outputs are not stopped automatically.

An unavailable video encoder is displayed with its original ID, canvas and other saved values; its configuration is not written while the unavailable entry is selected. Explicitly choosing a replacement is permitted. Native selections still fail closed at startup. No native encoder binding is implemented.

## Local validation (not yet run)

Back up OBS profile with OBS closed; use disposable targets and a local RTMP sink or an explicitly authorized private test broadcast for actual active-output tests. Never use a production vertical stream key for these tests.

| ID | Procedure | Expected |
|---|---|---|
| RT-021 | Configure idle disposable legacy target with valid test ingest and start hotkey. Open Edit targets, then invoke the hotkey and verify it actually becomes active. | Output starts while editor is open. If OBS suppresses hotkeys while modal, use an OBS frontend sync-start or other verified start path; otherwise mark untested. |
| RT-022 | With RT-021 active, select native canvas and accept. | Entire edit rejected with active target notice; original output and source unchanged. |
| RT-023 | Repeat with A and B sharing an independent encoder, start A after opening editor, change B's canvas. | Edit rejected; A remains live with original configuration. |
| RT-024 | Export a disposable native target config privately, replace its video encoder ID with a nonexistent ID in JSON, import and reopen. | Unavailable ID displayed, native canvas retained. |
| RT-025 | Accept without editing, reopen/export. | Original video config ID, encoder ID, canvas, scene, resolution, FPS and parameters unchanged. |
| RT-026 | Restart OBS and reopen. | Unavailable encoder and native canvas retained. |
| RT-027 | Choose independent x264 explicitly. | Encoder becomes available; native canvas retained. |
| RT-028 | Start disposable native target both before and after replacement. | Preview refusal; no transmission. |
| RT-029 | Disable/delete disposable targets, stream simultaneously to Twitch and YouTube horizontally. | Existing working configuration unchanged. |

Repeat RT-014–RT-020, and test active legacy bitrate-only edits, idle canvas edits, active-target deletion/import, start-all and stop-all hotkeys, and switching between supported protocols where practical. No claim of local compilation or runtime validation is made.
