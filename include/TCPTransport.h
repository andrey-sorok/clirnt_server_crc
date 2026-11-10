#pragma once

#include <ITransport.h>

class TCPTransport : public ITransport
{
    int _fd;
public:
    TCPTransport(int fd);
    
    TCPTransport(const TCPTransport& other)            = delete;
    TCPTransport& operator=(const TCPTransport& other) = delete;

    TCPTransport(TCPTransport&& other)            = delete;
    TCPTransport& operator=( TCPTransport&& other) = delete;

    ssize_t read(char* buff, size_t size) override;
    ssize_t write(const char* buff, size_t size) override;
    void close() override;

    ~TCPTransport() override;
};