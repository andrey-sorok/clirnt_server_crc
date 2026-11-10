#include "FileSender.h"
#include "ITransport.h"
#include "protocol.cpp"
#include "crc32.h"

#include <iostream>
#include <fstream>
#include <vector>

#include <string>
#include <ctime>
#include <atomic>
#include <cstdio>

bool FileSender::sendFileBegin(const std::string &name, uint64_t size)
{
    //nameLen(2) + name + totalSize(8)   
    uint32_t payloadLen = static_cast<uint32_t>(2 + name.size() + 8);
    std::vector<char> pl(payloadLen);
    size_t pos = 0;

    writeU16(pl.data(), pos, static_cast<uint16_t>(name.size()));
    std::memcpy(pl.data() + pos, name.data(), name.size());

    pos += name.size();
    writeU64(pl.data(), pos, size);

    char hdr[sizeof(MsgHeader)];

    size_t hpos = 0;
    writeU32(hdr, hpos, PROTO_MAGIC);
    hdr[hpos++] = static_cast<char>(MSG_FILE_BEGIN);
    writeU32(hdr, hpos, payloadLen);

    if(!transport_io::writeAll(Transport, hdr, sizeof(hdr)) || !transport_io::writeAll(Transport, pl.data(), pl.size()))
        return false;

    return true;
}

bool FileSender::sendFileChunkWithRetry(const uint32_t  seq, const uint32_t Crc, const char* buf, size_t size)
{
    //seq(4) + crc32(4) + data
    uint64_t payloadLen = static_cast<uint64_t>(sizeof(seq) + sizeof(Crc) + size);
    std::vector<char> pl(payloadLen);
    size_t pos = 0;

    writeU32(pl.data(), pos, seq);
    writeU32(pl.data(), pos, Crc);
    std::memcpy(pl.data() + pos, buf, size);

    char hdr[sizeof(MsgHeader)];
    size_t hpos = 0;
    writeU32(hdr, hpos, PROTO_MAGIC);
    hdr[hpos++] = static_cast<char>(MSG_CHUNK);
    writeU32(hdr, hpos, payloadLen);
   
    if(!transport_io::writeAll(Transport, hdr, sizeof(hdr)) || !transport_io::writeAll(Transport, pl.data(), pl.size()))
        return false;

    return true;
}

bool FileSender::sendFileMain(const  uint64_t totalSize, std::ifstream& in, uint32_t& fileCrc)
{
    uint64_t seq = 0;
    uint64_t sent = 0;

    std::vector<char> buf(chunkSize);

    size_t repeat = 0;
    while(sent < totalSize){
        if(repeat >= 3){
            std::cerr << "[send] sent three times without success\n";
            return false;
        }

        size_t toRead = static_cast<size_t>(std::min<uint64_t>(chunkSize, totalSize - sent));

        in.read(buf.data(), toRead);
        if(in.gcount() != static_cast<std::streamsize>(toRead)){
            std::cerr << "[send] read failed\n";
            return false; // ← не продолжать
        }

        uint32_t chunkCrc = crc32(buf.data(), toRead);
        fileCrc = crc32_update(fileCrc, buf.data(), toRead);

        // слушаем подтверждение
        while (repeat <= 3)
        {
            sendFileChunkWithRetry(seq, chunkCrc, buf.data(), toRead);

            char hbuf[13];
            if (transport_io::readExact(Transport,&hbuf, sizeof(hbuf)) != (ssize_t)sizeof(hbuf))
                break;
    
            size_t hpos = 0;
            uint32_t magic = readU32(hbuf, hpos); 
            uint8_t type = static_cast<uint8_t>(hbuf[hpos++]);
            uint32_t length = readU32(hbuf, hpos);
            MsgHeader hdr{magic, type, length};

           if(hdr.type == MSG_ACK){
                seq++;
                sent += toRead;
                repeat = 0;
                break;
           } 
           else {
                repeat++; // повторяем 3 раза
           }
        }
    }

    return true;
}

bool FileSender::sendFileEnd(const uint32_t Crc)
{
    //MSG_FILE_END   = 0x03,   // payload: fileCrc(4) [опционально]
    uint64_t payloadLen = static_cast<uint64_t>(sizeof(Crc));
    std::vector<char> pl(payloadLen);
    size_t pos = 0;

    writeU32(pl.data(), pos, Crc);
    char hdr[sizeof(MsgHeader)];
    size_t hpos = 0;
    writeU32(hdr, hpos, PROTO_MAGIC);
    hdr[hpos++] = static_cast<char>(MSG_FILE_END);
    writeU32(hdr, hpos, payloadLen);
    if(!transport_io::writeAll(Transport, hdr, sizeof(hdr)) || !transport_io::writeAll(Transport, pl.data(), pl.size()))
        return false;

    return true;
}

bool FileSender::checkTransfer(uint32_t fileCrc)
{
    char hbuf[9];
    if (transport_io::readExact(Transport, &hbuf, sizeof(hbuf)) != (ssize_t)sizeof(hbuf)){
        std::cerr << "[send] bad read\n";
        return false;
    }

    size_t hpos = 0;
    uint32_t magic = readU32(hbuf, hpos); 
    uint8_t type = static_cast<uint8_t>(hbuf[hpos++]);
    uint32_t length = readU32(hbuf, hpos);
    MsgHeader hdr{magic, type, length};

    if(hdr.length == 4){
        char pl[4];
        if (transport_io::readExact(Transport, pl, 4) != 4) 
            return false;

        size_t ppos = 0;
        uint32_t receivedCrc = readU32(pl, ppos);

        if (receivedCrc != fileCrc) {
            std::cerr << "[send] CRC mismatch \n";
            return false;
        }
        std::cout << "[send] transfer OK, CRC 0x"
                << std::hex << receivedCrc << std::dec << "\n";
        return true;
    }

    return false;
}

FileSender::FileSender(ITransport &tr, const std::string &path, size_t chunk)
    : Transport(tr), inFile(std::move(path)), chunkSize(chunk)
{}

void  FileSender::run()
{
    std::ifstream in(inFile, std::ios::binary | std::ios::ate);

    if (!in.is_open()) {
        std::cerr << "[send] cannot open '" << inFile << "'\n";
        return;
    }
    uint64_t totalSize = static_cast<uint64_t>(in.tellg());
    in.seekg(0, std::ios::beg);
    std::string name = inFile.substr(inFile.find_first_of('/') + 1, inFile.length());
   

    if (!sendFileBegin(name, totalSize)){
        std::cerr << "[send] cannot open '" << inFile << "'\n";
        return; 
    }

    uint32_t fileCrc = crc32_begin();

    if (!sendFileMain(totalSize, in, fileCrc)){
        std::cerr << "[send] cannot sendFileMain '" << inFile << "'\n";
        return; 
    }

    if (!sendFileEnd(fileCrc)){
        std::cerr << "[send] cannot sendFileEnd '" << inFile << "'\n";
        return; 
    }

    fileCrc = crc32_final(fileCrc);

    if (!checkTransfer(fileCrc)){
        std::cerr << "[send] cannot checkTransfer '" << inFile << "'\n";
        return; 
    }
}