#include "crc32.h"

uint32_t Crc32Table::table_[256] = {};
bool     Crc32Table::init_       = false;