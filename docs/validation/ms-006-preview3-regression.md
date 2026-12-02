# MS-006 preview3 — activity and unavailable encoder regression

Source changes reject the entire edit transaction before widget detachment or global configuration mutation if a busy target's video configuration ID, encoder ID, or canvas changes, or a referenced video config appears/disappears. Legacy scene-only changes retain the existing live scene-update behavior when both old and new configurations specify explicit scenes and the target participates in the update. Main-source/explicit-scene mode changes and scene changes for omitted active targets are rejected. Shared configs are checked through every busy target, including targets omitted from an import. For an omitted busy target, a missing encoder config is treated as its old config because the application path restores it; an imported config with a matching ID is checked as supplied. Start and stop calls from non-UI threads are queued onto the owning Qt thread; global hotkeys enumerate widgets on that thread. The UI snapshot is advisory. Existing outputs are not stopped automatically.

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

## Transient encoder initialization regression (third review)

Only synthetic unavailable entries are tagged for cleanup. Both missing/unsupported encoders and temporary creation failures use the same placeholder helper. Supported entries remain selectable. Selecting the same supported encoder from its unavailable placeholder retries creation without saving empty video properties over the existing encoder parameters; target-specific non-video edits still save normally.

| ID | Procedure | Expected |
|---|---|---|
| RT-030 | With a disposable native target, inject a temporary failure at the editor's obs_video_encoder_create call (debugger or local test-only build). | Supported encoder remains listed alongside a separate unavailable placeholder. |
| RT-031 | Reload/revisit the target while failure persists. | Exactly one synthetic placeholder; supported entry still present. |
| RT-032 | Remove the failure and select the original supported entry. | Encoder creation retried; normal properties restored; saved video settings retained. |
| RT-033 | While failure persists, accept without editing and compare the privately exported video config against its original. | ID, encoder ID, canvas and encoder parameters unchanged. |

Use a disposable configuration and do not publish exported stream credentials. Fault-injection tests are pending; a missing encoder ID alone does not exercise the temporary creation failure branch. Package version remains preview3.

## Fourth review — preserve legacy live behavior and unrelated imports

| ID | Procedure | Expected |
|---|---|---|
| RT-034 | On a disposable active legacy target already using an explicit scene view, change only its output scene to another existing scene without changing encoder or canvas. | Configuration accepted and existing live scene-view update path switches scenes; no active-source warning. |
| RT-035 | While a disposable legacy output is busy, import a configuration containing only unrelated targets and encoder IDs, then accept. | Import accepted; existing busy target and its old encoder config retained, existing deletion notice shown; output uninterrupted. |
| RT-036 | Repeat RT-035 but include a different target referencing the active target's encoder config ID with a native canvas selection. | Transaction rejected before applying changes; original busy output and config retained. |
| RT-037 | Repeat with the same imported shared ID and a different encoder type. | Transaction rejected; no active encoder replacement. |
| RT-038 | With all affected targets idle, import a native canvas config and save. | Import accepted; native start remains blocked. |

Repeat RT-021–RT-023 to verify the live-activity guard still protects both direct and shared native selections. These checks are manual and pending; no new build or runtime pass is asserted. The guard deliberately retains restrictions on active video configuration ID/type changes and missing references; the false rejection for restored omitted configs is removed, and explicit-scene to explicit-scene changes for targets participating in the update are allowed.

## Fifth review — distinguish legacy scene modes

| ID | Procedure | Expected |
|---|---|---|
| RT-039 | Open editor with idle legacy main-source target; start it after snapshot, then set an explicit scene without changing video config ID and accept. | Rejected; active stream and original config retained. |
| RT-040 | Repeat starting with an explicit scene and selecting main source. | Rejected; active stream and original config retained. |
| RT-041 | While an explicit-scene output is active, select another existing explicit scene without changing encoder or canvas. | Accepted; running scene view switches to new scene. |
| RT-042 | Stop affected outputs and repeat both scene-mode transitions. | Accepted. |
| RT-043 | Import a config changing scene-mode presence for an active target (also test a shared encoder used by an active target omitted from the import). | Rejected before applying changes. |
| RT-044 | Import a config omitting an active explicit-scene target but reusing its encoder config ID with a different explicit scene. | Rejected because omitted targets skip UpdateConfig; original config and output retained. Unrelated imports still pass RT-035. |

All tests above are pending. No compilation or runtime validation is claimed. The import-specific restriction intentionally prevents a retained target from receiving a saved scene change without its live UpdateConfig path running.


## Operator acceptance — 2026-12-02

The operator accepted preview3 for personal use and requested moving on rather than extending manual validation. Evidence is operator-reported, not independent CI or automated UI testing. The local binary and package were reported built and installed on OBS 33.0.0 / Ubuntu 26.04; linkage to libobs and libobs-frontend-api and native canvas symbols, package metadata and APT simulation were checked. The local git HEAD itself was not pasted, so association with source revision `0cde29624d51958845235e90397b58657723dd93` is based on the prescribed build procedure, not an independently verified local SHA.

| Gate | Disposition |
|---|---|
| Smoke tests (8) | Operator reported pass, including startup refusal and horizontal multistream |
| RT-021 | Blocked: destination hotkey does not start while modal editor is open; works after closing |
| RT-022–023 | Exact stale-snapshot scenarios not exercised; active controls disabled as expected; application-time guard exercised through imports below |
| RT-024–029 | Operator reported all pass, including save/restart preservation, explicit replacement, native refusal and horizontal regression |
| RT-030–033 | Deferred: controlled transient encoder creation failure/recovery not injected |
| RT-034–035 | Operator reported pass: live explicit scene switch and unrelated import retaining active target |
| RT-036–037 | Operator reported pass using direct conflicting import of the active target's canvas / encoder ID; original omitted-target variant not independently run |
| RT-038 | Operator reported pass: idle import and native startup refusal |
| RT-039–040 | Operator reported pass via import-based transitions with active output, not stale-snapshot hotkey path |
| RT-041 | Covered by RT-034 |
| RT-042–044 | Operator reported pass, including omitted active target with conflicting shared scene mode or explicit scene |
| RT-014–018 | Passed on preview2; repeat on preview3 waived by operator |
| RT-019–020 | Repeated successfully on preview3 |

Accepted limitations: no controlled stale-snapshot or transient creation failure tests, no exhaustive re-run of earlier UI tests, and no independent CI evidence. Retain these as regression backlog; do not claim all tests passed. Generic encoder parameters notice on a successful live scene switch is a non-blocking UI issue. Native video binding remains intentionally disabled; MS-007 must separately verify canvas ownership and lifetime before enabling native streaming. This is not a general production release sign-off.
