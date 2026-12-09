#include <raknet/RakPeerInterface.h>
#include <raknet/RakNetworkFactory.h>
#include <raknet/PacketEnumerations.h>
#include <raknet/NetworkTypes.h>
#include <raknet/BitStream.h>

#include "rpcs.hpp"
#include "SAMPRakNet.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <thread>

extern int gen_gpci(char buf[64], unsigned long factor);

namespace {

constexpr const char*    kServerHost    = "127.0.0.1";
constexpr unsigned short kServerPort    = 7777;
constexpr const char*    kNickname      = "FakeClient";
constexpr const char*    kClientVersion = "0.3.7-R5";
constexpr int            kNetGameVer    = 4057;
constexpr unsigned long  kGpciFactor    = 0x3e9;
constexpr unsigned char  kAuthKeyId     = 0x29;

RakNet::RakPeerInterface* g_peer = nullptr;
RakNet::PlayerID          g_serverId{};
unsigned int              g_challenge = 0;

float g_pos[3]   = {0.0f, 0.0f, 3.0f};
float g_angle    = 0.0f;
bool  g_spawned  = false;

std::array<int, 256> g_rpcIds{};

void send_client_join(unsigned int challenge) {
    const unsigned int challengeResp = challenge ^ static_cast<unsigned int>(kNetGameVer);

    std::array<char, 64> gpci{};
    gen_gpci(gpci.data(), kGpciFactor);
    const auto nickLen = static_cast<unsigned char>(std::strlen(kNickname));
    const auto gpciLen = static_cast<unsigned char>(std::strlen(gpci.data()));
    const auto verLen  = static_cast<unsigned char>(std::strlen(kClientVersion));

    RakNet::BitStream bs;
    bs.Write(kNetGameVer);
    bs.Write(static_cast<unsigned char>(1));
    bs.Write(nickLen);
    bs.Write(kNickname, nickLen);
    bs.Write(challengeResp);
    bs.Write(gpciLen);
    bs.Write(gpci.data(), gpciLen);
    bs.Write(verLen);
    bs.Write(kClientVersion, verLen);

    g_peer->RPC(RPC_ClientJoin, &bs,
                RakNet::HIGH_PRIORITY, RakNet::RELIABLE, 0,
                g_serverId, false, false,
                RakNet::UNASSIGNED_NETWORK_ID, nullptr);

    std::printf("[>] ClientJoin (challengeResp=0x%08X)\n", challengeResp);
}

// AUTH_KEY response
void send_auth_key(const char* challenge, size_t challengeLen) {
    char response[SAMPRakNet::AUTH_RESPONSE_LENGTH + 1] = {0};
    if (!SAMPRakNet::GenerateAuthResponse(challenge,
                                          static_cast<unsigned int>(challengeLen),
                                          response)) {
        return;
    }
    const auto hLen = static_cast<unsigned char>(std::strlen(response));
    RakNet::BitStream bs;
    bs.Write(static_cast<unsigned char>(kAuthKeyId));
    bs.Write(hLen);
    bs.Write(response, hLen);
    g_peer->Send(&bs, RakNet::SYSTEM_PRIORITY, RakNet::RELIABLE, 0,
                 g_serverId, false);
    std::printf("[>] AUTH_KEY sent\n");
}

void handle_auth_key(const RakNet::Packet* p) {
    if (p->length <= 2) {
        std::array<char, 64> gpci{};
        gen_gpci(gpci.data(), kGpciFactor);
        const auto hLen = static_cast<unsigned char>(std::strlen(gpci.data()));
        RakNet::BitStream bs;
        bs.Write(static_cast<unsigned char>(kAuthKeyId));
        bs.Write(hLen);
        bs.Write(gpci.data(), hLen);
        g_peer->Send(&bs, RakNet::SYSTEM_PRIORITY, RakNet::RELIABLE, 0, g_serverId, false);
        return;
    }
    const auto nameLen = static_cast<unsigned char>(p->data[1]);
    if (nameLen > 0 && p->length >= 2u + nameLen) {
        send_auth_key(reinterpret_cast<const char*>(p->data + 2), nameLen);
    }
}

// Spawn
void send_rpc(RakNet::RPCID id, RakNet::BitStream* bs = nullptr) {
    RakNet::BitStream empty;
    if (!bs) bs = &empty;
    g_peer->RPC(id, bs, RakNet::HIGH_PRIORITY, RakNet::RELIABLE, 0,
                g_serverId, false, false,
                RakNet::UNASSIGNED_NETWORK_ID, nullptr);
}

void do_spawn() {
    RakNet::BitStream cls;
    cls.Write(0);
    send_rpc(RPC_RequestClass, &cls);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    send_rpc(RPC_RequestSpawn);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    send_rpc(RPC_Spawn);
    std::printf("[>] Spawn sequence sent\n");
}

// Parse spawn position from RPC 68 - 128 - 12
void parse_spawn_info(RakNet::BitStream& bs) {
    // PLAYER_SPAWN_INFO layout (SAMP 0.3.7):
    //   int32 iSkin; float vecPos[3]; float fRotation;
    //   int32 iTeam; int32 iModel; int32 iUnknown[3]; ...
    int   skin = 0;
    float x = 0, y = 0, z = 0, angle = 0;

    if (!bs.Read(skin))       return;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z)) return;
    if (!bs.Read(angle))      return;

    g_pos[0] = x; g_pos[1] = y; g_pos[2] = z;
    g_angle  = angle;
    std::printf("[+] Spawn pos set: skin=%d pos=(%.2f,%.2f,%.2f) angle=%.2f\n",
                skin, x, y, z, angle);
}

// Sync packets
// Format: [ID_PLAYER_SYNC = 0xCB][68-byte OnFootData]
void send_player_sync() {
    if (!g_spawned) return;

    RakNet::BitStream bs;
    bs.Write(static_cast<unsigned char>(0xCB));       // ID_PLAYER_SYNC
    bs.Write(static_cast<uint16_t>(0));               // lrAnalog
    bs.Write(static_cast<uint16_t>(0));               // udAnalog
    bs.Write(static_cast<uint16_t>(0));               // wKeys
    bs.Write(g_pos[0]);
    bs.Write(g_pos[1]);
    bs.Write(g_pos[2]);
    // quaternion identity
    bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f); bs.Write(1.0f);
    bs.Write(static_cast<uint8_t>(100));              // health
    bs.Write(static_cast<uint8_t>(0));                // armour
    bs.Write(static_cast<uint8_t>(0));                // weapon
    bs.Write(static_cast<uint8_t>(0));                // specialAction
    bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f);   // moveSpeed
    bs.Write(static_cast<uint16_t>(0xFFFF));          // surfInfo
    bs.Write(0.0f); bs.Write(0.0f); bs.Write(0.0f);   // surfOffsets
    bs.Write(static_cast<int32_t>(-1));               // animationId

    g_peer->Send(&bs, RakNet::HIGH_PRIORITY, RakNet::UNRELIABLE_SEQUENCED, 0,
                 g_serverId, false);
}

// Format: [ID_AIM_SYNC = 0xCE][32-byte AimSync]
void send_aim_sync() {
    if (!g_spawned) return;

    RakNet::BitStream bs;
    bs.Write(static_cast<unsigned char>(0xCE));       // ID_AIM_SYNC
    bs.Write(static_cast<uint8_t>(4));                // byteCamMode
    bs.Write(0.1f); bs.Write(0.1f); bs.Write(0.1f);   // vecAimf1
    bs.Write(g_pos[0]); bs.Write(g_pos[1]); bs.Write(g_pos[2]);  // vecAimPos
    bs.Write(0.0f);                                   // fAimZ
    bs.Write(static_cast<uint8_t>(0));                // byteCamExtZoom
    bs.Write(static_cast<uint8_t>(4));                // byteWeaponState = MORE_BULLETS
    bs.Write(static_cast<uint8_t>(0x55));             // bUnk

    g_peer->Send(&bs, RakNet::HIGH_PRIORITY, RakNet::UNRELIABLE_SEQUENCED, 0,
                 g_serverId, false);
}

// RPC dispatch
void on_rpc_common(unsigned int rpcId, RakNet::RPCParameters* params) {
    if (!params) return;

    const size_t bytes = (params->numberOfBitsOfData + 7) / 8;
    RakNet::BitStream bs(params->input, bytes, false);

    if (rpcId == 43 || rpcId == 44 || rpcId == 84 ||
        rpcId == 105 || rpcId == 134 || rpcId == 83) {
        return;
    }

    switch (rpcId) {
        case RPC_InitGame:
            std::printf("[+] InitGame — spawning\n");
            // read our player ID from InitGame
            {
                // InitGame has spawnInfo count then playerID (uint16)
                // exact offset is complex; just use 0 for now
            }
            do_spawn();
            break;

        case RPC_ScrSetSpawnInfo:
        case RPC_RequestClass: {
            std::printf("[+] RPC %u — parsing spawn info\n", rpcId);
            // RequestClass: [outcome:uint8][if outcome: PLAYER_SPAWN_INFO]
            if (rpcId == RPC_RequestClass) {
                unsigned char outcome = 0;
                if (bs.Read(outcome) && outcome) {
                    parse_spawn_info(bs);
                    g_spawned = true;
                }
            } else {
                parse_spawn_info(bs);
                g_spawned = true;
            }
            break;
        }

        case RPC_ScrSetPlayerPos: {
            float x = 0, y = 0, z = 0;
            if (bs.Read(x) && bs.Read(y) && bs.Read(z)) {
                g_pos[0] = x; g_pos[1] = y; g_pos[2] = z;
                std::printf("[+] SetPlayerPos (%.2f,%.2f,%.2f)\n", x, y, z);
            }
            break;
        }

        case RPC_ClientMessage: {
            unsigned int color = 0, len = 0;
            bs.Read(color);
            bs.Read(len);
            if (len > 0 && len < 256) {
                std::array<char, 256> buf{};
                bs.Read(buf.data(), len);
                std::printf("[CHAT] %.*s\n", (int)len, buf.data());
            }
            break;
        }

        case RPC_Chat: {
            unsigned int pid = 0; unsigned int len = 0;
            bs.Read(pid); bs.Read(len);
            if (len > 0 && len < 256) {
                std::array<char, 256> buf{};
                bs.Read(buf.data(), len);
                std::printf("[CHAT] P%u: %.*s\n", (unsigned)pid, (int)len, buf.data());
            }
            break;
        }

        case RPC_ScrDisplayGameText: {
            int type = 0, time = 0, len = 0;
            bs.Read(type); bs.Read(time); bs.Read(len);
            if (len > 0 && len < 512) {
                std::array<char, 512> buf{};
                bs.Read(buf.data(), len);
                std::printf("[GAMETEXT] %.*s\n", (int)len, buf.data());
            }
            break;
        }

        case RPC_ConnectionRejected: {
            unsigned char reason = 0;
            bs.Read(reason);
            std::printf("[!] ConnectionRejected reason=%u\n", reason);
            break;
        }

        default:
            std::printf("[RPC] id=%u\n", rpcId);
            break;
    }
}

void rpc_generic(RakNet::RPCParameters* params, void* extra) {
    if (!extra) return;
    on_rpc_common(static_cast<unsigned int>(*static_cast<int*>(extra)), params);
}

void register_rpcs() {
    for (int i = 0; i < 252; ++i) g_rpcIds[i] = i;
    for (int i = 0; i < 252; ++i) {
        g_peer->RegisterAsRemoteProcedureCall(
            static_cast<RakNet::RPCID>(i), rpc_generic, &g_rpcIds[i]);
    }
    std::printf("[*] Registered 252 RPCs\n");
}

// Connection
void on_connected(const RakNet::Packet* p) {
    g_serverId = p->playerId;
    if (p->length >= 5) {
        const unsigned char* tail = p->data + p->length - 4;
        g_challenge = static_cast<unsigned int>(tail[0])
                    | (static_cast<unsigned int>(tail[1]) << 8)
                    | (static_cast<unsigned int>(tail[2]) << 16)
                    | (static_cast<unsigned int>(tail[3]) << 24);
    }
    std::printf("[+] Connected. Challenge = 0x%08X\n", g_challenge);
    send_client_join(g_challenge);
}

enum class Event { Continue, Exit };

Event dispatch(const RakNet::Packet* p) {
    const unsigned char pid = p->data[0];
    switch (pid) {
        case RakNet::ID_CONNECTION_REQUEST_ACCEPTED:
            on_connected(p); return Event::Continue;
        case RakNet::ID_AUTH_KEY:
            handle_auth_key(p); return Event::Continue;
        case RakNet::ID_DISCONNECTION_NOTIFICATION:
            std::printf("[-] Server disconnected\n"); return Event::Exit;
        case RakNet::ID_CONNECTION_LOST:
            std::printf("[-] Connection lost\n"); return Event::Exit;
        case RakNet::ID_CONNECTION_ATTEMPT_FAILED:
            std::printf("[-] Connection failed\n"); return Event::Exit;
        case RakNet::ID_NO_FREE_INCOMING_CONNECTIONS:
            std::printf("[-] Server full\n"); return Event::Exit;
        case RakNet::ID_CONNECTION_BANNED:
            std::printf("[-] Banned\n"); return Event::Exit;
        case RakNet::ID_INVALID_PASSWORD:
            std::printf("[-] Invalid password\n"); return Event::Exit;
        default:
            if (pid == kAuthKeyId) { handle_auth_key(p); return Event::Continue; }
            // silently ignore sync packets from other players
            if (static_cast<unsigned>(pid) >= 0xCB && static_cast<unsigned>(pid) <= 0xD3)
                return Event::Continue;
            std::printf("[?] unknown id=0x%02X len=%u\n", pid, p->length);
            return Event::Continue;
    }
}

}  // namespace

int main() {
    g_peer = RakNet::RakNetworkFactory::GetRakPeerInterface();
    if (!g_peer->Initialize(1, 0, 30)) return 1;

    register_rpcs();

    if (!g_peer->Connect(kServerHost, kServerPort, nullptr, 0)) {
        std::fprintf(stderr, "Connect failed\n");
        return 1;
    }

    std::printf("[*] Connecting to %s:%u as '%s'...\n",
                kServerHost, kServerPort, kNickname);

    auto last_sync = std::chrono::steady_clock::now();
    auto last_ping = last_sync;

    for (;;) {
        RakNet::Packet* p = g_peer->Receive();
        if (p) {
            const Event ev = dispatch(p);
            g_peer->DeallocatePacket(p);
            if (ev == Event::Exit) break;
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        const auto now = std::chrono::steady_clock::now();

        // Position sync every 100ms
        if (now - last_sync >= std::chrono::milliseconds(100)) {
            send_player_sync();
            send_aim_sync();
            last_sync = now;
        }

        // Scores/pings update every 3s
        if (now - last_ping >= std::chrono::seconds(3)) {
            send_rpc(RPC_UpdateScoresPingsIPs);
            last_ping = now;
        }
    }

    g_peer->Disconnect(300);
    RakNet::RakNetworkFactory::DestroyRakPeerInterface(g_peer);
    return 0;
}