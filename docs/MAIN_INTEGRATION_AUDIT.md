# Danny Steele main integration audit

## Scope and authorization

The user explicitly requested Danny's outstanding pull requests integrated into main, further updates, and recovery of forgotten content. This supersedes older draft-only instructions in the historical handoff. No branch or private source material is to be deleted.

The audit started from main `840b50fbc2078d30cc1d6c575f9158e591059b16` and newer source `762abb63779387cb35c792a188a8ceabd120a68e` (120 commits ahead, none behind). Its gallery successor `bf5c2ef9cd2b5929c67e165e30af9c2e93b88a10` changes only screenshots and reports.

## Outstanding contributions

| PR | Audited head | Preservation decision |
| --- | --- | --- |
| [#18](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/18) | `b1119eafe0b2655b1778ec8ba5850f692381efb3` | Gameplay retained in newer implementation; preserve original ancestry. |
| [#53](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/53) | `28937c3d64dee1080e9f7cbe00225b960458c682` | Recover 28 rooms, 42 workshop rounds and artwork into current world. |
| [#54](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/54) | `290f50b4508da9f25e94224bc1a6c736324659c8` | Source is already ancestral to the current development branch. |
| [#55](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/55) | `d3180c38fa625d2c3917b0106a9165d19350f695` | Source is already ancestral to the current development branch. |
| [#56](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/56) | `1449e95cc920aad2d56966c28b3edf2f54226436` | Source is already ancestral to the current development branch. |
| [#57](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/57) | `e03345ce9844b7126550da68a9f48f7326aeaeac` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#58](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/58) | `78c329a3d4fa04e66fd7dfa7452332e6854124a1` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#59](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/59) | `932d5d21bc6a30cbabe1b6b6d93ac9a3eda0bf68` | Source is already ancestral to the current development branch. |
| [#60](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/60) | `45d31b560ad4abfaf6949d6d20630a6d8eb74d4f` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#61](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/61) | `08426f311aee45d7cee65c3e7cac53d6503ba24d` | Source is already ancestral to the current development branch. |
| [#62](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/62) | `27b7cb339bfa274239e8432f94c5b0f5b5a97955` | Source is already ancestral to the current development branch. |
| [#63](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/63) | `2be4d38fd619673d590c8654395a0c0cf5798792` | Source is already ancestral to the current development branch. |
| [#64](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/64) | `d64ea43d950fad7cf9267430546b968f81257e37` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#65](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/65) | `8d7c99c7b9d9210039c7cf96e8bb984d5d870194` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#66](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/66) | `35bb86504e6b45deedf9522cb051268a1d15c101` | Only the branch's final gallery commit diverges; preserve ancestry and current captures. |
| [#67](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/67) | `48d35b2070a345e45fd27120cb25998f22079624` | Source is already ancestral to the current development branch. |
| [#68](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/68) | `762abb63779387cb35c792a188a8ceabd120a68e` | Source is already ancestral to the current development branch. |

PR #53 is a real missing feature. Its earlier first-person optimization has a later implementation, so recovering its rooms must keep the current renderer. PR #18's five regional observations match current scripts word for word, while routed navigation, contextual risk controls, both-camera guidance, and FACTS/CARE timing have newer implementations and tests. Its original implementation remains in history.

For #57, #58, #60 and #64–66, independent `git rev-list` and `git diff-tree` checks found one unrepresented commit per head, each affecting only `docs/screenshots/`. A history-preserving merge keeps those versions without replacing the current gallery.

The rescue branch adds the missing `.github/workflows/offline-rescue.yml`; it provides a manual full-history bundle and source/cartridge backup. It is retained without running a new recurring task.

## Other Danny repositories

- Original GBA: `masong0508-lab/danny-steel`, main `198941e6b0f37c48456f0de9a497aeb3e929c655`. No pull requests or additional branch heads. Original art, MIDI, generated title/background/music data and tools are retained in the current game. Host background test: 873 views, zero differences. [Successful exact-source build](https://github.com/masong0508-lab/danny-steel/actions/runs/36642317680).
- GBC: `masong0508-lab/danny-steel-gbc`, main `baf81dba6ac12e849965d0a78e9a04becbfd2f0f`. No pull requests or additional branch heads. This is a separate title port, not a verified full-campaign port. Host tests and the original GBDK build pass; no new gameplay-parity claim. [Successful exact-source build](https://github.com/masong0508-lab/danny-steel-gbc/actions/runs/36717905225).

## Validation ledger

- The current 71-group CI failed `tests/life_choices_test.c` because its old direct-cafe route did not select the newly introduced CAFE TIME option. Reproduced locally before editing. The correction uses real input through the new menu and retains every original reward, exhaustion, repeat, doctor-access and render assertion, adding no-cost cancellation coverage. The focused test passes after the correction.
- Exact-source emulator capture for `762abb6` passes both Spare Chair routes through real SRAM resume, with zero dropped inputs or emulator errors. Both inserted opening shots measure 29.864 page flips/s; the first lasts 2.210 s. This is pre-interior-integration evidence, not a release of the combined candidate.
- The same baseline overhead window measures 11.946 and moving first-person measures 15.031 page flips/s. Do not relabel those as 30 FPS.
- Combined candidate `16048fb09301074729f9b550c57bfb899ab32c09` passed all **72 host groups**, including all **2,688** site/world entry and return combinations. Its tree `045ab27046128cbe8e6cede3d36746762bd713ad` is byte-identical to the independently reviewed local preparation. [Build](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46222973957).
- The exact ARM cartridge is **6,448,384 bytes**, SHA-256 `1f47dc70b2d6f1aac891a272c75f3138e72477c99dece337da1b48c302c4b0e0`. Static IWRAM is **24,328/24,576** bytes and EWRAM **190,768/196,608**. All four cached-opening limits pass unchanged.
- Fresh [mGBA capture](https://github.com/masong0508-lab/danny-steel-sprite-intro/actions/runs/46222973941) identifies that same ROM. Both Spare Chair routes pass; the laundry probe walks to world 85's relocated door `(21,2)`, completes three rounds, verifies slot 0's CRC/mask, loads the saved game and repeats all rounds without another reward. Runtime failures, dropped input and emulator errors are zero. This tests same-session Load Game, not physical power-cycle durability.
- The 132-frame sun and 84-frame traffic shots remain complete at **29.864 page flips/s**; overhead is **11.946**, stationary first person **28.968**, and walking first person **15.031** in the tested windows. No all-scene 30 FPS or hardware-performance claim is made.

## Integration outcome

PR [#68](https://github.com/masong0508-lab/danny-steel-sprite-intro/pull/68)
merged as `f8b5ae640ce9bb71833d2aa96a084e4002daa8fc`. Its tree exactly matches
the verified candidate plus screenshot-only successor
`f98acd0464e4c1f620d093c1a96c72c678c3da62`. All 17 audited outstanding heads
and the old main are ancestors. The newer cafe-test and handoff commits through
`074c55658988b698fd8da27f54aa4107a4a6d383`, which arrived during this work,
are also preserved.

GitHub marked #18, #53, #54 and #68 merged. The 13 remaining stacked PRs
(#55–67) were closed with integration links after confirming their exact heads
were already in main; GitHub rejected retargeting because there were no new
commits left. The open PR count is zero. Every historical branch remains.
All 17 review submissions/thread lists were checked; no unresolved review
feedback existed at the audit snapshot.

The broader audit covered all 68 PRs. Thirteen previously closed/unmerged
PRs (#24–28, #31, #34, #36–37, #39–41 and #43) are archived renderer
experiments whose closure discussions record worse/negligible measured
cadence or an unfavorable ROM-size trade-off. Their file lists contain no
missing playable content or authored game assets. They retain their original
PR refs. The historical choir screenshot in #41 is a gallery capture, not
a missing Studio implementation; the current integrated mixer is retained.

Main's source-specific publication and final package provenance are recorded
in [the active handoff](DEVELOPMENT_HANDOFF.md).

## Private and earlier recovery material

The original uploaded videos and V4 private mattes remain separate. They must not be committed to public source. Older c6c0929 artwork was explicitly rejected; that cartridge is not the current release. Historical recovery archives are retained as references rather than replacing newer gameplay.

