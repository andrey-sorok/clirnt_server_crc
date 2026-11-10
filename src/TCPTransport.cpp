#include "TCPTransport.h"

#include <sys/socket.h>
#include <errno.h>
#include <iostream>
#include <cstring>   // std::strerror
#include <cerrno> 

TCPTransport::TCPTransport(int fd) : _fd(fd)
{}

ssize_t TCPTransport::read(char *buff, size_t size)
{
    size_t total = 0;
    while(total < size)
    {
        ssize_t r = ::recv(_fd, buff + total, size - total, 0);
        if(r < 0)
        {
            std::cerr << "[tcp] recv failed: errno=" << errno
              << " (" << std::strerror(errno) << ")\n";
        }
        if(r > 0)
        {
            total += static_cast<size_t>(r);
            continue;
        }

        if(r == 0)
            return total > 0 ? static_cast<ssize_t>(total) : -1;

        if(errno == EINTR)
            continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) 
        {
            return total > 0 ? static_cast<ssize_t>(total) : -1;
        }
        return total > 0 ? static_cast<ssize_t>(total) : -1;

    }
    return static_cast<ssize_t>(total);
}

ssize_t TCPTransport::write(const char *buff, size_t size)
{
    size_t total = 0;
    while (total < size)
    {
        ssize_t wr = ::send(_fd, buff + total, size - total, 0);
        if(wr > 0)
        {
            total += static_cast<ssize_t>(wr);
            continue;
        }
        if (wr < 0) 
        {
            if (errno == EINTR) 
                continue;
            return total > 0 ? static_cast<ssize_t>(total) : -1;
        }
    }
    return static_cast<ssize_t>(total);
}

void TCPTransport::close()
{
    ::close(_fd);
    _fd = -1;
}

TCPTransport::~TCPTransport()
{
    close();
}
