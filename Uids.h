#pragma once
#include <cstdint>
#include <cstring>

struct Uid4 {
    uint8_t b[4]{};

    bool operator==(const Uid4& o) const { return memcmp(b, o.b, 4) == 0; }
    bool operator!=(const Uid4& o) const { return !(*this == o); }
};

inline Uid4 uid4_from_bytes(const uint8_t *p)
{
    Uid4 u;
    u.b[0] = p[0]; u.b[1] = p[1]; u.b[2] = p[2]; u.b[3] = p[3];
    return u;
}