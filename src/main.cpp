#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <unordered_set>

#include "lob/EventLog.hpp"
#include "lob/Latency.hpp"
#include "lob/MatchingEngine.hpp"
#include "lob/SPSCQueue.hpp"
#include "lob/Types.hpp"


using Clock = std::chrono::steady_clock;

static std::uint64_t now_ns(){
  return (std::uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(
    Clock::now().time_since_epoch()).count();
}

struct Args {
  std::string mode="bench";
  std::string events="events.bin";
  std::uint64_t ops=200000;
  double cancel_ratio=0.05;
  std::uint64_t seed=1;
};

static Args parse(int argc, char** argv){
  Args a;
  for(int i=1;i<argc;++i){
    std::string k=argv[i];
    auto need=[&](const char* n)->const char*{
      if(i+1>=argc){ std::cerr<<"Missing "<<n<<"\\n"; std::exit(2);} return argv[++i];
    };
    if(k=="--mode") a.mode=need("--mode");
    else if(k=="--events") a.events=need("--events");
    else if(k=="--ops") a.ops=std::strtoull(need("--ops"),nullptr,10);
    else if(k=="--cancel_ratio") a.cancel_ratio=std::strtod(need("--cancel_ratio"),nullptr);
    else if(k=="--seed") a.seed=std::strtoull(need("--seed"),nullptr,10);
  }
  return a;
}

static lob::Price rand_price(std::mt19937_64& rng){
  std::uniform_int_distribution<int> d(-500,500);
  return 100000 + d(rng);
}
static lob::Qty rand_qty(std::mt19937_64& rng){
  std::uniform_int_distribution<int> d(1,50);
  return d(rng);
}

int main(int argc, char** argv){
  auto args=parse(argc,argv);

  lob::OrderBook book;
  book.reserve_pool((std::size_t)args.ops + 2000);

  lob::MatchingEngine eng(book);
  lob::EngineStats stats{};
  lob::LatencyRecorder lat{};
  lat.reserve((std::size_t)args.ops);

  if(args.mode=="replay"){
    lob::EventReader r(args.events);
    std::uint64_t seq=0; lob::Command c{};
    while(r.read_next(seq,c)) eng.on_command(c,stats);
    std::cout<<"REPLAY complete\\n";
    std::cout<<"  ops: "<<stats.commands_processed<<"\\n";
    std::cout<<"  book_hash: "<<book.book_hash()<<"\\n";
    return 0;
  }

  constexpr std::size_t QCAP = 1u<<16;
  auto q = std::make_unique<lob::SPSCQueue<lob::Command, QCAP>>();


  std::unordered_set<lob::OrderId> live;
  live.reserve((std::size_t)args.ops);

  std::atomic<bool> done{false};
  lob::EventWriter w(args.events);

  std::thread prod([&]{
    std::mt19937_64 rng(args.seed);
    std::bernoulli_distribution do_cancel(args.cancel_ratio);
    std::bernoulli_distribution side_coin(0.5);
    lob::OrderId next_id=1;
    std::uint64_t seq=0;
    for(std::uint64_t i=0;i<args.ops;++i){
      lob::Command c{};
      if(!live.empty() && do_cancel(rng)){
        auto it=live.begin();
        c.type=lob::CmdType::Cancel;
        c.id=*it;
        live.erase(it);
      } else {
        c.type=lob::CmdType::New;
        c.side= side_coin(rng) ? lob::Side::Buy : lob::Side::Sell;
        c.id=next_id++;
        c.price=rand_price(rng);
        c.qty=rand_qty(rng);
        live.insert(c.id);
      }
      c.t0_ns=now_ns();
      w.write(seq++, c);
      while(!q->push(c)) std::this_thread::yield();
    }
    done.store(true,std::memory_order_release);
  });

  auto t0=Clock::now();
  lob::Command c{};
  while(true){
    while(q->pop(c)){
      auto t1=now_ns();
      if(t1>=c.t0_ns) lat.add(t1-c.t0_ns);
      eng.on_command(c,stats);
    }
    if(done.load(std::memory_order_acquire) && q->approx_size()==0) break;
    std::this_thread::yield();
  }
  auto t1=Clock::now();
  prod.join();

  auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(t1-t0).count();
  double secs=(double)ns/1e9;
  double ops_s=secs>0 ? (double)stats.commands_processed/secs : 0;

  auto s=lat.summarize();
  std::cout<<"BENCH complete\\n";
  std::cout<<"  ops: "<<stats.commands_processed<<"\\n";
  std::cout<<"  throughput_ops_per_s: "<<ops_s<<"\\n";
  std::cout<<"  latency_ns: n="<<s.n<<" min="<<s.min<<" p50="<<s.p50<<" p99="<<s.p99<<" max="<<s.max<<" mean="<<s.mean<<"\\n";
  std::cout<<"  book_hash: "<<book.book_hash()<<"\\n";
  return 0;
}
