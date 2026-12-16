// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace chiyou {
enum class NetworkEvent : uint32_t {
    CancelNetworkSettings = 0xEDB4818Du,
    DefaultNetworkSettings = 0xA58A8405u,
    InitNetworkSettings = 0x0BD57D40u,
    LAN_CAN_HOST_OR_JOIN = 0xAD93B4DEu,
    LAN_GAMELIST = 0x34077FC0u,
    LAN_PLAYERLIST = 0xCA372C44u,
    LanCreateGame = 0x6850B473u,
    LanInit = 0x87A1F1A5u,
    LanJoinGame = 0x2DEB1CBBu,
    LanShutdown = 0xED528239u,
    NETWORK_SETTING_IPS = 0x60A76541u,
    NETWORK_SETTING_PORT = 0x4550702Cu,
    NETWORK_SETTING_SENDDELAY = 0x84B09CABu,
    NETWORK_SETTING_TELEMETRY = 0xAD0E0DFDu,
    SaveNetworkSettings = 0xB828C74Bu,
    SetNetworkSetting = 0x7D588F55u,
};
inline bool isNetworkQuery(NetworkEvent id) {
    switch (id) {
        case NetworkEvent::LAN_CAN_HOST_OR_JOIN:
        case NetworkEvent::LAN_GAMELIST:
        case NetworkEvent::LAN_PLAYERLIST:
        case NetworkEvent::NETWORK_SETTING_IPS:
        case NetworkEvent::NETWORK_SETTING_PORT:
        case NetworkEvent::NETWORK_SETTING_SENDDELAY:
        case NetworkEvent::NETWORK_SETTING_TELEMETRY:
            return true;
        default: return false;
    }
}
}
