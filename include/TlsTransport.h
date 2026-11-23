#pragma once

#include <ITransport.h>

#include <memory>
#include <openssl/ssl.h>

class TlsSocket;

// TLS-транспорт, реализующий общий интерфейс ITransport поверх
// библиотеки criptolib (TlsSocket). Позволяет подставить TLS-соединение
// в FileSender / FileReceiver без изменения их кода.
class TlsTransport : public ITransport
{
    bool _is_server = false;
    std::unique_ptr<TlsSocket> _tls;

public:
    TlsTransport(SSL_CTX* ctx, int fd, bool is_server);

    TlsTransport(const TlsTransport&) = delete;
    TlsTransport& operator=(const TlsTransport&) = delete;

    TlsTransport(TlsTransport&&) = delete;
    TlsTransport& operator=(TlsTransport&&) = delete;

    bool handshake();

    ssize_t read(char* buff, size_t size) override;
    ssize_t write(const char* buff, size_t size) override;
    void close() override;

    ~TlsTransport() override;
};
