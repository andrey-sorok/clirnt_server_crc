#include "Client.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <iostream>

#include "TlsTransport.h"
#include "TCPTransport.h"
#include "FileSender.h"

#include <PKIManager.h>
#include <TlsContextBuilder.h>
#include <CertificateVerifier.h>

namespace {

constexpr const char* kCaPath      = "pki/ca/ca.crt";
constexpr const char* kCrlPath     = "pki/ca/ca.crl";
constexpr const char* kClientCert  = "pki/client/client.crt";
constexpr const char* kClientKey   = "pki/client/client.key";

} // namespace

int app::runClient(const std::string &host, uint16_t port, const std::string &file, size_t chunk, bool is_ssl)
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        std::cerr << "[client] invalid host: " << host << '\n';
        ::close(fd);
        return 1;
    }

    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        perror("connect");
        ::close(fd);
        return 1;
    }

    SSLCTXPtr ctx;
    if(is_ssl){
        // Доверенный CA и CRL для проверки сертификата сервера.
        PKIManager pki;
        if (!pki.load_ca(kCaPath)) {
            std::cerr << "[client] failed to load CA: " << kCaPath << '\n';
            ::close(fd);
            return 1;
        }
        if (!pki.load_crl(kCrlPath)) {
            std::cerr << "[client] WARN: failed to load CRL (revocation check disabled)\n";
        }

        // Клиентский сертификат и ключ для взаимной аутентификации (mTLS).
        if (!pki.load_cert(kClientCert) || !pki.load_key(kClientKey)) {
            std::cerr << "[client] failed to load client certificate/key\n";
            ::close(fd);
            return 1;
        }
        if (!pki.validate_pair()) {
            std::cerr << "[client] client certificate/key mismatch\n";
            ::close(fd);
            return 1;
        }

        ctx = TlsContextBuilder::build_context(pki, /*is_server=*/false);
        if (!ctx) {
            std::cerr << "[client] failed to build TLS context\n";
            ::close(fd);
            return 1;
        }

        // Проверяем, что сертификат сервера выдан на имя/IP, к которому подключаемся.
        CertificateVerifier::set_expected_hostname(host);


        TlsTransport tr(ctx.get(), fd, /*is_server=*/false);
        if (!tr.handshake()) {
            std::cerr << "[client] TLS handshake / certificate verification failed\n";
            return 1; // TlsTransport (и лежащий в нём TlsSocket) закроет fd
        }

        std::cout << "[client] TLS handshake OK, server certificate verified\n";
    
        FileSender fSender(tr, file, chunk);
        fSender.run();
        tr.close();
    }else{
        std::cout << "[client] listening on port " << port << "\n";
        TCPTransport tr(fd);
        FileSender fSender(tr, file, chunk);
        fSender.run();
        tr.close();
    }

    return 0;
}
