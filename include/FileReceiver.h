#pragma once
#include "protocol.h"

#include <string>
#include <cstdint>

class ITransport;
struct MsgHeader;

class FileReceiver
{
    ITransport& Transport;
    std::string outDir;

    std::string makeOutName();

    void sendAck(const uint32_t seq)  { sendSimple(MSG_ACK,  seq); }
    void sendNack(const uint32_t seq) { sendSimple(MSG_NACK, seq); }
    void sendDone(const uint32_t crc) { sendSimple(MSG_DONE, crc); }

    void sendSimple(uint8_t type, uint32_t val);
    void sendError(const std::string& msg);

    MsgHeader getHeader(const char *hbuf);

    bool fileBeginProcc(const uint32_t length, std::string&  finalPath, std::string&  partPath,  std::ofstream& outF, bool& opened, uint32_t& fileCrc);
    bool fileCnunkProcc(const uint32_t length, std::ofstream& outF, uint32_t& fileCrc);
    bool fileEndProcc(const uint32_t length, std::string  finalPath, std::string&  partPath, std::ofstream& outF, bool& opened, uint32_t& fileCrc);

public:
    explicit FileReceiver(ITransport& t, const std::string& path);
    
    FileReceiver(const FileReceiver& other) = delete;
    FileReceiver(FileReceiver&& other) = delete;
    
    FileReceiver& operator=(const FileReceiver& other) = delete;
    FileReceiver& operator=(FileReceiver&& other) = delete;

    void run();
};