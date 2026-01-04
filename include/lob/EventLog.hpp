#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

#include "lob/Types.hpp"

namespace lob {
#pragma pack(push, 1)
struct EventHeader { char magic[8]; std::uint32_t ver; };
struct EventRecord { std::uint64_t seq; CmdType type; Side side; OrderId id; Price price; Qty qty; };
#pragma pack(pop)

class EventWriter {
public:
  explicit EventWriter(const std::string& path) {
    f_ = std::fopen(path.c_str(), "wb");
    if (!f_) throw std::runtime_error("open write failed");
    EventHeader h{}; std::memcpy(h.magic, "LOBLOG\\0\\0", 8); h.ver = 1;
    if (std::fwrite(&h, sizeof(h), 1, f_) != 1) throw std::runtime_error("header write failed");
  }
  ~EventWriter() { if (f_) std::fclose(f_); }
  void write(std::uint64_t seq, const Command& c) {
    EventRecord r{}; r.seq=seq; r.type=c.type; r.side=c.side; r.id=c.id; r.price=c.price; r.qty=c.qty;
    if (std::fwrite(&r, sizeof(r), 1, f_) != 1) throw std::runtime_error("record write failed");
  }
private:
  std::FILE* f_{nullptr};
};

class EventReader {
public:
  explicit EventReader(const std::string& path) {
    f_ = std::fopen(path.c_str(), "rb");
    if (!f_) throw std::runtime_error("open read failed");
    EventHeader h{};
    if (std::fread(&h, sizeof(h), 1, f_) != 1) throw std::runtime_error("header read failed");
    if (std::memcmp(h.magic, "LOBLOG\\0\\0", 8) != 0) throw std::runtime_error("bad magic");
    if (h.ver != 1) throw std::runtime_error("bad version");
  }
  ~EventReader() { if (f_) std::fclose(f_); }
  bool read_next(std::uint64_t& seq, Command& c) {
    EventRecord r{};
    if (std::fread(&r, sizeof(r), 1, f_) != 1) return false;
    seq = r.seq; c.type=r.type; c.side=r.side; c.id=r.id; c.price=r.price; c.qty=r.qty; c.t0_ns=0;
    return true;
  }
private:
  std::FILE* f_{nullptr};
};
} // namespace lob
