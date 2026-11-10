#include "protocol.h"

inline void writeU16(char* p, size_t& pos, uint16_t v) {
    p[pos++] = char((v >> 8) & 0xFF);
    p[pos++] = char( v       & 0xFF);
}
inline void writeU32(char* p, size_t& pos, uint32_t v) {
    p[pos++] = char((v >> 24) & 0xFF);
    p[pos++] = char((v >> 16) & 0xFF);
    p[pos++] = char((v >>  8) & 0xFF);
    p[pos++] = char( v        & 0xFF);
}
inline void writeU64(char* p, size_t& pos, uint64_t v) {
    for (int i = 7; i >= 0; --i) p[pos++] = char((v >> (i * 8)) & 0xFF);
}

inline uint16_t readU16(const char* p, size_t& pos) {
    uint16_t v = (uint8_t(p[pos]) << 8) | uint8_t(p[pos + 1]);
    pos += 2;
    return v;
}
inline uint32_t readU32(const char* p, size_t& pos) {
    uint32_t v = (uint32_t(uint8_t(p[pos]))     << 24)
               | (uint32_t(uint8_t(p[pos + 1])) << 16)
               | (uint32_t(uint8_t(p[pos + 2])) <<  8)
               |  uint32_t(uint8_t(p[pos + 3]));
    pos += 4;
    return v;
}
inline uint64_t readU64(const char* p, size_t& pos) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | uint8_t(p[pos + i]);
    pos += 8;
    return v;
}