// The shroud roots' skill points for the guests (2026-12-11; user: "can the skill points a shroud root gives once to the
// players near it when it is cut be part of the level sync? compare the roots the host has cut with the guest's, hand out
// what is missing and mark it cut; a synced guest who cuts such a root must not get the points twice"). The world
// keeps no record of the roots cut in it (the roots grow back; the 78 skill point knowledges are player knowledge only, Mock
// 12-11), so the user chose: the roots the host's character has (plan A), the elixir wells' roots too. Part of [Online]
// LevelCatchUp, on the host only (the level catch-up's admin hook has seen the host: this process runs the server).
//
// How the game does it (build 27234833, read from its code; docs/analysis/root_points_20261211.md):
// - The knowledge system K (0xd8 bytes): the players' knowledge at [K+0x98]: 16 entries of 0x90 bytes (1 when K+0xd2, the
//   single-player form); the player id 1..16 at (id-1)*0x90, in use when +0x8a; its open-addressing map at the entry
//   (occupancy bits [+0x8], capacity [+0x10], keys u32 [+0x28], values u64 [+0x40], count u32 +0x54). A value's low dword is
//   the knowledge's value (0: not known). The player id is the session's player id, the one the admin check is asked about.
// - The knowledge data [[K+8]+0x10] (GameKnowledgeResource): its skill point table at +0x38 (BlobArray of {knowledge id,
//   amount}: 60 of 1 point, 18 of 3 - the shroud roots and the elixir wells' roots, as the 1.0 guides count them).
// - The game's queue task (0x423820) hands its queue to 0x124a680 (K, queue, out), which applies each 16-byte operation
//   {id, type, value, single, player} with 0x124a4c0 (K, out, operation): the world part (none for these ids), then each
//   player of the mask (or the one player) by 0x124f380, which writes the player's map only when the value changes, records
//   the change for the replication to that player, and queues the knowledge's experience in out (none for these). It adds
//   no skill points itself: what the points are follows from the knowledge, as for a root the player cut.
// So, after the game's own operations of a tick, each guest who lacks a root the host has is given it with the game's own
// operation (type 0, "set", for that one player): the same path as standing by the root when it fell; a player who has it
// already is left alone by the game's own check (no change, nothing replicated), and a later cut of that root by that player finds
// it known (the points are once per character).
#include <set>
namespace rootPointsSync {
constexpr uintptr_t queueRva=0x124a680,queueCaller=0x4239e4,applyRva=0x124a4c0;
constexpr const char* queuePattern="48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 8B 42 08 48 8D 5A 0C";
constexpr const char* applyPattern="40 53 55 56 57 41 57 48 83 EC 20 48 8B E9 4C 89 6C 24 60 48 8B 49 08 4C 8B FA 41 8B 10";
// 0x124a4c0's player part: the operation's dword +0xc (byte: one player; word +0xe: the player or the mask); 0x124f380's entry.
constexpr const char* applyPlayersPattern="8B 46 0C 8B C8 4C 8B 6C 24 60 C1 E9 10 84 C0 75 3E 66 85 C9";
constexpr uintptr_t applyPlayersRva=0x124a613;
constexpr const char* entryPattern="48 8B BF 98 00 00 00 8D 4B FF 4C 8D 04 C9 49 C1 E0 04 49 03 F8 80 BF 8A";
constexpr uintptr_t entryRva=0x124f3c6;
constexpr size_t playersAt=0x98,singleAt=0xd2,entryBytes=0x90,entryInUse=0x8a,dataAt=0x8,dataKnowledgeAt=0x10,skillTableAt=0x38;
constexpr size_t mapBits=0x8,mapCapacity=0x10,mapKeys=0x28,mapValues=0x40,mapCount=0x54;
constexpr unsigned maxPlayers=16,perTick=8,tableLimit=400;
constexpr uint64_t scanMs=2000,settleMs=10000,stableMs=3000;
struct Operation{uint32_t id=0;uint8_t type=0;uint8_t pad[3]{};uint32_t value=0;uint8_t single=0;uint8_t pad2=0;uint16_t player=0;};
static_assert(sizeof(Operation)==16);
using Queue=void(__fastcall*)(void*,void*,void*);
using Apply=void(__fastcall*)(void*,void*,const Operation*);
inline Queue originalQueue=nullptr;
inline unsigned testMode=0;   // EVR_ROOT_SYNC_TEST=1 (Mock, alone): one of the host's roots cleared in the host's map, the host given it back
// The server task's thread only.
struct Player{uint64_t first=0,stableSince=0;uint32_t count=0;std::set<uint32_t> given,reported;};
inline Player players[maxPlayers];
inline uint64_t nextScan=0;inline uint32_t loggedHost=0;inline size_t loggedHas=size_t(-1);inline bool testDone=false,hostWarned=false;
inline std::vector<uint32_t> testSource;
inline std::atomic<unsigned> failures{0},granted{0};
inline bool pointer(uintptr_t p){return p>=0x10000&&p<0x7ff000000000ull;}
// A map's value for a key (0: none) and where it is. The layout of 0x1249ad0: slot = key & (capacity-1), linear probing.
inline uint32_t valueOf(uintptr_t map,uint32_t key,uintptr_t* where=nullptr){
    const auto capacity=read<uint64_t>(map+mapCapacity),bits=read<uintptr_t>(map+mapBits),keys=read<uintptr_t>(map+mapKeys),values=read<uintptr_t>(map+mapValues);
    if(!read<uint32_t>(map+mapCount)||!capacity||capacity>(1ull<<24)||(capacity&(capacity-1))||!pointer(bits)||!pointer(keys)||!pointer(values))return 0;
    auto slot=uint64_t(key)&(capacity-1);
    for(uint64_t n=0;n<capacity;++n){
        if(!((read<uint64_t>(bits+(slot>>6)*8)>>(slot&63))&1))return 0;
        if(read<uint32_t>(keys+slot*4)==key){if(where)*where=values+slot*8;return read<uint32_t>(values+slot*8);}
        slot=slot+1<capacity?slot+1:0;}
    return 0;
}
struct Root{uint32_t id=0,points=0;};
// The game's skill point table: every knowledge that gives skill points (the roots and the elixir wells' roots).
inline std::vector<Root> table(uintptr_t k){
    const auto data=read<uintptr_t>(read<uintptr_t>(k+dataAt)+dataKnowledgeAt);if(!pointer(data))throw std::runtime_error("no knowledge data");
    const auto offset=read<int32_t>(data+skillTableAt);const auto count=read<uint32_t>(data+skillTableAt+4);
    if(!offset||count>tableLimit)throw std::runtime_error("the skill point table is not as expected");
    const auto at=data+skillTableAt+intptr_t(offset);std::vector<Root> out;out.reserve(count);
    for(uint32_t i=0;i<count;++i)out.push_back({read<uint32_t>(at+uintptr_t(i)*8),read<uint32_t>(at+uintptr_t(i)*8+4)});
    return out;
}
inline unsigned playerCount(uintptr_t k){return read<uint8_t>(k+singleAt)?1u:maxPlayers;}
inline uintptr_t entry(uintptr_t k,unsigned id){if(!id||id>playerCount(k))return 0;const auto a=read<uintptr_t>(k+playersAt);if(!pointer(a))return 0;
    const auto e=a+uintptr_t(id-1)*entryBytes;return read<uint8_t>(e+entryInUse)?e:0;}
inline void census(uintptr_t k,uint32_t host,const std::vector<Root>& all,const std::vector<Root>& source){
    std::ostringstream out;unsigned ones=0,threes=0;for(const auto& r:all)(r.points>=3?threes:ones)++;
    out<<"\"knowledge\":"<<hex(k)<<",\"single\":"<<int(read<uint8_t>(k+singleAt))<<",\"table\":"<<all.size()<<",\"one_point\":"<<ones<<",\"three_points\":"<<threes
       <<",\"host\":"<<host<<",\"host_has\":"<<source.size()<<",\"players\":[";bool first=true;
    for(unsigned id=1;id<=playerCount(k);++id){const auto e=entry(k,id);if(!e)continue;unsigned has=0,lacking=0;
        for(const auto& r:all)if(valueOf(e,r.id))++has;for(const auto& r:source)if(!valueOf(e,r.id))++lacking;
        out<<(first?"":",")<<"{\"player\":"<<id<<",\"known\":"<<read<uint32_t>(e+mapCount)<<",\"roots\":"<<has<<",\"lacking_of_host\":"<<lacking<<'}';first=false;}
    out<<']';logFile->event("root_points_census",out.str());
}
inline void tick(void* kp,void* out){
    const auto k=reinterpret_cast<uintptr_t>(kp);const auto now=GetTickCount64();
    if(now<nextScan)return;nextScan=now+scanMs;
    const uint32_t host=levelCatchUp::host;if(!host)return;   // the admin task runs here: the server; host = its admin player
    const auto he=entry(k,host);
    if(!he){if(!hostWarned){hostWarned=true;logFile->event("root_points_no_host_entry","\"host\":"+std::to_string(host));}return;}
    const auto all=table(k);
    if(testMode&&!testDone){   // the host's roots before one is cleared: the source of the test
        for(const auto& r:all)if(valueOf(he,r.id))testSource.push_back(r.id);
        for(const auto& r:all){uintptr_t where=0;if(!valueOf(he,r.id,&where)||!where)continue;
            *reinterpret_cast<volatile uint32_t*>(where)=0;logFile->event("root_points_test_cleared","\"player\":"+std::to_string(host)+",\"root\":"+std::to_string(r.id));break;}
        testDone=true;}
    std::vector<Root> source;
    for(const auto& r:all)if(valueOf(he,r.id)||(testMode&&std::find(testSource.begin(),testSource.end(),r.id)!=testSource.end()))source.push_back(r);
    if(host!=loggedHost||source.size()!=loggedHas){census(k,host,all,source);loggedHost=host;loggedHas=source.size();}
    unsigned budget=perTick;
    for(unsigned id=1;id<=playerCount(k);++id){
        auto& p=players[id-1];const auto e=entry(k,id);
        if(!e){if(p.first){logFile->event("root_points_player_gone","\"player\":"+std::to_string(id));p=Player{};}continue;}
        const auto count=read<uint32_t>(e+mapCount);
        if(!p.first){p.first=now;p.count=count;p.stableSince=now;
            logFile->event("root_points_player_seen","\"player\":"+std::to_string(id)+",\"known\":"+std::to_string(count)+(id==host?",\"host\":true":""));continue;}
        if(count!=p.count){p.count=count;p.stableSince=now;}
        if(id==host&&!testMode)continue;                                        // the host is the source
        if(now-p.first<settleMs||now-p.stableSince<stableMs)continue;           // the player's own knowledge in first, and settled
        for(const auto& r:source){
            if(!budget)return;
            if(valueOf(e,r.id))continue;
            if(p.given.count(r.id)){   // given once a stay: never again, said once
                if(p.reported.insert(r.id).second)logFile->event("root_points_not_taken","\"player\":"+std::to_string(id)+",\"root\":"+std::to_string(r.id));continue;}
            Operation op;op.id=r.id;op.type=0;op.single=1;op.player=uint16_t(id);
            reinterpret_cast<Apply>(baseAddress+applyRva)(kp,out,&op);--budget;p.given.insert(r.id);granted.fetch_add(1);
            logFile->event("root_points_given","\"player\":"+std::to_string(id)+",\"root\":"+std::to_string(r.id)+",\"points\":"+std::to_string(r.points)+
                ",\"value_after\":"+std::to_string(valueOf(e,r.id)));
        }
    }
}
__declspec(noinline) void __fastcall queue(void* k,void* q,void* out){
    originalQueue(k,q,out);
    if(reinterpret_cast<uintptr_t>(_ReturnAddress())!=baseAddress+queueCaller)return;
    const ObserverLastError preserve;
    try{tick(k,out);}
    catch(const std::exception& e){if(failures.fetch_add(1)<5)logFile->event("root_points_failure","\"reason\":"+jsonString(e.what()));}
}
inline void install(){
    {char v[8]{};const auto n=GetEnvironmentVariableA("EVR_ROOT_SYNC_TEST",v,sizeof v);testMode=n==1&&v[0]=='1'?1u:0u;}
    for(auto [rva,pattern]:{std::pair<uintptr_t,const char*>{queueRva,queuePattern},{applyRva,applyPattern},{applyPlayersRva,applyPlayersPattern},{entryRva,entryPattern}}){
        const auto bytes=parsePattern(pattern);
        if(scan(reinterpret_cast<const uint8_t*>(baseAddress+rva),bytes.size(),bytes)!=std::vector<size_t>{0})
            throw std::runtime_error("the game's knowledge code is not as expected at "+std::to_string(rva));}
    if(read<uint8_t>(baseAddress+queueCaller-5)!=0xe8)throw std::runtime_error("the game's knowledge queue call is not as expected");
    require(MH_CreateHook(reinterpret_cast<void*>(baseAddress+queueRva),reinterpret_cast<void*>(&queue),reinterpret_cast<void**>(&originalQueue)),"root points hook");
    require(MH_EnableHook(reinterpret_cast<void*>(baseAddress+queueRva)),"root points hook enable");
    logFile->event("root_points_enabled","\"scan_ms\":"+std::to_string(scanMs)+",\"settle_ms\":"+std::to_string(settleMs)+(testMode?",\"test\":1":""));
}
}
