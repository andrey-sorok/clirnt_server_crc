// client_server_app.cpp : Defines the entry point for the application.
//

// #include "ClientServerApp.h"
// #include "FileSender.h"
// #include "FileReceiver.h"
// #include "TCPTransport.h"

#include "Server.h"
#include "Client.h"

#include <sys/socket.h>
#include <thread>
#include <iostream>

using namespace std;

int main(int argc, char *argv[])
{
	if(sizeof(*argv) == 5){
		int ss =  std::stoi(argv[5]);
        printf("%d\n", ss);
	}
	if (argc < 2) {
        cerr << "Usage:\n"
                  << "  " << argv[0] << " -s [port]\n"
                  << "  " << argv[0] << " -c <host> <port> <file>\n";
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "-s") {
        uint16_t port = (argc >= 3) ? std::stoi(argv[2]) : 9000;
        return app::runServer(port);
    }
    if (mode == "-c") {
        if (argc < 5) { 
			std::cerr << "not enough args\n"; 
			return 1; 
		}
		if (argc == 5) {
            return app::runClient(argv[2], std::stoi(argv[3]), argv[4]);
		}
		else if(argc == 6) {
			return app::runClient(argv[2], std::stoi(argv[3]), argv[4], std::stoi(argv[5]));
		}
    }

    std::cerr << "unknown mode: " << mode << "\n";
    return 1;
}
