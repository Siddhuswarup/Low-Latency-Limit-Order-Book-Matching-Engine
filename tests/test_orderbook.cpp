#include <cstdlib>
#include <iostream>
#include <vector>

#include "lob/MatchingEngine.hpp"
#include "lob/Types.hpp"

#define TEST(name) static void name(); int reg_##name=(tests().push_back(name),0); static void name()
#define CHECK(x) do{ if(!(x)){ std::cerr<<"CHECK failed: "<<#x<<" line "<<__LINE__<<"\\n"; std::exit(1);} }while(0)

using Fn=void(*)();
static std::vector<Fn>& tests(){ static std::vector<Fn> t; return t; }
static int run_all(){ for(auto f: tests()) f(); std::cout<<"All tests passed ("<<tests().size()<<")\\n"; return 0; }

TEST(fifo){
  lob::OrderBook book; book.reserve_pool(1000);
  lob::MatchingEngine eng(book); lob::EngineStats s{};
  book.add_resting(1,lob::Side::Sell,100,10);
  book.add_resting(2,lob::Side::Sell,100,10);
  lob::Command buy{}; buy.type=lob::CmdType::New; buy.side=lob::Side::Buy; buy.id=10; buy.price=100; buy.qty=15;
  eng.on_command(buy,s);
  CHECK(s.trades==2);
  CHECK(s.traded_qty==15);
  CHECK(book.find(1)==nullptr);
  auto* o2=book.find(2); CHECK(o2!=nullptr); CHECK(o2->qty==5);
}

TEST(cancel){
  lob::OrderBook book; book.reserve_pool(1000);
  book.add_resting(1,lob::Side::Buy,99,10);
  CHECK(book.find(1)!=nullptr);
  CHECK(book.remove_by_id(1)==true);
  CHECK(book.find(1)==nullptr);
  CHECK(book.remove_by_id(1)==false);
}

int main(){ return run_all(); }
