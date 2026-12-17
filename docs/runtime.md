# Chiyou runtime

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](runtime.zh.md) · [Guide](README.md)

## The room and the simulation use different identities

The three launchers use isolated copies of the same x86 game. [Launcher.cs](../launcher/Launcher.cs) changes the final character of a single-instance identifier at file offset 8220318 in each copy. A, B and C have separate hashes and work directories. [Ep1Native.cpp](../chiyou/Ep1Native.cpp) checks the running image. [Ep1Attach.inl](../chiyou/Ep1Attach.inl) requires the expected version, role, profile and log environment. [VerifyEp1.py](../chiyou/VerifyEp1.py) checks the selected image and callback table before preparation.

[The lobby](../chiyou/Lobby.hpp) uses UDP port 41872 on 127.0.0.1, .2 and .3. Each process generates a fresh ID. Discovery, joins and setup snapshots use those IDs. A owns the map and rules. A client may request a change only to its own seat. The server rejects out-of-range selections, occupied colors and duplicate positions. Map changes clear positions. A new version clears readiness. A five-second countdown requires three occupied, ready seats and a map with at least three positions. Its absolute deadline relies on a shared machine clock.

The original skirmish setup assumed a single local player. Setting names alone left both windows controlling seat zero. The game determines the local seat by matching the game address with the address of a human seat. [SetupControls.inl](../chiyou/SetupControls.inl) uses the native slot initializer, assigns distinct loopback addresses and checks the result. The observed offsets below apply only to this EP1 build.

| Object | Fields |
| --- | --- |
| Game settings | +30 local address, +34 map name, +4C seed, +60 speed, +64 cash, +6C commentary, +74 crates, +78 voice rule, +7C campaign flag |
| Player slot | +04 status, +08 ready, +0C color, +10 start position, +18 faction, +1C team, +38 address, +4C AI personality |

Offsets are hexadecimal. Status 6 is human and 2–5 are AI difficulties. A visible checkbox only establishes rule selection. Voice service is outside the preview.

## From countdown to the first turn

The setup digest covers three session IDs, the version, seed, map identity, rules and every choice. It omits the process-local map number. The original and final checks both use readNativeSetup. [NativeLaunch.inl](../chiyou/NativeLaunch.inl) preserves the authority of A in the lobby. Clients receive one scoped local start authorization after everyone agrees.

| Transport turn | Meaning |
| --- | --- |
| 0 | Verify three distinct local seats, three humans, three ready flags, no AI or observers and a shared seed and digest. |
| 1 | Acknowledge a common load request before invoking StartGame once on each endpoint. |
| 2 | Confirm that each engine accepted its game settings and seed. [MatchLink](../chiyou/MatchLink.inl) retains the socket when the front end unloads. |
| 3 | Wait for all maps at the native loading boundary. [NativeLoad](../chiyou/NativeLoad.inl) updates the existing progress controls. |
| 4 onward | Supply a record from every player on every simulation step, including idle turns. |

[NativeOrders.inl](../chiyou/NativeOrders.inl) processes the translated queue before game logic consumes it. The three room slots map to runtime player IDs, observed as 2, 3 and 4 in one match. The game can allocate different IDs. All three must be valid, distinct and stable. [OrderBatch.hpp](../chiyou/OrderBatch.hpp) accepts opcodes strictly between 0x1F4 and 0x513 except 0x221 and 0x237. Supported value tags are 0, 1, 2, 3, 4, 5, 7 and 8. A batch holds 300 words including the header, with at most 144 arguments per order. Pointer-valued arguments have no wire representation.

Each endpoint buffers 32 turns and tracks the other two acknowledgements independently. [OrderCodec.hpp](../chiyou/OrderCodec.hpp) merges the messages in A, B, C order even when C receives B first. [FrameAudit.hpp](../chiyou/FrameAudit.hpp) compares the previous queue transcript and six random generator words. A queue mismatch stops synchronization. A random difference is logged for investigation. A missing turn can cause a six-second wait. There is no host migration, reconnect during a match or recovery of divergent simulation state.
