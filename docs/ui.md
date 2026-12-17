# APT menus and room chat

> For the current preview see the [Alpha19 guide](alpha19.md). The notes below describe earlier implementations and test records.

[简体中文](ui.zh.md) · [Guide](README.md)

## Why a visible button was insufficient

Uprising ships a single-player menu path. The RA3 LAN screens expect game queries, events and a working setup object. A menu entry alone can display a screen with closed seats or no response to Create Game. Likewise, changing a CSF label verifies the string lookup only. A mod that changes an actual compiled field is a stronger test of asset loading.

BAB can compile APT inputs when the source dependencies exist. In the available modding files, some XML declarations point to external aptbuildxml outputs. This preview reconstructs the tested screens from the local compiled assets. [generate_ui.py](../tools/generate_ui.py) builds these six overrides in launch priority order.

| Package | Role |
| --- | --- |
| CYSettings112 | Network settings page. An IP displayed here does not enable cross-PC networking. |
| CYEnglish | Merge missing network strings while preserving EP1 records. |
| CYRouter | Route the skirmish and scenario branches to the lobby and game setup. Add the RA3 chat class and registration to the EP1 root. |
| CYSetup112 | Initialize the local skirmish data and redirect host, seat, ready and start actions to Chiyou. |
| CYLobby112 | Use RA3 lobby controls for game and player lists, create and join. |
| CYLan | Route the main menu's Skirmish entry into the LAN flow. |

[apt_chain.py](../tools/apt_chain.py) follows the English 1.12 SKU mounts. [merge_apt.py](../tools/merge_apt.py) resolves versioned manifests and inherits zero-length records from the parent using type and instance IDs. The resulting streams use EP1 headers. Default, low and medium paths must all match the [six reference hashes](../tools/alpha16.sha256) before staging.

## Connecting the original controls

The setup script requests Skirmish mode to create the local map and player objects because the Network path is incomplete. The plugin handles CY_SLOT_STATE and READY_STATUS. The native controls retain their original player text keys and map coordinates. The host selects the map, resources and rules. A second click releases the local starting position.

EP1 retained the chat symbol and a refresh event, but the root lacked the RA3 ChatComponent script. The generator appends a sprite, export, initialization block, private constant pool and registration action. It keeps the existing symbol numbers, remaps 91 constants and adjusts 23 aligned references. These offsets are specific to the supported files. If they change, preparation must stop.

[ChatControls.inl](../chiyou/ChatControls.inl) publishes text rows, COUNT and COLORS to the original widget. Event 0x5342 requests a refresh. Room join, leave, readiness and countdown share that display. [RoomChat.hpp](../chiyou/RoomChat.hpp) limits messages to 160 UTF-16 code units, eight pending sends and 24 history lines. Recipient checks and per-peer acknowledgements prevent duplicate delivery on retries. Player chat is limited to connected room members. The preview has no global chat service.

The original campaign, co-op tutorial, statistics, movies and Internet lobby are research topics. Menu experiments for those features are excluded from the six-package build.
