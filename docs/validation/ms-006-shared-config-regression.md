# MS-006 — Copilot regression validation (preview2)

The original preview passed compilation, linkage, installation, canvas discovery, selection persistence across restart, fail-closed native start and simultaneous Twitch/YouTube horizontal streaming on the operator's OBS 33 / Ubuntu 26.04 installation (x264, 30 FPS). Those results apply to the original preview, not this revision.

## Remediation

- Refresh cached target panels after committing the outgoing panel, including when deleting a target and revisiting another panel.
- Guard programmatic configuration loads and block video, audio, protocol, scene and canvas combo signals during loading.
- Save canvas/scene only when explicitly edited; reset edit tracking on load.
- Keep native streaming disabled. Do not use real keys for disposable regression targets; leave the production horizontal targets untouched.

## Manual acceptance gates

Stop active outputs before editing. Back up the profile, and use two disposable targets A and B. Use independent video encoders (not the OBS placeholder) and initially the same protocol.

| ID | Procedure | Expected |
| --- | --- | --- |
| RT-014 | Make A and B share one independent video config. Visit A, then B; change B to the native vertical canvas. Return to A, then B. | Both show the vertical canvas. |
| RT-015 | From A change the shared selection to default, then from B change back to vertical; navigate A/B and accept. | Latest explicit change wins. |
| RT-016 | Give A a different independent encoder from B (e.g. x264 vs VAAPI, only if available; do not start either). Set B to vertical. Use A's Share from menu to select B. | A loads B's encoder and canvas; B remains vertical. Repeat in reverse direction using a separate legacy config. |
| RT-017 | Reopen the dialog, navigate, use Share from, and accept without changing source. Also cancel a change in the multi-target dialog. | No unintended source changes or saves from programmatic loading; cancelled edits not persisted. |
| RT-018 | Restart OBS and reopen both targets. | Shared encoder and vertical canvas retained. |
| RT-019 | Attempt to start either disposable target with native canvas selected. | Explicit preview refusal before output creation. No video sent. |
| RT-020 | Delete disposable targets or disable them, then start existing Twitch and YouTube horizontal outputs. | Both work as before. |

Also check target-specific names/settings survive navigation, and verify existing audio/protocol settings and scene mode remain correct. No runtime pass is claimed for preview2 until observed. Keep PR #2 draft and review threads open pending validation.

## Recorded local results — 2026-12-02

Operator confirmed RT-014 through RT-020 successful on preview2, source revision `048ad030aa4bb9e77621bfa4782ddf270630ae20`. This is operator-reported manual runtime evidence; no independent CI execution or automated UI test is claimed. The earlier 13 acceptance checks were reported successful on preview1; horizontal regression, persistence, and startup refusal were repeated in preview2. Both Copilot findings are dispositioned as corrected and locally validated. Native canvas encoding remains intentionally disabled until MS-007.
