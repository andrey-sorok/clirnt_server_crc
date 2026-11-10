#include "Client.h"

#include <sys/socket.h>
#include <netinet/in.h>  
#include <arpa/inet.h>
#include <iostream>

#include "TCPTransport.h"
#include "FileSender.h"

int app::runClient(const std::string &host, uint16_t port, const std::string &file, size_t chunk)
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    std::cout << "Client 1 " << port << std::endl;
    addr.sin_port = htons(port);
    std::cout << "Client 2 " << port << std::endl;
    ::inet_pton(AF_INET, host.data(), &addr.sin_addr);
    std::cout << "Client 3 " << port << std::endl;

    if(::connect(fd, (sockaddr*)&addr, sizeof(addr)) != 0){
        perror("connect");
        return 1;
    }

    std::cout << "Client run " << port << std::endl;

    TCPTransport tr(fd);
    FileSender fSender(tr, file, chunk);
    fSender.run();
    tr.close();

    return 0;
}