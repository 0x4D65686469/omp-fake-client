#include <raknet/RakPeerInterface.h>
#include <raknet/RakNetworkFactory.h>
#include <raknet/PacketEnumerations.h>
#include <raknet/NetworkTypes.h>
#include <raknet/BitStream.h>
#include <raknet/GetTime.h>

#include <cstdio>
#include <thread>
#include <chrono>
#include <atomic>

int main() {
    RakNet::RakPeerInterface* peer = RakNet::RakNetworkFactory::GetRakPeerInterface();

    if (!peer->Initialize(1, 0, 30)) {
        std::fprintf(stderr, "RakNet Initialize failed\n");
        RakNet::RakNetworkFactory::DestroyRakPeerInterface(peer);
        return 1;
    }

    const char* host = "127.0.0.1";
    const unsigned short port = 7777;

    if (!peer->Connect(host, port, nullptr, 0)) {
        std::fprintf(stderr, "Connect() call failed\n");
        peer->Disconnect(300);
        RakNet::RakNetworkFactory::DestroyRakPeerInterface(peer);
        return 1;
    }

    std::printf("Connecting to %s:%u ...\n", host, port);

    std::atomic<bool> running{true};
    while (running) {
        RakNet::Packet* p = peer->Receive();
        if (!p) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        switch (p->data[0]) {
            case RakNet::ID_CONNECTION_REQUEST_ACCEPTED:
                std::printf("Connected! Remote=%s:%u\n",
                            p->playerId.ToString(),
                            p->playerId.port);
                break;
            case RakNet::ID_CONNECTION_ATTEMPT_FAILED:
                std::printf("Connection attempt failed\n");
                running = false;
                break;
            case RakNet::ID_DISCONNECTION_NOTIFICATION:
                std::printf("Server disconnected us\n");
                running = false;
                break;
            case RakNet::ID_CONNECTION_LOST:
                std::printf("Connection lost\n");
                running = false;
                break;
            case RakNet::ID_NO_FREE_INCOMING_CONNECTIONS:
                std::printf("Server full\n");
                running = false;
                break;
            default:
                std::printf("Packet id=0x%X len=%u\n",
                            (unsigned)p->data[0], (unsigned)p->length);
                break;
        }
        peer->DeallocatePacket(p);
    }

    peer->Disconnect(300);
    RakNet::RakNetworkFactory::DestroyRakPeerInterface(peer);
    return 0;
}