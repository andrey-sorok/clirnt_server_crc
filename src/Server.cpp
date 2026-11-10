#include <sys/socket.h>
#include <netinet/in.h>  
#include <arpa/inet.h>
#include <iostream>
#include <thread>

#include "Server.h"
#include "TCPTransport.h"
#include "FileReceiver.h"

int app::runServer(uint64_t port)
{
    int srvSock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    ::setsockopt(srvSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    std::cout << "Server listening on port " << port << std::endl;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if(::bind(srvSock, (sockaddr*)&addr, sizeof(addr)) != 0){
        perror("bind");
        return 1;
    }

    if(::listen(srvSock, 16) != 0){
        perror("listen");
        return 1;
    }

    std::cout << "[server] listening on port " << port << "\n";

    while(true)
    {
        sockaddr_in addrSrv{};
        socklen_t len = sizeof(addrSrv);

        int sfd = accept(srvSock, (sockaddr*)&addrSrv, &len);
        if(sfd < 0){
            if (errno == EINTR) 
                continue;
            perror("accept");
            continue;
        }
        std::thread([&, sfd]{
            TCPTransport tr(sfd);       
            FileReceiver fReceiver(tr, std::string("./"));
            fReceiver.run();
        }).detach();
    }

    ::close(srvSock);

    return 0;
}
