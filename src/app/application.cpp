#include "app/application.hpp"

#include "log/logger.hpp"
#include "math/math.hpp"
#include "net/auth.hpp"
#include "net/client.hpp"
#include "net/constants.hpp"
#include "util/signal.hpp"

#include <raknet/BitStream.h>
#include <raknet/NetworkTypes.h>
#include <raknet/RakPeerInterface.h>
#include <raknet/RakNetworkFactory.h>

#include <array>
#include <chrono>
#include <cstring>
#include <thread>

namespace ofc {

namespace {

void write_quat_identity(RakNet::BitStream& bs) {
    bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f); bs.Write(1.0f);
}

void handle_server_packet(const std::uint8_t* data, std::size_t len,
                          float (&pos)[3], bool& spawned,
                          net::Client& client) {
    // AUTH_KEY (0x29)
    if (data[0] == samp::auth_key_packet_id) {
        if (len <= 2) {
            std::array<char, 64> gpci{};
            samp::auth::generate_gpci(gpci.data(), samp::default_gpci_factor);
            const auto h = static_cast<unsigned char>(std::strlen(gpci.data()));
            RakNet::BitStream bs;
            bs.Write(static_cast<unsigned char>(samp::auth_key_packet_id));
            bs.Write(h);
            bs.Write(gpci.data(), h);
            client.send_raw(bs.GetData(), bs.GetNumberOfBytesUsed());
            OFC_LOG_DEBUG("AUTH_KEY response (GPCI)");
            return;
        }
        const auto challenge_len = static_cast<unsigned char>(data[1]);
        if (challenge_len == 0 || len < 2u + challenge_len) return;

        char response[samp::auth_response_length + 1] = {0};
        if (samp::auth::generate_omp_response(
                reinterpret_cast<const char*>(data + 2),
                challenge_len, response)) {
            const auto h = static_cast<unsigned char>(std::strlen(response));
            RakNet::BitStream bs;
            bs.Write(static_cast<unsigned char>(samp::auth_key_packet_id));
            bs.Write(h);
            bs.Write(response, h);
            client.send_raw(bs.GetData(), bs.GetNumberOfBytesUsed());
            OFC_LOG_DEBUG("AUTH_KEY response (OMP)");
        }
        return;
    }

    if (data[0] >= samp::id_player_sync && data[0] <= samp::id_spectator_sync)
        return;

    OFC_LOG_DEBUG("Unknown packet 0x%02X (%zu bytes)", data[0], len);
    (void)pos; (void)spawned;
}

void handle_server_rpc(std::uint8_t rpc_id, const std::uint8_t* data, std::size_t len,
                       float (&pos)[3], bool& spawned, net::Client& client) {
    // Silence noisy init RPCs
    switch (rpc_id) {
        case 43: case 44: case 83: case 84: case 105: case 134:
            return;
        default: break;
    }

    RakNet::BitStream bs(const_cast<unsigned char*>(data),
                         static_cast<unsigned int>(len), false);

    switch (rpc_id) {
        case samp::rpc_init_game:
            OFC_LOG_INFO("InitGame — spawning");
            {
                RakNet::BitStream cls;
                cls.Write(0);
                client.send_rpc(samp::rpc_request_class,
                                cls.GetData(), cls.GetNumberOfBytesUsed());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            client.send_rpc(samp::rpc_request_spawn, nullptr, 0);
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            client.send_rpc(samp::rpc_spawn, nullptr, 0);
            break;

        case samp::rpc_scr_set_spawn_info: {
            // int32 skin, float pos[3], float angle
            int skin = 0; float x = 0, y = 0, z = 0, a = 0;
            if (bs.Read(skin) && bs.Read(x) && bs.Read(y) && bs.Read(z) && bs.Read(a)) {
                pos[0] = x; pos[1] = y; pos[2] = z;
                spawned = true;
                OFC_LOG_INFO("Spawn pos: (%.2f, %.2f, %.2f)", x, y, z);
            }
            break;
        }

        case samp::rpc_request_class: {
            unsigned char outcome = 0;
            if (bs.Read(outcome) && outcome) {
                int skin = 0; float x = 0, y = 0, z = 0, a = 0;
                if (bs.Read(skin) && bs.Read(x) && bs.Read(y) && bs.Read(z) && bs.Read(a)) {
                    pos[0] = x; pos[1] = y; pos[2] = z;
                    spawned = true;
                    OFC_LOG_INFO("RequestClass pos: (%.2f, %.2f, %.2f)", x, y, z);
                }
            }
            break;
        }

        case samp::rpc_scr_set_player_pos: {
            float x = 0, y = 0, z = 0;
            if (bs.Read(x) && bs.Read(y) && bs.Read(z)) {
                pos[0] = x; pos[1] = y; pos[2] = z;
                OFC_LOG_INFO("SetPlayerPos: (%.2f, %.2f, %.2f)", x, y, z);
            }
            break;
        }

        case samp::rpc_client_message: {
            unsigned int color = 0, mlen = 0;
            bs.Read(color);
            bs.Read(mlen);
            if (mlen > 0 && mlen < 256) {
                std::array<char, 256> buf{};
                bs.Read(buf.data(), mlen);
                OFC_LOG_INFO("[CHAT] %.*s", static_cast<int>(mlen), buf.data());
            }
            break;
        }

        case samp::rpc_scr_display_game_text: {
            int type = 0, time = 0, mlen = 0;
            bs.Read(type); bs.Read(time); bs.Read(mlen);
            if (mlen > 0 && mlen < 512) {
                std::array<char, 512> buf{};
                bs.Read(buf.data(), mlen);
                OFC_LOG_INFO("[GAMETEXT] %.*s", static_cast<int>(mlen), buf.data());
            }
            break;
        }

        case samp::rpc_connection_rejected: {
            unsigned char reason = 0;
            bs.Read(reason);
            OFC_LOG_ERROR("ConnectionRejected reason=%u", reason);
            break;
        }

        default:
            OFC_LOG_TRACE("[RPC] id=%u", rpc_id);
            break;
    }
}

} // namespace

struct Application::Impl {
    Config cfg;
    net::Client client;

    float pos[3] = {0.0f, 0.0f, 3.0f};
    bool  spawned = false;
    bool  running = true;

    std::chrono::steady_clock::time_point last_sync;
    std::chrono::steady_clock::time_point last_ping;

    explicit Impl(Config c) : cfg(std::move(c)) {}

    void send_sync_packet() {
        if (!spawned) return;
        RakNet::BitStream bs;
        bs.Write(static_cast<unsigned char>(samp::id_player_sync));
        bs.Write(static_cast<std::uint16_t>(0));
        bs.Write(static_cast<std::uint16_t>(0));
        bs.Write(static_cast<std::uint16_t>(0));
        bs.Write(pos[0]); bs.Write(pos[1]); bs.Write(pos[2]);
        write_quat_identity(bs);
        bs.Write(static_cast<std::uint8_t>(100));
        bs.Write(static_cast<std::uint8_t>(0));
        bs.Write(static_cast<std::uint8_t>(0));
        bs.Write(static_cast<std::uint8_t>(0));
        bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f);
        bs.Write(static_cast<std::uint16_t>(0xFFFF));
        bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f);
        bs.Write(static_cast<std::int32_t>(-1));
        client.send_raw(bs.GetData(), bs.GetNumberOfBytesUsed());
    }

    void send_aim_packet() {
        if (!spawned) return;
        RakNet::BitStream bs;
        bs.Write(static_cast<unsigned char>(samp::id_aim_sync));
        bs.Write(static_cast<std::uint8_t>(4));
        bs.Write(0.1f); bs.Write(0.1f); bs.Write(0.1f);
        bs.Write(pos[0]); bs.Write(pos[1]); bs.Write(pos[2]);
        bs.Write(0.0f);
        bs.Write(static_cast<std::uint8_t>(0));
        bs.Write(static_cast<std::uint8_t>(4));
        bs.Write(static_cast<std::uint8_t>(0x55));
        client.send_raw(bs.GetData(), bs.GetNumberOfBytesUsed());
    }
};

Application::Application(Config config) noexcept
    : impl_(std::make_unique<Impl>(std::move(config))) {}

Application::~Application() noexcept = default;

int Application::run() noexcept {
    auto& c = *impl_;

    c.client.set_on_connected([this](std::uint32_t challenge) {
        auto& cc = *impl_;

        std::array<char, 64> gpci{};
        samp::auth::generate_gpci(gpci.data(), cc.cfg.gpci_factor);

        const auto nick_len = static_cast<unsigned char>(cc.cfg.nickname.size());
        const auto gpci_len = static_cast<unsigned char>(std::strlen(gpci.data()));
        const auto ver_len  = static_cast<unsigned char>(cc.cfg.client_version.size());

        RakNet::BitStream bs;
        bs.Write(static_cast<int>(cc.cfg.netgame_version));
        bs.Write(static_cast<unsigned char>(1));
        bs.Write(nick_len);
        bs.Write(cc.cfg.nickname.data(), nick_len);
        bs.Write(challenge ^ static_cast<std::uint32_t>(cc.cfg.netgame_version));
        bs.Write(gpci_len);
        bs.Write(gpci.data(), gpci_len);
        bs.Write(ver_len);
        bs.Write(cc.cfg.client_version.data(), ver_len);

        cc.client.send_rpc(samp::rpc_client_join,
                           bs.GetData(), bs.GetNumberOfBytesUsed());
        OFC_LOG_INFO("ClientJoin sent (ver=%d nick=%s)",
                     cc.cfg.netgame_version, cc.cfg.nickname.c_str());
    });

    c.client.set_on_rpc([this](std::uint8_t id, const std::uint8_t* data, std::size_t len) {
        auto& cc = *impl_;
        handle_server_rpc(id, data, len, cc.pos, cc.spawned, cc.client);
    });

    c.client.set_on_packet([this](std::uint8_t id, const std::uint8_t* data, std::size_t len) {
        (void)id;
        auto& cc = *impl_;
        handle_server_packet(data, len, cc.pos, cc.spawned, cc.client);
    });

    c.client.set_on_disconnect([this](net::DisconnectReason r) {
        const char* msg = "unknown";
        switch (r) {
            case net::DisconnectReason::Server:        msg = "server disconnected"; break;
            case net::DisconnectReason::Lost:          msg = "connection lost"; break;
            case net::DisconnectReason::AttemptFailed: msg = "attempt failed"; break;
            case net::DisconnectReason::Banned:        msg = "banned"; break;
            case net::DisconnectReason::Full:          msg = "server full"; break;
            case net::DisconnectReason::BadPassword:   msg = "invalid password"; break;
        }
        OFC_LOG_WARN("Disconnected: %s", msg);
        impl_->running = false;
    });

    if (!c.client.connect(c.cfg.host, c.cfg.port, c.cfg.password)) {
        return 1;
    }

    c.last_sync = std::chrono::steady_clock::now();
    c.last_ping = c.last_sync;

    while (c.running && !util::should_shutdown()) {
        if (!c.client.poll()) break;

        const auto now = std::chrono::steady_clock::now();

        if (now - c.last_sync >= std::chrono::milliseconds(c.cfg.sync_interval_ms)) {
            c.send_sync_packet();
            c.send_aim_packet();
            c.last_sync = now;
        }

        if (now - c.last_ping >= std::chrono::seconds(c.cfg.ping_interval_sec)) {
            c.client.send_rpc(samp::rpc_update_scores_pings_ips, nullptr, 0);
            c.last_ping = now;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    if (util::should_shutdown() && c.client.is_connected()) {
        OFC_LOG_INFO("Disconnecting from server...");
    }
    c.client.disconnect();
    return 0;
}

} // namespace ofc