// crc32.hpp
#pragma once

#include <cstdint>
#include <cstddef>

class Crc32Table {
    static uint32_t table_[256];
    static bool     init_;
public:
    static void init() {
        if (init_) return;
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table_[i] = c;
        }
        init_ = true;
    }
    
    static uint32_t compute(uint32_t crc, const char* data, size_t n) {
        init();
        for (size_t i = 0; i < n; ++i)
            crc = table_[(crc ^ uint8_t(data[i])) & 0xFF] ^ (crc >> 8);
        return crc;
    }
};

// свободные функции для удобного вызова
inline uint32_t crc32(const char* data, size_t n) {
    return Crc32Table::compute(0xFFFFFFFFu, data, n) ^ 0xFFFFFFFFu;
}

inline uint32_t crc32_update(uint32_t state, const char* data, size_t n) {
    return Crc32Table::compute(state, data, n);
}

inline uint32_t crc32_begin() { return 0xFFFFFFFFu; }
inline uint32_t crc32_final(uint32_t state) { 
    return state ^ 0xFFFFFFFFu; 
}