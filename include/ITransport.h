#pragma once

#include <cstddef>
#include <sys/types.h>
#include <unistd.h>

class ITransport
{
public:
    virtual ssize_t read(char* buff, size_t size = 1024) = 0;
    virtual ssize_t write(const char* buff, size_t size) = 0;
    virtual void close() = 0;
    virtual ~ITransport() = default;
};

namespace transport_io {

inline ssize_t readExact(ITransport& tr, void* buf, size_t n)
{
    char* p = static_cast<char*>(buf);
    size_t got = 0;
    while (got < n) {
        ssize_t r = tr.read(p + got, n - got);
        if (r <= 0) return (r == 0) ? static_cast<ssize_t>(got) : -1;
        got += static_cast<size_t>(r);
    }
    return static_cast<ssize_t>(got);
}

// Записать ровно n байт.
inline bool writeAll(ITransport& tr, const char* buf, size_t n)
{
    size_t sent = 0;
    while (sent < n) {
        ssize_t w = tr.write(buf + sent, n - sent);
        if (w <= 0) return false;
        sent += static_cast<size_t>(w);
    }
    return true;
};

}