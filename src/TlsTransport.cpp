#include "TlsTransport.h"

#include <TlsSocket.h>
#include <TlsError.h>

#include <iostream>

TlsTransport::TlsTransport(SSL_CTX* ctx, int fd, bool is_server)
    : _is_server(is_server)
    , _tls(std::make_unique<TlsSocket>(ctx, fd))
{}

bool TlsTransport::handshake()
{
    if (!_tls) {
        std::cerr << "[tls] no underlying TLS socket\n";
        return false;
    }
    return _tls->handshake(_is_server);
}

ssize_t TlsTransport::read(char* buff, size_t size)
{
    if (!_tls) return -1;
    return _tls->read(buff, size);
}

ssize_t TlsTransport::write(const char* buff, size_t size)
{
    if (!_tls) return -1;
    return _tls->write(buff, size);
}

void TlsTransport::close()
{
    _tls.reset();
}

TlsTransport::~TlsTransport() = default;
