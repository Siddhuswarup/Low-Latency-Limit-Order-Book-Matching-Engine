#pragma once
#include "lob/OrderBook.hpp"
#include "lob/Types.hpp"

namespace lob {
struct EngineStats {
  std::uint64_t commands_processed{0};
  std::uint64_t trades{0};
  Qty traded_qty{0};
  std::uint64_t cancels_ok{0};
  std::uint64_t cancels_miss{0};
};

class MatchingEngine {
public:
  explicit MatchingEngine(OrderBook& b) : book_(b) {}
  void on_command(const Command& c, EngineStats& s) {
    ++s.commands_processed;
    if(c.type==CmdType::Cancel){
      if(book_.remove_by_id(c.id)) ++s.cancels_ok; else ++s.cancels_miss;
      return;
    }
    on_new(c,s);
  }
private:
  void on_new(const Command& c, EngineStats& s){
    if(c.qty<=0) return;
    Qty remaining=c.qty;
    if(c.side==Side::Buy){
      while(remaining>0 && book_.has_ask() && book_.best_ask()<=c.price){
        auto& lvl=book_.best_ask_level();
        auto* maker=lvl.head;
        Qty exec=(remaining<maker->qty)?remaining:maker->qty;
        remaining-=exec; maker->qty-=exec;
        ++s.trades; s.traded_qty+=exec;
        if(maker->qty==0) book_.remove_by_id(maker->id);
      }
      if(remaining>0) book_.add_resting(c.id,c.side,c.price,remaining);
    } else {
      while(remaining>0 && book_.has_bid() && book_.best_bid()>=c.price){
        auto& lvl=book_.best_bid_level();
        auto* maker=lvl.head;
        Qty exec=(remaining<maker->qty)?remaining:maker->qty;
        remaining-=exec; maker->qty-=exec;
        ++s.trades; s.traded_qty+=exec;
        if(maker->qty==0) book_.remove_by_id(maker->id);
      }
      if(remaining>0) book_.add_resting(c.id,c.side,c.price,remaining);
    }
  }
  OrderBook& book_;
};
} // namespace lob
