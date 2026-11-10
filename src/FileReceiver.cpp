#include "FileReceiver.h"
#include "ITransport.h"
#include "protocol.h"
#include "protocol.cpp"
#include "crc32.h"
//#include "crc32.cpp"

#include <iostream>
#include <fstream>
#include <vector>

#include <string>
#include <ctime>
#include <atomic>
#include <cstdio>

const size_t msgHeaderSize = 9;

FileReceiver::FileReceiver(ITransport &t, const std::string &path) 
: Transport(t), outDir(std::move(path))
{}

void FileReceiver::run()
{
        std::ofstream outF;
        std::string   partPath;
        std::string   finalPath;
        uint32_t      fileCrc = 0;
        bool          opened  = false;

        while (true) {
            // читаем заголовок сообщения (magic + type + length) ---
            char hbuf[msgHeaderSize];
            if(transport_io::readExact(Transport, hbuf, sizeof(hbuf)) != (ssize_t)sizeof(hbuf))
                break;


            MsgHeader hdr = getHeader(hbuf);
            if (hdr.magic != PROTO_MAGIC) {
                std::cerr << "[recv] bad magic\n";
                break;
            }
            // 1. MSG_FILE_BEGIN: узнаём имя и размер ---
            if (hdr.type == MSG_FILE_BEGIN) {
                if(!fileBeginProcc(hdr.length, finalPath, partPath, outF, opened,  fileCrc)){
                    std::cerr << "[recv] bad fileBeginProcc\n";
                    break;
                }

                continue;
            }

            // 4. MSG_CHUNK: проверка CRC, запись, ACK/NACK ---
            if (hdr.type == MSG_CHUNK) {
                if (!opened) { 
                    std::cerr << "[recv] chunk before begin\n"; 
                    return; 
                }

                if(!fileCnunkProcc(hdr.length, outF, fileCrc)){
                    std::cerr << "[recv] bad fileCnunkProcc\n";
                    return; 
                }

                continue;
            }

            // 5. MSG_FILE_END: закрываем и переименовываем ---
            if (hdr.type == MSG_FILE_END) {
                if (!opened) 
                    return;

                if(!fileEndProcc(hdr.length, finalPath, partPath, outF, opened,  fileCrc)){
                    std::cerr << "[recv] bad fileCnunkProcc\n";
                    return; 
                }
                
                continue;
            }

            std::vector<char> skip(hdr.length);
            if(hdr.length && transport_io::readExact(Transport, skip.data(), skip.size()) != (ssize_t)skip.size())
                break;
            std::cerr << "[recv] unknown msg type " << (int)hdr.type << "\n";
        }

        // обрыв соединения: чистим
        if (opened) {
            outF.close();
            std::cerr << "[recv] aborted, partial kept: " << partPath << "\n";
        }
}

std::string FileReceiver::makeOutName() 
{
    char ts[32];
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::strftime(ts, sizeof(ts), "%Y-%m-%d_%H-%M-%S", &tm);
    static std::atomic<uint32_t> n{0};
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s_%08x.hex", ts, n.fetch_add(1));
    return outDir + "/" + buf;
}

void FileReceiver::sendSimple(uint8_t type, uint32_t val)
{
    char hdr[9];
    size_t hpos = 0;
    writeU32(hdr, hpos, PROTO_MAGIC);
    hdr[hpos++] = static_cast<char>(type);
    writeU32(hdr, hpos, 4);

    char pl[4];
    size_t ppos = 0;
    writeU32(pl, ppos, val);

    Transport.write(hdr, 9);
    Transport.write(pl, 4);
}

void FileReceiver::sendError(const std::string& msg)
{
    MsgHeader h{ PROTO_MAGIC, MSG_ERROR, (uint32_t)msg.size() };
    Transport.write(reinterpret_cast<const char*>(&h), sizeof(h));
    Transport.write(msg.data(), msg.size());
}

MsgHeader FileReceiver::getHeader(const char *hbuf)
{
    size_t hpos = 0;
    uint32_t magic = readU32(hbuf, hpos); 
    uint8_t type = static_cast<uint8_t>(hbuf[hpos++]);
    uint32_t length = readU32(hbuf, hpos);
            
    MsgHeader hdr{magic, type, length};

    return hdr;
}

bool FileReceiver::fileBeginProcc(const uint32_t length, std::string&  finalPath, std::string&  partPath, std::ofstream& outF, bool& opened, uint32_t& fileCrc)
{
    std::vector<char> pl(length);

    if(transport_io::readExact(Transport, pl.data(), pl.size()) != (ssize_t)pl.size())
        return false;

    size_t pos = 0;
    uint16_t nameLen   = readU16(pl.data(), pos);
    std::string name(pl.data() + pos, nameLen); 
    pos += nameLen;
    uint64_t totalSize = readU64(pl.data(), pos);

    // --- 2. Формируем итоговое имя ---
    finalPath = makeOutName();
    partPath  = finalPath + ".part";

    // --- 3. Открываем .part ---
    outF.open(partPath, std::ios::binary | std::ios::trunc);
    if (!outF.is_open()) {
            std::cerr << "[recv] cannot open " << partPath << "\n";
            sendError("open failed");
        return false;
    }
    
    opened  = true;
    fileCrc = crc32_begin();//0;

    // --- 7. Лог начала передачи ---
    std::cout << "[recv] START '" << name << "' size=" << totalSize << " -> " << finalPath << "\n";

    return true;
}

bool FileReceiver::fileCnunkProcc(const uint32_t length, std::ofstream& outF, uint32_t& fileCrc)
{
    std::vector<char> pl(length);

    if(transport_io::readExact(Transport, pl.data(), pl.size()) != (ssize_t)pl.size()){
        std::cerr << "[recv] bad readExact\n";
        return false;
    }

    size_t pos = 0;
    uint32_t seq      = readU32(pl.data(), pos);
    uint32_t chunkCrc = readU32(pl.data(), pos);
    const char* data  = pl.data() + pos;
    size_t dataLen    = pl.size() - pos;

    // if(test_nack == 1){
    //     test_nack++;
    //     sendNack(seq);
    //     return true;
     // }
                
    if (crc32(data, dataLen) != chunkCrc) {
        std::cerr << "[recv] chunk " << seq << " CRC fail\n";
        sendNack(seq);
        return true;
    }

    outF.write(data, dataLen);
    if (!outF) { 
        std::cerr << "[recv] write failed\n"; 
        return false; 
    }

    fileCrc = crc32_update(fileCrc, data, dataLen);
    sendAck(seq);

    return true; 
}

bool FileReceiver::fileEndProcc(const uint32_t length, std::string  finalPath, std::string&  partPath, std::ofstream& outF, bool& opened, uint32_t& fileCrc)
{
    // payload (опционально): общий crc32 файла
    uint32_t expected = 0;
    if (length == 4) {
        char b[4];
        //if (readExact(b, 4) != 4) 
        if(transport_io::readExact(Transport, b, 4) != 4) 
            return false;
        size_t pos = 0;
        expected = readU32(b, pos);
    }

    if (length == 4 && expected != fileCrc) {
        std::cerr << "[recv] file CRC mismatch\n";
        sendError("file crc mismatch");
        return false;
    }

    outF.close();
    if (std::rename(partPath.c_str(), finalPath.c_str()) != 0) {
        std::cerr << "[recv] rename failed: " << std::strerror(errno) << "\n";
        return false;
    }

    // --- 6. MSG_DONE ---
    fileCrc = crc32_final(fileCrc);
    sendDone(fileCrc);

    // --- 7. Лог завершения ---
    std::cout << "[recv] END   saved " << finalPath << " crc=0x" << std::hex << fileCrc << std::dec << "\n";

    opened = false;

    return true;
}