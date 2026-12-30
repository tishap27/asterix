#include "asterix.hpp"
#include <sstream>
#include "cat048_extra.hpp"
std::vector<uint8_t> parse_hex(const std::string& s) {
    std::vector<uint8_t> out; std::istringstream in(s); std::string t;
    while (in >> t) out.push_back(static_cast<uint8_t>(std::stoul(t, nullptr, 16)));
    return out;
}

static char ia5(int v) {
    if (v >= 1 && v <= 26) return static_cast<char>('A' + v - 1);
    if (v >= 48 && v <= 57) return static_cast<char>('0' + (v - 48));
    return ' ';
}

bool decode_block(const std::vector<uint8_t>& b, Block& out) {
    out = Block{};
    if (b.size() < 4) return false;
    out.cat = b[0];
    out.len = (b[1] << 8) | b[2];
    if (out.len != b.size()) return false;

    // FSPEC: which fields are present
    size_t i = 3; int base = 0; bool fx = true;
    while (fx) {
        if (i >= b.size()) return false;
        uint8_t o = b[i++];
        for (int bit = 7; bit >= 1; --bit)
            if (o & (1 << bit)) out.frns.push_back(base + (8 - bit));
        fx = o & 1; base += 7;
    }

    // Fields, in FRN order
    for (int f : out.frns) {
        switch (f) {
        case 1:  // I048/010 Data Source Identifier
            if (i + 2 > b.size()) return false;
            out.has010 = true;
            out.sac = b[i];
            out.sic = b[i + 1];
            i += 2;
            break;
        
        case 2: {  // I048/140 Time of Day, units of 1/128 s
            if (i + 3 > b.size()) return false;
            uint32_t raw = (b[i] << 16) | (b[i + 1] << 8) | b[i + 2];
            out.has140 = true;
            out.tod = raw / 128.0;
            i += 3;
            break;
        }
        case 3: {  // I048/020 Target Report Descriptor, variable length
            if (i >= b.size()) return false;
            out.has020 = true;
            out.typ = b[i] >> 5;
            bool more = true;
            while (more) {
                if (i >= b.size()) return false;
                more = b[i++] & 1;   // lowest bit set = another byte follows
            }
            break;
        }
        case 4: {  // I048/040 Measured Position, polar
            if (i + 4 > b.size()) return false;
            uint16_t rho = (b[i] << 8) | b[i + 1];
            uint16_t theta = (b[i + 2] << 8) | b[i + 3];
            out.has040 = true;
            out.rho_nm = rho / 256.0;              // 1/256 NM per bit
            out.theta_deg = theta * 360.0 / 65536; // 360/2^16 deg per bit
            i += 4;
            break;
        }
        case 5: {  // I048/070 Mode-3/A code
            if (i + 2 > b.size()) return false;
            out.has070 = true;
            out.mode3a = ((b[i] << 8) | b[i + 1]) & 0x0FFF;  // top 4 bits are flags
            i += 2;
            break;
        }

        case 6: {  // I048/090 Flight Level, 1/4 FL per bit, two's complement
            if (i + 2 > b.size()) return false;
            int raw = ((b[i] << 8) | b[i + 1]) & 0x3FFF;  // top 2 bits are validity flags
            if (raw & 0x2000) raw -= 0x4000;               // sign extend 14 bits
            out.has090 = true;
            out.fl = raw / 4.0;
            i += 2;
            break;
        }


        case 7: {  // I048/130 Radar Plot Characteristics, compound: skipped for now
            if (i >= b.size()) return false;
            uint8_t p = b[i++];
            if (p & 1) { out.complete = false; return true; }  // extended primary not supported
            for (int bit = 7; bit >= 1; --bit)
                if (p & (1 << bit)) {
                    if (i >= b.size()) return false;
                    ++i;  // each subfield is 1 byte
                }
            break;
        }
        
        case 8:  // I048/220 Aircraft Address
            if (i + 3 > b.size()) return false;
            out.has220 = true;
            out.icao = (b[i] << 16) | (b[i + 1] << 8) | b[i + 2];
            i += 3;
            break;
        case 9: {  // I048/240 Aircraft Identification, 8 chars * 6 bits
            if (i + 6 > b.size()) return false;
            uint64_t bits = 0;
            for (int k = 0; k < 6; ++k) bits = (bits << 8) | b[i + k];
            std::string id;
            for (int k = 7; k >= 0; --k) id += ia5(static_cast<int>((bits >> (k * 6)) & 0x3F));
            while (!id.empty() && id.back() == ' ') id.pop_back();
            out.has240 = true;
            out.callsign = id;
            i += 6;
            break;
        }

                case 10: {  // I048/250 Mode S MB data: skipped
            if (i >= b.size()) return false;
            size_t n = lenI250(&b[i]);
            if (i + n > b.size()) return false;
            i += n;
            break;
        }
        case 11:  // I048/161 Track Number
            if (i + 2 > b.size()) return false;
            out.has161 = true;
            out.trk = decodeI161(&b[i]);
            i += 2;
            break;
        case 12: {  // I048/042 Calculated Position, Cartesian
            if (i + 4 > b.size()) return false;
            CartPos c = decodeI042(&b[i]);
            out.has042 = true;
            out.x_nm = c.x_nm;
            out.y_nm = c.y_nm;
            i += 4;
            break;
        }
                case 13: {  // I048/200 Calculated Track Velocity, polar
            if (i + 4 > b.size()) return false;
            Velocity v = decodeI200(&b[i]);
            out.has200 = true;
            out.gs_kt = v.speed_kt;
            out.hdg_deg = v.heading_deg;
            i += 4;
            break;
        }
        default:  //can't know its length stops here
            out.complete = false;
            return true;
        }
    }
    return true;
}


std::vector<Block> decode_stream(const std::vector<uint8_t>& d, size_t* bad) {
    std::vector<Block> out;
    size_t nbad = 0, o = 0;
    while (o < d.size()) {
        if (d.size() - o < 3) { ++nbad; break; }
        size_t len = (d[o + 1] << 8) | d[o + 2];
        if (len < 4 || o + len > d.size()) { ++nbad; break; }  // broken length, can't resync
        std::vector<uint8_t> chunk(d.begin() + o, d.begin() + o + len);
        Block b;
        if (decode_block(chunk, b)) out.push_back(b); else ++nbad;
        o += len;
    }
    if (bad) *bad = nbad;
    return out;
}