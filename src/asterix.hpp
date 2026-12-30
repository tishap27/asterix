#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Block {
    uint8_t cat = 0;
    uint16_t len = 0;
    std::vector<int> frns;
    bool complete = true;   // decode == true, if cant decode yet== false
    bool has010 = false;
    uint8_t sac = 0, sic = 0;
    bool has140 = false;
    double tod = 0;          // seconds since midnight UTC
    bool has020 = false;
    uint8_t typ = 0;         // detection type (0 = no detection ... 7 = Mode S )
    bool has040 = false;
    double rho_nm = 0;       // range nm
    double theta_deg = 0;    // azimuth in degrees
     bool has070 = false;
    uint16_t mode3a = 0;     // shown in octal
    bool has090 = false;
    double fl = 0;           // flight level, 1 FL = 100 ft

    bool has220 = false;
    uint32_t icao = 0;       // 24 bit aircraft address
    bool has240 = false;
    std::string callsign;

    bool has161 = false;  uint16_t trk = 0;
    bool has042 = false;  double x_nm = 0, y_nm = 0;
    bool has200 = false;  double gs_kt = 0, hdg_deg = 0;
};

std::vector<uint8_t> parse_hex(const std::string& s);
bool decode_block(const std::vector<uint8_t>& b, Block& out);

std::vector<Block> decode_stream(const std::vector<uint8_t>& data, size_t* bad = nullptr);