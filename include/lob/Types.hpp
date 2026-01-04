#pragma once
#include <cstdint>

namespace lob {
using OrderId = std::uint64_t;
using Price   = std::int64_t;
using Qty     = std::int64_t;

enum class Side : std::uint8_t { Buy=0, Sell=1 };
enum class CmdType : std::uint8_t { New=0, Cancel=1 };

struct Command {
  CmdType type{};
  Side side{};
  OrderId id{};
  Price price{};
  Qty qty{};
  std::uint64_t t0_ns{};
};

} // namespace lob
