#pragma once

#include "net/fwd.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <string>

namespace ofc::net {

enum class DisconnectReason {
    Server, Lost, AttemptFailed, Banned, Full, BadPassword,
};

using OnConnected    = std::function<void(std::uint32_t challenge)>;
using OnRpc          = std::function<void(std::uint8_t id, const std::uint8_t* data, std::size_t len)>;
using OnPacket       = std::function<void(std::uint8_t id, const std::uint8_t* data, std::size_t len)>;
using OnDisconnected = std::function<void(DisconnectReason)>;

class Client {
public:
    Client() noexcept;
    ~Client() noexcept;
    Client(const Client&)            = delete;
    Client& operator=(const Client&) = delete;

    bool connect(const std::string& host, std::uint16_t port,
                 const std::string& password) noexcept;

    bool poll() noexcept;

    bool send_raw(const void* data, std::size_t bytes) noexcept;
    bool send_rpc(std::uint8_t rpc_id, const void* data, std::size_t bytes) noexcept;

    void disconnect() noexcept;

    bool is_connected() const noexcept { return connected_; }
    std::uint32_t challenge() const noexcept { return challenge_; }

    void set_on_connected(OnConnected cb)    { on_connected_  = std::move(cb); }
    void set_on_rpc(OnRpc cb)                { on_rpc_        = std::move(cb); }
    void set_on_packet(OnPacket cb)          { on_packet_     = std::move(cb); }
    void set_on_disconnect(OnDisconnected cb){ on_disconnect_ = std::move(cb); }

    /// Invoked from the RakNet trampoline. Public only for the C trampoline.
    void invoke_rpc(int id, const std::uint8_t* data, std::size_t len) noexcept;

private:
    void register_rpcs() noexcept;
    void handle_packet(RakNet::Packet* p) noexcept;
    void handle_connected(RakNet::Packet* p) noexcept;

    RakNet::RakPeerInterface* peer_       = nullptr;
    RakNet::PlayerID*         server_id_  = nullptr;
    std::array<int, 252>      rpc_slots_{};
    bool                      connected_  = false;
    std::uint32_t             challenge_  = 0;

    OnConnected    on_connected_;
    OnRpc          on_rpc_;
    OnPacket       on_packet_;
    OnDisconnected on_disconnect_;
};

} // namespace ofc::net