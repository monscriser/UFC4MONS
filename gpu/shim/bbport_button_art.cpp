// UFC4MONS: Xbox button pictures. The game's button art (samplegame/ui/swf_lib/buttonart.swf, a
// zlib-compressed Flash file) has both sets, exported as "..._ps_..." and "..._xb_...". Exchanging
// the exported ids of each pair, in memory, makes the game show the other one: its files stay as
// they are and nothing of them is distributed.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <miniz.h>

namespace {
struct Symbol { std::size_t at; std::string name; };

std::uint32_t Read32(const unsigned char* p) {
    return p[0] | p[1] << 8 | p[2] << 16 | static_cast<std::uint32_t>(p[3]) << 24;
}
std::uint16_t Read16(const unsigned char* p) { return static_cast<std::uint16_t>(p[0] | p[1] << 8); }

// The entries of the SymbolClass tag (76): u16 count, then u16 id and a NUL-terminated name.
std::vector<Symbol> Symbols(const std::vector<unsigned char>& body) {
    std::vector<Symbol> out;
    if (body.empty()) return out;
    std::size_t at = (5 + 4 * (body[0] >> 3) + 7) / 8 + 4; // frame rectangle, rate and count
    while (at + 2 <= body.size()) {
        const unsigned tag = Read16(&body[at]) >> 6;
        std::size_t length = Read16(&body[at]) & 63;
        at += 2;
        if (length == 63) {
            if (at + 4 > body.size()) break;
            length = Read32(&body[at]);
            at += 4;
        }
        if (length > body.size() - at || tag == 0) break;
        const std::size_t end = at + length;
        if (tag == 76 && length >= 2) {
            std::size_t p = at + 2;
            for (unsigned i = Read16(&body[at]); i && p + 2 < end; --i) {
                const auto* name = reinterpret_cast<const char*>(&body[p + 2]);
                const std::size_t size = strnlen(name, end - p - 2);
                out.push_back({p, std::string(name, size)});
                p += 2 + size + 1;
            }
        }
        at = end;
    }
    return out;
}

// A zlib stream starting a new block (its own code tables, the same dictionary) every `step`
// bytes: miniz's own blocks are longer than the changes in this file and come out larger than the
// room the original took in the game's archive.
std::vector<unsigned char> Pack(const std::vector<unsigned char>& body, std::size_t step) {
    auto compressor = std::make_unique<tdefl_compressor>();
    tdefl_init(compressor.get(), nullptr, nullptr,
               static_cast<int>(tdefl_create_comp_flags_from_zip_params(10, 15, 0)));
    std::vector<unsigned char> out(mz_compressBound(static_cast<mz_ulong>(body.size())) + 4096);
    std::size_t used = 0;
    for (std::size_t at = 0; at < body.size();) {
        std::size_t in = std::min(step, body.size() - at), size = out.size() - used;
        const bool last = at + in == body.size();
        const tdefl_status status = tdefl_compress(compressor.get(), &body[at], &in, &out[used], &size,
                                                   last ? TDEFL_FINISH : TDEFL_SYNC_FLUSH);
        used += size;
        at += in;
        if (status < 0 || (!in && !size) || (last && status != TDEFL_STATUS_DONE)) return {};
    }
    out.resize(used);
    return out;
}

// The game places the Start picture for the width of the word OPTIONS, which leaves the round Xbox
// one over the first letter of its label: the picture moves 25 px to the left inside its sprite.
// Its PlaceObject2 has an empty matrix (one zero byte); one with a translation takes four.
void MoveStartPicture(std::vector<unsigned char>& body, std::uint16_t sprite) {
    std::size_t at = (5 + 4 * (body[0] >> 3) + 7) / 8 + 4;
    while (at + 6 <= body.size()) {
        const std::size_t head = at;
        const unsigned tag = Read16(&body[at]) >> 6;
        std::size_t length = Read16(&body[at]) & 63;
        const bool wide = length == 63;
        at += 2;
        if (wide) {
            length = Read32(&body[at]);
            at += 4;
        }
        if (length > body.size() - at || tag == 0) return;
        if (tag == 39 && length >= 12 && Read16(&body[at]) == sprite) {
            const std::size_t place = at + 4; // id, frame count
            const unsigned code = Read16(&body[place]);
            // PlaceObject2 of 6 bytes: flags (character, matrix), depth, character, matrix 0
            if (code != (26u << 6 | 6) || body[place + 2] != 6 || body[place + 7] != 0) return;
            if (!wide && length + 3 >= 63) return;
            constexpr int kMove = -25 * 20; // twips
            // no scale, no rotation, 10-bit translations: kMove, 0
            const std::uint32_t bits = 10u << 25 | (static_cast<std::uint32_t>(kMove) & 0x3ff) << 15;
            for (int i = 0; i < 4; ++i) {
                const auto byte = static_cast<unsigned char>(bits >> (24 - 8 * i));
                if (i == 0) body[place + 7] = byte;
                else body.insert(body.begin() + static_cast<std::ptrdiff_t>(place + 7 + i), byte);
            }
            body[place] = static_cast<unsigned char>(body[place] + 3);
            if (wide) {
                const auto grown = static_cast<std::uint32_t>(length + 3);
                for (int i = 0; i < 4; ++i) body[head + 2 + i] = static_cast<unsigned char>(grown >> (8 * i));
            } else {
                body[head] = static_cast<unsigned char>(body[head] + 3);
            }
            return;
        }
        at += length;
    }
}
} // namespace

// Rewrites the Flash file in place (its size stays); the number of pairs exchanged, 0 when it is
// not the expected file, which is then left untouched.
extern "C" int bbgpu_button_art_xbox(unsigned char* swf, std::uint64_t size) {
    if (size < 16 || std::memcmp(swf, "CWS", 3)) return 0;
    const std::uint32_t total = Read32(swf + 4);
    if (total < 16 || total > 16u << 20) return 0;
    std::vector<unsigned char> body(total - 8);
    mz_ulong body_size = static_cast<mz_ulong>(body.size());
    if (mz_uncompress(body.data(), &body_size, swf + 8, static_cast<mz_ulong>(size - 8)) != MZ_OK ||
        body_size != body.size()) return 0;
    const std::vector<Symbol> symbols = Symbols(body);
    std::map<std::string, std::size_t> by_name;
    for (const Symbol& s : symbols) by_name[s.name] = s.at;
    std::vector<std::uint16_t> start;
    for (const char* name : {"buttons.Btn_start_xb_mc", "buttons.Btn_start_xb_highLight_mc"}) {
        if (const auto found = by_name.find(name); found != by_name.end()) start.push_back(Read16(&body[found->second]));
    }
    int pairs = 0;
    for (const Symbol& s : symbols) {
        const std::size_t mark = s.name.find("_ps_");
        if (mark == std::string::npos) continue;
        std::string other = s.name;
        other.replace(mark, 4, "_xb_");
        const auto found = by_name.find(other);
        if (found == by_name.end()) continue;
        std::swap(body[s.at], body[found->second]);
        std::swap(body[s.at + 1], body[found->second + 1]);
        ++pairs;
    }
    if (!pairs) return 0;
    for (const std::uint16_t sprite : start) MoveStartPicture(body, sprite);
    std::vector<unsigned char> packed;
    for (const std::size_t step : {24u << 10, 16u << 10, 32u << 10, 12u << 10, 48u << 10, 8u << 10}) {
        packed = Pack(body, step);
        if (!packed.empty() && packed.size() <= size - 8) break;
        packed.clear();
    }
    if (packed.empty()) return 0;
    std::vector<unsigned char> check(body.size());
    mz_ulong check_size = static_cast<mz_ulong>(check.size());
    if (mz_uncompress(check.data(), &check_size, packed.data(), static_cast<mz_ulong>(packed.size())) != MZ_OK ||
        check_size != body.size() || check != body) return 0;
    const auto grown = static_cast<std::uint32_t>(body.size() + 8);
    for (int i = 0; i < 4; ++i) swf[4 + i] = static_cast<unsigned char>(grown >> (8 * i));
    std::memcpy(swf + 8, packed.data(), packed.size());
    std::memset(swf + 8 + packed.size(), 0, size - 8 - packed.size());
    return pairs;
}

extern "C" size_t bbgpu_inflate(const void* data, size_t size, void* out, size_t room) {
    mz_ulong got = static_cast<mz_ulong>(room);
    return mz_uncompress(static_cast<unsigned char*>(out), &got, static_cast<const unsigned char*>(data),
                         static_cast<mz_ulong>(size)) == MZ_OK ? got : 0;
}
