# Evidence and troubleshooting

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](testing.zh.md) · [Guide](README.md)

## What was tested

The maintainer tested Alpha16 with one host and two clients on one PC. In a recorded run, all instances reported setup digest C69CCB59 at initial readback, final recheck and map confirmation. Each logged 59 periodic comparisons through frame 8701. All reported zero differences. The totals below come from the same session.

| Window | Room slot | Game player ID | Local orders | Orders from peers |
| --- | ---: | ---: | ---: | ---: |
| A | 0 | 2 | 217 | 343 |
| B | 1 | 3 | 209 | 351 |
| C | 2 | 4 | 134 | 426 |

Each received total equals the sum of the other two local totals. This is evidence for message exchange, queue order and sampled random state. It cannot establish byte-for-byte equality of every object in the simulation.

The public packaging pass separately verified all six reconstructed archives against Alpha16, three launcher identities, 79 cursor files per instance and 20 mounts. The official multiplayer archive in the reference installation contained 58 map entries. The three-endpoint regression exercises 650 synthetic turns, loss and retransmission, delayed C, rejoin before launch and both join orders. The Jiuli example and a private ten-type mixed fixture compiled. The six historical C# projects built in Release mode. A full match with the newly bundled loader remains unverified.

## Find the first disagreement

Keep all windows visible. Test a four-player map, select three different colors and positions, cancel readiness once and restart. Give C an explicit faction. Move units in one window while building in the others. Compare the same frame in all three out/Logs/*.events.log files. Values are hexadecimal. Logs may include local file paths.

| Symptom or event | What to check |
| --- | --- |
| Setup stops at preparation | Check language, executable digest and the first failing archive. Avoid mixed versions. |
| Missing cursor | The working directory must be PairA, PairB or PairC's Data folder with its Data/Cursors subfolder. Use the supplied launcher. |
| Closed seat or wrong faction row | Compare NATIVE_LOCAL_INDEX values 0, 1, 2 and the map's capacity. All three must have SETUP_APPLIED for the same version. |
| Countdown returns to setup | Compare ENGINE_SETUP_SENT and START_RECHECK_DIGEST. A missing or changed third choice must stop launch. |
| One window loads alone | Check MATCH_BOTH_PUBLISHED, then LOAD_BOTH_CONFIRMED in **all three** files. Historical names still say BOTH. A load wait can time out after 30 seconds. |
| Orders stop | Check ORDER_ARG_UNSUPPORTED, ORDER_WAIT_TIMEOUT and ORDER_HISTORY_MISMATCH. Subsequent local activity can diverge after transport stops. |
| AUDIT_DIFF | Bit 1 indicates different order history. Bit 2 indicates different random state. FIRST_DIFFERENCE_FRAME identifies the first new difference category. |
| No room chat | Look for CHAT_ENTER, CHAT_SENT, CHAT_RECEIVED and CHAT_ROWS. The event log records lengths and counts, not chat content. |

## Regressions worth preserving

In Alpha08 the front end closed its socket while the other process was still launching. Alpha09 separated the match lifetime from the room. Alpha10 added a map barrier. Alpha11–12 moved real orders through the logic list. Alpha14 recorded an access violation in both processes at the first frame, immediately after logging player IDs. An extra native serialization call was the leading suspect. Alpha15 removed it. Alpha15 also retained one two-seat read loop, rejecting games when C had a custom choice. Alpha16 shares one reader between both checks. The synthetic fixture reproduces the old failure and checks that a missing or changed C still fails.
