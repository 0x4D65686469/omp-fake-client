#pragma once

#include <cstdint>
#include <cstddef>

namespace ofc::samp {

// RPC IDs - from SAMP 0.3.7 / open.mp
enum RpcId : std::uint8_t {
    rpc_server_join         = 137,
    rpc_server_quit         = 138,
    rpc_init_game           = 139,
    rpc_client_join         = 25,
    rpc_request_class       = 128,
    rpc_request_spawn       = 129,
    rpc_spawn               = 52,
    rpc_chat                = 101,
    rpc_enter_vehicle       = 26,
    rpc_exit_vehicle        = 154,
    rpc_update_scores_pings_ips = 155,
    rpc_connection_rejected = 130,
    rpc_client_message      = 93,
    rpc_scr_set_player_name = 11,
    rpc_scr_set_player_pos  = 12,
    rpc_scr_set_player_health = 14,
    rpc_scr_set_player_armour = 66,
    rpc_scr_set_player_skin = 153,
    rpc_scr_set_spawn_info  = 68,
    rpc_scr_display_game_text = 73,
    rpc_scr_dialog_box      = 61,
    rpc_scr_show_text_draw  = 134,
    rpc_scr_hide_text_draw  = 135,
    rpc_scr_edit_text_draw  = 105,
    rpc_scr_create_object   = 44,
    rpc_scr_toggle_player_spectating = 124,
};

// Packet IDs
enum PacketId : std::uint8_t {
    id_player_sync     = 203,
    id_vehicle_sync    = 204,
    id_passenger_sync  = 205,
    id_aim_sync        = 206,
    id_bullet_sync     = 207,
    id_unoccupied_sync = 208,
    id_trailer_sync    = 209,
    id_markers_sync    = 210,
    id_spectator_sync  = 211,
};

// Protocol constants
constexpr std::uint8_t  auth_key_packet_id     = 0x29;
constexpr std::size_t   auth_response_length   = 40;
constexpr std::size_t   max_nickname_length    = 24;
constexpr int           default_netgame_version = 4057;
constexpr std::uint32_t default_gpci_factor    = 0x3e9;

} // namespace ofc::samp