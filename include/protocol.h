
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>

// magic — 4 байта 'F','T','L','1' (File Transfer Link v1)
static constexpr uint32_t PROTO_MAGIC = 0x46544C31u;

// типы сообщений
enum MsgType : uint8_t {
    MSG_FILE_BEGIN = 0x01,   // payload: nameLen(2) + name + totalSize(8)
    MSG_CHUNK      = 0x02,   // payload: seq(4) + crc32(4) + data
    MSG_FILE_END   = 0x03,   // payload: fileCrc(4) [опционально]
    MSG_ACK        = 0x10,   // payload: seq(4)
    MSG_NACK       = 0x11,   // payload: seq(4)
    MSG_DONE       = 0x20,   // payload: пусто или 4 байта
    MSG_ERROR      = 0x21    // payload: текст ошибки
};

// Заголовок сообщения. ВАЖНО: должен быть packed,
// иначе компилятор вставит padding и sizeof != 9.
#pragma pack(push, 1)
struct MsgHeader {
    uint32_t magic;    // PROTO_MAGIC
    uint8_t  type;     // MsgType
    uint32_t length;   // длина payload в байтах (big-endian в wire)
};
#pragma pack(pop)

static_assert(sizeof(MsgHeader) == 9, "MsgHeader must be 9 bytes");