#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <cerrno>
#include <iostream>
#include <thread>

#include "Server.h"
#include "TlsTransport.h"
#include "TCPTransport.h"
#include "FileReceiver.h"

#include <PKIManager.h>
#include <TlsContextBuilder.h>

namespace {

constexpr const char* kCaPath      = "pki/ca/ca.crt";
constexpr const char* kCrlPath     = "pki/ca/ca.crl";
constexpr const char* kServerCert  = "pki/server/server.crt";
constexpr const char* kServerKey   = "pki/server/server.key";

} // namespace

int app::runServer(uint64_t port, bool is_ssl)
{
    int srvSock = ::socket(AF_INET, SOCK_STREAM, 0);
    if (srvSock < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    ::setsockopt(srvSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (::bind(srvSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        perror("bind");
        ::close(srvSock);
        return 1;
    }

    if (::listen(srvSock, 16) != 0) {
        perror("listen");
        ::close(srvSock);
        return 1;
    }

    SSLCTXPtr ctx;
    if(is_ssl){
        // Доверенный CA + CRL для проверки сертификата клиента.
        PKIManager pki;
        if (!pki.load_ca(kCaPath)) {
            std::cerr << "[server] failed to load CA: " << kCaPath << '\n';
            ::close(srvSock);
            return 1;
        }
        if (!pki.load_crl(kCrlPath)) {
            std::cerr << "[server] WARN: failed to load CRL (revocation check disabled)\n";
        }

        // Собственный сертификат и ключ сервера.
        if (!pki.load_cert(kServerCert) || !pki.load_key(kServerKey)) {
            std::cerr << "[server] failed to load server certificate/key\n";
            ::close(srvSock);
            return 1;
        }
        if (!pki.validate_pair()) {
            std::cerr << "[server] server certificate/key mismatch\n";
            ::close(srvSock);
            return 1;
        }

        // require_mtls=true: требуем и проверяем сертификат клиента.
        ctx = TlsContextBuilder::build_context(pki, /*is_server=*/true, /*require_mtls=*/true);
        if (!ctx) {
            std::cerr << "[server] failed to build TLS context\n";
            ::close(srvSock);
            return 1;
        }

        std::cout << "[server] listening on port " << port << " (mTLS)\n";
    } else
        std::cout << "[server] listening on port " << port << "\n";

    while (true) {
        sockaddr_in addrSrv{};
        socklen_t len = sizeof(addrSrv);

        int sfd = ::accept(srvSock, reinterpret_cast<sockaddr*>(&addrSrv), &len);
        if (sfd < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        if(is_ssl){
            std::thread([sfd, rawCtx = ctx.get()] {
                TlsTransport tr(rawCtx, sfd, /*is_server=*/true);
                if (!tr.handshake()) {
                    std::cerr << "[server] TLS handshake / client certificate verification failed\n";
                    return;
                }

                std::cout << "[server] TLS handshake OK, client certificate verified\n";

                FileReceiver fReceiver(tr, std::string("./"));
                fReceiver.run();
            }).detach();
        } else{
            std::thread([&, sfd]{
                TCPTransport tr(sfd);       
                FileReceiver fReceiver(tr, std::string("./"));
                fReceiver.run();
            }).detach();
        }
    }

    ::close(srvSock);

    return 0;
}
