#include "net/client.hpp"

#include "log/logger.hpp"
#include "net/constants.hpp"

#include <raknet/RakPeerInterface.h>
#include <raknet/RakNetworkFactory.h>
#include <raknet/PacketEnumerations.h>
#include <raknet/NetworkTypes.h>
#include <raknet/BitStream.h>

#include <cstring>

namespace ofc::net {

namespace {

// Single active client - only one connection at a time.
Client* g_active_client = nullptr;

void rpc_trampoline(RakNet::RPCParameters* p, void* extra) {
    if (!p || !extra || !g_active_client) return;
    const int rpc_id = *static_cast<int*>(extra);
    const std::size_t bytes = (p->numberOfBitsOfData + 7) / 8;
    g_active_client->invoke_rpc(rpc_id, p->input, bytes);
}

} // namespace

Client::Client() noexcept = default;

Client::~Client() noexcept {
    disconnect();
    delete server_id_;
    server_id_ = nullptr;
}

bool Client::connect(const std::string& host, std::uint16_t port,
                     const std::string& password) noexcept {
    peer_ = RakNet::RakNetworkFactory::GetRakPeerInterface();
    if (!peer_) return false;

    if (!peer_->Initialize(1, 0, 30)) {
        OFC_LOG_ERROR("RakNet Initialize() failed");
        return false;
    }

    register_rpcs();

    server_id_ = new RakNet::PlayerID{};
    if (!peer_->Connect(host.c_str(), port,
                        password.empty() ? nullptr : const_cast<char*>(password.c_str()),
                        static_cast<int>(password.size()))) {
        OFC_LOG_ERROR("RakNet Connect() failed");
        return false;
    }

    g_active_client = this;
    OFC_LOG_INFO("Connecting to %s:%u ...", host.c_str(), port);
    return true;
}

void Client::register_rpcs() noexcept {
    if (!peer_) return;

    for (int i = 0; i < 252; ++i) {
        rpc_slots_[i] = i;
        peer_->RegisterAsRemoteProcedureCall(
            static_cast<RakNet::RPCID>(i),
            rpc_trampoline,
            &rpc_slots_[i]);
    }
    OFC_LOG_DEBUG("Registered 252 RPC slots");
}

bool Client::poll() noexcept {
    if (!peer_) return false;

    bool exit_requested = false;
    while (auto* p = peer_->Receive()) {
        handle_packet(p);
        peer_->DeallocatePacket(p);
        if (!connected_) exit_requested = true;
    }
    return !exit_requested;
}

bool Client::send_raw(const void* data, std::size_t bytes) noexcept {
    if (!peer_ || !server_id_ || !connected_) return false;

    RakNet::BitStream bs;
    bs.Write(static_cast<const char*>(data), static_cast<int>(bytes));
    return peer_->Send(&bs, RakNet::HIGH_PRIORITY, RakNet::RELIABLE, 0,
                       *server_id_, false);
}

bool Client::send_rpc(std::uint8_t rpc_id, const void* data, std::size_t bytes) noexcept {
    if (!peer_ || !server_id_ || !connected_) return false;

    RakNet::BitStream bs;
    if (data && bytes)
        bs.Write(static_cast<const char*>(data), static_cast<int>(bytes));

    return peer_->RPC(static_cast<RakNet::RPCID>(rpc_id), &bs,
                      RakNet::HIGH_PRIORITY, RakNet::RELIABLE, 0,
                      *server_id_, false, false,
                      RakNet::UNASSIGNED_NETWORK_ID, nullptr);
}

void Client::disconnect() noexcept {
    if (!peer_) return;
    if (g_active_client == this) g_active_client = nullptr;

    if (connected_) {
        peer_->Disconnect(300);
    }
    RakNet::RakNetworkFactory::DestroyRakPeerInterface(peer_);
    peer_ = nullptr;
    connected_ = false;
}

void Client::invoke_rpc(int id, const std::uint8_t* data, std::size_t len) noexcept {
    if (on_rpc_) on_rpc_(static_cast<std::uint8_t>(id), data, len);
}

void Client::handle_connected(RakNet::Packet* p) noexcept {
    if (server_id_) *server_id_ = p->playerId;

    std::uint32_t ch = 0;
    if (p->length >= 5) {
        const auto* tail = p->data + p->length - 4;
        ch = static_cast<std::uint32_t>(tail[0])
           | (static_cast<std::uint32_t>(tail[1]) << 8)
           | (static_cast<std::uint32_t>(tail[2]) << 16)
           | (static_cast<std::uint32_t>(tail[3]) << 24);
    }
    challenge_ = ch;
    connected_ = true;

    OFC_LOG_INFO("RakNet connection accepted (challenge=0x%08X)", ch);
    if (on_connected_) on_connected_(ch);
}

void Client::handle_packet(RakNet::Packet* p) noexcept {
    if (!p || p->length == 0) return;

    const auto id = p->data[0];
    switch (id) {
        case RakNet::ID_CONNECTION_REQUEST_ACCEPTED:
            handle_connected(p); return;
        case RakNet::ID_DISCONNECTION_NOTIFICATION:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::Server);
            return;
        case RakNet::ID_CONNECTION_LOST:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::Lost);
            return;
        case RakNet::ID_CONNECTION_ATTEMPT_FAILED:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::AttemptFailed);
            return;
        case RakNet::ID_CONNECTION_BANNED:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::Banned);
            return;
        case RakNet::ID_NO_FREE_INCOMING_CONNECTIONS:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::Full);
            return;
        case RakNet::ID_INVALID_PASSWORD:
            connected_ = false;
            if (on_disconnect_) on_disconnect_(DisconnectReason::BadPassword);
            return;
        default:
            if (on_packet_) on_packet_(id, p->data, p->length);
            return;
    }
}

} // namespace ofc::net