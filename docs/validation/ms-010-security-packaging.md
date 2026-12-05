# MS-010 credential security and packaging remediation

Scope: personal-use Linux OBS 33, existing profile schema preserved. No keyring/encryption claim. Stream credentials remain plaintext in the owner-only profile and explicit private backup; OBS and output plugins still receive them in memory. Full disk encryption and private backup handling remain relevant.

- POSIX profile and export writes: owner-only mode 0600 before writing, same-directory temporary file and atomic rename, checked writes/fsync/close. Existing owned regular files are tightened in place on load; legacy .bak/.tmp copies are secured without deleting them. No new rolling .bak is created. Symlinks, hard links, wrong owner and special files fail closed. Parent directory must be trusted; prior exposed backups outside the plugin are not automatically discovered or repaired.
- Failed profile load blocks autosave for that profile until reload/repair. Invalid import root/arrays and duplicate or missing object IDs are rejected. This is not comprehensive untrusted-import schema validation.
- Export defaults to shareable (empty service/output/encoder parameter objects, targets disabled); manually review labels/scene names and other retained metadata before sharing. Full export needs explicit confirmation and is plaintext, with private file permissions. Import remains compatible with legitimate existing full exports; reconfigure parameters and enable targets after shareable import.
- Plugin logging suppresses JSON parse exception text. OBS/third-party service and output logs can still include URLs or credentials; avoid placing secrets in URLs where possible and inspect logs before sharing. No claim of global OBS log redaction.
- Windows/other non-POSIX platforms: QSaveFile best effort; ACL security not established. Linux preview only.
- Linux CMake installs data with explicit 0644/0755 rather than source permissions. scripts/package-deb.sh builds with umask 022, normalizes extracted package directories/data, removes exact duplicate Depends clauses, verifies archive permissions and metadata. Run as regular user, not root. A failed check is a packaging failure.
- Dock labels identify additional targets and explain main stream controls. No change to streaming orchestration.

## Validation gates

| ID | Test | Status |
|---|---|---|
| S01 | Compile/load on OBS 33 Ubuntu; current profiles retain targets, encoder settings and keys; inspect only file modes, never key contents | Pending |
| S02 | Existing 0644 profile and legacy .bak/.tmp become 0600; newly saved profile stays 0600 under umask 022 and 077 | Pending |
| S03 | Full private backup requires explicit confirmation; file 0600; round-trip with disposable keys | Pending |
| S04 | Shareable export omits all service/output/encoder params, targets disabled; original config unchanged | Pending |
| S05 | Reject symlink/hardlink/special file and failed writes without truncating original; malformed profile blocks autosave | Pending |
| S06 | Malformed import and duplicate IDs rejected; no parse payload in plugin logs | Pending |
| S07 | Build versioned package with caller umask 077; dpkg-deb archive inspection and non-root installed locale readability; single exact obs-studio dependency | Pending |
| S08 | New labels/tooltips; main OBS controls and independent additional-target start/stop unchanged | Pending |
| S09 | Re-run AT-007 refused connection, plus bounded stalled handshake test and recovery | Pending |
| S10 | Record CPU/render/encode/network/lag during three-stream 15-minute soak; compare with baseline | Pending |

Prior MS-007–009 operator acceptance remains valid for the tested binary. S09/S10 require real workstation execution; do not mark them passed by inference.
