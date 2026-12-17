# Alpha19 multiplayer guide

[中文](alpha19.zh.md) · [Project home](../README.md)

## Private LAN

Use the same preview, game versions and stock maps on each PC. Run prepare.cmd on each computer. Use a trusted private network. The experimental protocol has no authentication or encryption.

1. Copy out/LAN.example.txt to out/LAN.txt on each machine.
2. Put one private IPv4 address on each line, in seat order. Use identical contents on every PC. Blank lines and lines starting with # are ignored. Leave C out for a two-player room.
3. Open LAN-A.cmd on the host, LAN-B.cmd on the second PC, and LAN-C.cmd only for a third player. Each PC binds UDP port 41872 on its own listed address. Allow the game on the private network if Windows prompts. No Internet port forwarding is required.
4. Select Skirmish on all machines. A creates the room. Guests select the advertised room and join. A picks the map and settings. Each player selects their own faction, team, color and starting spot. Ready the guests first. A can then start the five-second countdown.

Example for two PCs

```text
192.168.1.20
192.168.1.21
```

The launcher checks for duplicate entries, invalid addresses and the wrong local seat. Use the IP of the adapter connected to the other players. The in-game network settings page does not replace LAN.txt. Restart all instances after editing the file. Different room sizes and Alpha16 clients cannot join each other.

## Why there are separate shortcuts

Alpha16 redirects the EP1 Skirmish menu into the LAN lobby. The experimental Classic menu also mounted overlapping copies of main_mouse and feg_m_mainMenu3D. Alpha19 Solo uses only the original game, its original resource order and a separate working directory. There is no ASI loader in Solo/Data. No room, network address, ready signal or second player is required. The Classic research tools now exclude both legacy menu overlays when staging a Classic build. Classic campaign assets are outside this release.

## Synchronization and evidence

Each seat has an engine-local address independent of the network adapter. The room size selects the readiness mask, native player counts, map loading barrier, acknowledgment minimum and command merge order. A sends the time remaining on its countdown so peers can use their own monotonic clocks. Gameplay waits for each configured peer's input and processes it in A, B, C order. Frame audit checks compare command history. Random state differences are logged separately.

The host harness tests two and three endpoints, 650 turns per configuration, readiness cancellation, map loading, host exit and a third seat rejected from a two-player game. The three-player run also exercises packet loss and rejoining before launch. These are local loopback tests. Gameplay across multiple physical PCs remains unverified.

For problems compare out/Logs on all PCs. Check LAN_SEATS, LOCAL_SLOT, LAN_BIND_FAILED, COUNTDOWN_ZERO, ENGINE_SETUP_REJECTED, LOAD_BOTH_CONFIRMED and LOGIC_PAIRED_FRAME. The final value on each event line is hexadecimal. If a player drops during a match, exit and recreate the room. Remove private paths and player information before sharing logs.

## Alpha19.1 optional Uprising menu

Start-Versus.cmd opens one host window. Versus-AB.cmd opens two windows on this PC. Select Versus → Skirmish to test the native single-player setup, or Versus → Network for the lobby. The dedicated Start-Solo.cmd continues to use a separate folder without plugins.

The generator keeps the original Uprising menu and adapts its two-item Options dispatch for the Versus dropdown. It preserves the stock skirmish and challenge routes and registers LAN lobby and setup separately. The launcher mounts CYVersus.big without the conflicting CYLan.big and CYRouter.big. Three quality variants have static checks for labels, branch targets and route registration. NATIVE_SETUP_QUERY and NATIVE_LOAD_PASS distinguish native setup and map load from lan_ready and ROOM_ENTER_HOST in the logs.

A presence announcement no longer refreshes the timeout for an existing room. A client that misses the host exit packet can expire its room after 6.5 seconds without valid room traffic. Cancelling readiness also stops the local countdown.

## Skirmish recovery and live checks

If an older preview left Skirmish in client mode, exit all Uprising windows and run **Repair-Skirmish.cmd** from the extracted folder. It backs up skirmish settings containing a Chiyou LAN seat.

EP1 saves Skirmish.ini on setup exit and match start. Older LAN builds could persist room seats in that file. Alpha19.1 separates plugin instances into CYRoom_A.ini, CYRoom_B.ini and CYRoom_C.ini and skips native seat reads and writes in network rooms. Start-Solo.cmd keeps the original Skirmish.ini.

The recovery tool checks local Uprising profiles for the Chiyou seat format, loopback address and port. It renames matching files to Skirmish.ini.alpha19-lan.bak, keeping earlier backups. EP1 regenerates settings on the next run. To restore a backup, close the game, move the new settings aside and rename the backup to Skirmish.ini. Restoring an old room can bring back the issue.

A live solo test loaded a map. Creating and leaving a room then preserved the solo settings. A two-instance test reached countdown and map load and exchanged gameplay orders in both directions. Setup digests, sampled order histories and random states matched. Both games exited normally.
