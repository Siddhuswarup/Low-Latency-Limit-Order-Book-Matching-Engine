#pragma once
#include <map>
#include <unordered_map>
#include <vector>
#include <stdexcept>

#include "lob/Types.hpp"

namespace lob {
struct Order {
  OrderId id{}; Side side{}; Price price{}; Qty qty{};
  Order* prev{nullptr}; Order* next{nullptr};
};

struct PriceLevel {
  Order* head{nullptr}; Order* tail{nullptr};
  bool empty() const noexcept { return head==nullptr; }
  void push_back(Order* o) noexcept {
    o->prev=tail; o->next=nullptr;
    if(!head) head=o;
    if(tail) tail->next=o;
    tail=o;
  }
  void remove(Order* o) noexcept {
    if(o->prev) o->prev->next=o->next; else head=o->next;
    if(o->next) o->next->prev=o->prev; else tail=o->prev;
    o->prev=o->next=nullptr;
  }
};

class OrderPool {
public:
  void reserve(std::size_t n) {
    storage_.resize(n); free_.clear(); free_.reserve(n);
    for(std::size_t i=0;i<n;++i) free_.push_back(i);
  }
  Order* alloc(OrderId id, Side side, Price price, Qty qty) {
    if(free_.empty()) throw std::runtime_error("OrderPool exhausted");
    auto idx=free_.back(); free_.pop_back();
    auto& o=storage_[idx];
    o.id=id; o.side=side; o.price=price; o.qty=qty; o.prev=o.next=nullptr;
    return &o;
  }
  void free(Order* o) noexcept {
    auto idx=(std::size_t)(o - storage_.data());
    free_.push_back(idx);
  }
private:
  std::vector<Order> storage_;
  std::vector<std::size_t> free_;
};

class OrderBook {
public:
  OrderBook() { pool_.reserve(2000000); }
  void reserve_pool(std::size_t n) { pool_.reserve(n); }

  Order* add_resting(OrderId id, Side side, Price price, Qty qty) {
    Order* o = pool_.alloc(id, side, price, qty);
    if(side==Side::Buy) bids_[price].push_back(o);
    else asks_[price].push_back(o);
    id_index_[id]=o;
    return o;
  }

  bool remove_by_id(OrderId id) noexcept {
    auto it=id_index_.find(id);
    if(it==id_index_.end()) return false;
    Order* o=it->second;
    if(o->side==Side::Buy){
      auto mit=bids_.find(o->price);
      if(mit!=bids_.end()){ mit->second.remove(o); if(mit->second.empty()) bids_.erase(mit); }
    } else {
      auto mit=asks_.find(o->price);
      if(mit!=asks_.end()){ mit->second.remove(o); if(mit->second.empty()) asks_.erase(mit); }
    }
    id_index_.erase(it);
    pool_.free(o);
    return true;
  }

  Order* find(OrderId id) noexcept {
    auto it=id_index_.find(id);
    return (it==id_index_.end()) ? nullptr : it->second;
  }

  bool has_bid() const noexcept { return !bids_.empty(); }
  bool has_ask() const noexcept { return !asks_.empty(); }

  Price best_bid() const { return bids_.begin()->first; }
  Price best_ask() const { return asks_.begin()->first; }

  PriceLevel& best_bid_level() { return bids_.begin()->second; }
  PriceLevel& best_ask_level() { return asks_.begin()->second; }

  std::uint64_t book_hash() const {
    std::uint64_t h=1469598103934665603ull;
    auto mix=[&](std::uint64_t v){ h^=v; h*=1099518103934665603ull; };
    for(auto& kv : asks_) {
      auto& lvl = kv.second;
      for(Order* o=lvl.head; o; o=o->next){ mix(o->id); mix((std::uint64_t)o->price); mix((std::uint64_t)o->qty); }
    }
    for(auto& kv : bids_) {
      auto& lvl = kv.second;
      for(Order* o=lvl.head; o; o=o->next){ mix(o->id); mix((std::uint64_t)o->price); mix((std::uint64_t)o->qty); }
    }
    return h;
  }

private:
  struct BidDesc { bool operator()(Price a, Price b) const noexcept { return a>b; } };
  std::map<Price, PriceLevel, BidDesc> bids_;
  std::map<Price, PriceLevel, std::less<Price>> asks_;
  OrderPool pool_;
  std::unordered_map<OrderId, Order*> id_index_;
};

} // namespace lob
