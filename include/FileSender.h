#pragma once

#include <string>
#include <cstdint>

#include "protocol.h"

class ITransport;

class FileSender
{
    ITransport &Transport;
    std::string inFile;
    size_t chunkSize = 1024; //64 * 1024;

    bool sendFileBegin(const std::string &name, uint64_t size);
    bool sendFileChunkWithRetry(const uint32_t  seq, const uint32_t Crc, const char* buf, size_t size);
    bool sendFileMain(const  uint64_t totalSize, std::ifstream& in, uint32_t& fileCrc);
    bool sendFileEnd(const uint32_t Crc);
    bool checkTransfer(uint32_t fileCrc);


    FileSender(const FileSender& other) = delete;
    FileSender(FileSender&& other) = delete;
    
    FileSender& operator=(const FileSender& other) = delete;
    FileSender& operator=(FileSender&& other) = delete;

public:
    FileSender(ITransport &tr, const std::string& path, size_t chunk = 1024);
    void run();
    
};