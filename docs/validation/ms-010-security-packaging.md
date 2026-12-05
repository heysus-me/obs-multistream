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

## Repeatable test commands

Run on the Linux workstation from the source checkout, with OBS closed for builds/installation. Use only disposable stream keys for test exports and endpoints.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/private-config-file-test.cpp -o /tmp/multistream-private-config-test
/tmp/multistream-private-config-test
cmake --build build --parallel "$(nproc)"
(umask 077; ./scripts/package-deb.sh '0.8.0.0+adfree.4~preview1')
sudo apt install --simulate ./release/obs-multistream-0.8.0.0+adfree.4~preview1-amd64.deb
```

Before installing, back up the OBS profile privately and retain the previous package. After install/startup, inspect modes only (never print config contents):

```bash
find "$HOME/.config/obs-studio/basic/profiles" -maxdepth 2 -type f \
  -name 'obs-multi-rtmp.json*' -printf '%m %p\n'
namei -l /usr/share/obs/obs-plugins/obs-multi-rtmp/locale/en-US.ini
```

The active profile JSON and known .bak/.tmp should be 0600 after loading. Other profiles not yet loaded may still require manual protection; historical exports/backups may require separate remediation. Run dummy-key export/import tests in a disposable profile; do not overwrite the production targets with a shareable export.

### S09 — failed and stalled connection

1. Use a disposable test target with independent x264, Aitum Vertical, native resolution, 1x FPS, no delay, dummy key, sync-start off. Keep the real vertical target stopped. Main streaming must be active, ideally with private/test destinations.
2. With nothing listening on localhost:19355, try `rtmp://127.0.0.1:19355/live`; verify failure/reconnect, stop, and successful native restart.
3. Run `python3 scripts/rtmp-stall-test.py --hold 15`. Start the test target and wait for the terminal's Accepted line. Stop the native target or main stream while the handshake is pending. Confirm the UI remains responsive, the target shows Stopping, and the other output (if independently stopped) continues. Wait for the bounded listener to exit and target to return idle. Restart the real native target.
4. Repeat using a disposable profile and switch profiles after stopping main but before teardown drains; a blocking drain is expected at profile change, not ordinary main stop. Verify changed video settings apply. Never send real credentials to the test server.

### S10 — workload and performance

Record an OBS Stats baseline with Twitch + horizontal YouTube, then repeat with native vertical enabled at the same gameplay scene and settings for 15 minutes. Record average OBS CPU, GPU usage if available, skipped frames due to encoding lag, missed frames due to rendering lag, network dropped frames, output bitrate and actual ingest resolution/FPS. Use `pidstat -p "$(pgrep -xo obs)" 5 180` if sysstat is available and OBS Stats for frame counts. This measures the incremental native-stream workload, not the isolated cost of the media lease. Isolated lease overhead requires instrumented comparison; do not infer it from total CPU alone.

## Local verification evidence

The standalone POSIX helper and test blobs from f6d0c82 were copied byte-for-byte (Git blob hashes verified) into a Linux test container and compiled with g++ C++17, -Wall -Wextra -Werror -pedantic. Tests passed as a non-root user. The exact package-deb.sh blob passed bash syntax and a synthetic CPack DEB fixture test under caller umask 077, with deliberately private source locale permissions and duplicate obs-studio dependency; resulting archive contained 0755 directories, 0644 locale, and a single obs-studio dependency. These are helper/fixture tests, not a build of the actual OBS plugin. The updated helper and test blobs at e1d5626 (377b0066dcbb9e6a2e6d01cb6cc12f4d799dbe9a and 71805ffc04c212693ff5f215d0cf391652f4c258) were independently hash-verified, compiled with the same strict flags, and passed as the non-root nobody user, including oversized write rejection and preservation after failed temporary-file creation. The full OBS SDK is not available in the test container.

The analogous Vertical Canvas Linux resource permission defect was corrected separately in heysus-me/obs-vertical-canvas PR #1, commit 23e72ba0fb4f17eb96f1706c46d05597edb298da. The companion packaging script and actual Vertical Canvas build/install remain unverified. Neither PR is merged as part of this work.
