#pragma once
#include <algorithm>
#include <cstdint>

namespace myxmr {
struct mempool_page { uint64_t limit, start, end; };
inline mempool_page bounded_mempool_page(uint64_t count,uint64_t page,uint64_t requested) {
    const auto limit=std::max<uint64_t>(1,std::min<uint64_t>(requested,100));
    const auto start=page>count/limit ? count : std::min(count,page*limit);
    return {limit,start,start+std::min(limit,count-start)};
}
}
