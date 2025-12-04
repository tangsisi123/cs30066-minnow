#include "wrapping_integers.hh"

using namespace std;

Wrap32 Wrap32::wrap( uint64_t n, Wrap32 zero_point )
{
    return Wrap32{ zero_point.raw_value_ + static_cast<uint32_t>(n) };
}

uint64_t Wrap32::unwrap( Wrap32 zero_point, uint64_t checkpoint ) const
{
    const uint64_t MOD = 1ULL << 32;

    // 1. 计算低 32 位的偏移：当前 seq 相对于 isn 的差
    uint32_t seq = raw_value_;                 // 当前 Wrap32 的值
    uint32_t isn = zero_point.raw_value_;      // ISN
    uint32_t offset = seq - isn;              // 在 uint32 下自动取模

    // 2. 把 checkpoint 的高 32 位拿出来，加上 offset 得到初始候选值
    uint64_t high = checkpoint & ~(MOD - 1);  // 清掉低 32 位
    uint64_t candidate = high + offset;

    // 3. 如果 candidate 离 checkpoint 太远，就在上下两圈之间微调
    if ( candidate + MOD / 2 < checkpoint ) {
        // candidate 在 checkpoint 左边太远 → 往右移一圈
        candidate += MOD;
    } else if ( candidate >= MOD && candidate - MOD / 2 > checkpoint ) {
        // candidate 在 checkpoint 右边太远 → 往左移一圈
        candidate -= MOD;
    }

    return candidate;
}


