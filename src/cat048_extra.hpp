#pragma once
#include <cstdint>
#include <cstddef>

struct CartPos { double x_nm; double y_nm; };
struct Velocity { double speed_kt; double heading_deg; };

// I048/250 Mode S MB data: 1 byte REP + 8 bytes per repetition
inline size_t lenI250(const uint8_t* p) { return 1 + 8 * static_cast<size_t>(p[0]); }

// I048/161 Track number: 2 bytes, lower 12 bits
inline uint16_t decodeI161(const uint8_t* p) {
    return static_cast<uint16_t>(((p[0] & 0x0F) << 8) | p[1]);
}

// I048/042 Cartesian position: 2 x signed 16-bit, LSB = 1/128 NM
inline CartPos decodeI042(const uint8_t* p) {
    int16_t x = static_cast<int16_t>((p[0] << 8) | p[1]);
    int16_t y = static_cast<int16_t>((p[2] << 8) | p[3]);
    return { x / 128.0, y / 128.0 };
}

// I048/200 Velocity: 2 bytes ground speed (LSB 2^-14 NM/s) + 2 bytes heading (LSB 360/2^16 deg)
inline Velocity decodeI200(const uint8_t* p) {
    uint16_t gs  = static_cast<uint16_t>((p[0] << 8) | p[1]);
    uint16_t hdg = static_cast<uint16_t>((p[2] << 8) | p[3]);
    return { gs * (1.0 / 16384.0) * 3600.0, hdg * 360.0 / 65536.0 };
}