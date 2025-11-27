#include "reassembler.hh"
#include <map>
#include <string>
#include <vector>
#include <algorithm>

using namespace std;

// ---------- 工具函数：从已有段中扣掉重叠 ----------
static vector<pair<uint64_t,uint64_t>>
subtract_overlaps(const map<uint64_t,string>& segs, uint64_t L, uint64_t R)
{
  vector<pair<uint64_t,uint64_t>> keep;
  if (L >= R) return keep;
  keep.emplace_back(L,R);

  auto it = segs.lower_bound(L);
  if (it != segs.begin()) --it;

  for (; it != segs.end(); ++it) {
    uint64_t s = it->first;
    uint64_t e = s + it->second.size();
    if (s >= R) break;

    vector<pair<uint64_t,uint64_t>> next;
    for (auto [a,b] : keep) {
      if (b <= s || a >= e) next.emplace_back(a,b);
      else {
        if (a < s) next.emplace_back(a,s);
        if (b > e) next.emplace_back(e,b);
      }
    }
    keep.swap(next);
    if (keep.empty()) break;
  }
  return keep;
}

void Reassembler::insert(uint64_t first_index, string data, bool is_last_substring)
{
  // EOF 标记
  if (is_last_substring) {
    _eof_seen  = true;
    _eof_index = first_index + data.size();
  }

  // 丢弃完全过期
  if (first_index + data.size() <= _next_index) {
    if (_eof_seen && _next_index == _eof_index) _output.writer().close();
    return;
  }

  // 前缀裁掉
  if (first_index < _next_index) {
    size_t trim = static_cast<size_t>(_next_index - first_index);
    data.erase(0, trim);
    first_index = _next_index;
  }

  // 按容量截断
  size_t cap = _output.writer().available_capacity();   // 改名 remaining_capacity() 如果需要
  uint64_t limit = _next_index + cap;
  if (first_index >= limit) {
    if (_eof_seen && _next_index == _eof_index) _output.writer().close();
    return;
  }
  if (first_index + data.size() > limit) {
    data.resize(static_cast<size_t>(limit - first_index));
  }

  if (!data.empty()) {
    uint64_t L = first_index, R = first_index + data.size();
    auto pieces = subtract_overlaps(_segments, L, R);

    for (auto [a,b] : pieces) {
      size_t off = static_cast<size_t>(a - L);
      size_t len = static_cast<size_t>(b - a);
      string piece = data.substr(off, len);

      auto it = _segments.lower_bound(a);
      if (it != _segments.begin()) {
        auto pit = prev(it);
        uint64_t ps = pit->first;
        uint64_t pe = ps + pit->second.size();
        if (pe == a) {
          pit->second += piece;
          _unassembled_bytes += len;
          auto nxt = next(pit);
          if (nxt != _segments.end()) {
            uint64_t ns = nxt->first;
            if (ps + pit->second.size() == ns) {
              pit->second += nxt->second;
              _segments.erase(nxt);
            }
          }
          continue;
        }
      }

      auto inserted = _segments.emplace(a, move(piece)).first;
      _unassembled_bytes += len;

      auto nxt = next(inserted);
      if (nxt != _segments.end()) {
        uint64_t ns = nxt->first;
        if (a + inserted->second.size() == ns) {
          inserted->second += nxt->second;
          _segments.erase(nxt);
        }
      }
    }
  }

  // 写出连续数据
  while (true) {
    auto it = _segments.find(_next_index);
    if (it == _segments.end()) break;

    size_t can = _output.writer().available_capacity();
    if (can == 0) break;

    size_t len = min(can, it->second.size());
    _output.writer().push(it->second.substr(0, len));   // 改成 write() 若接口不同
    _next_index += len;

    if (len == it->second.size()) {
      _unassembled_bytes -= it->second.size();
      _segments.erase(it);
    } else {
      string rest = it->second.substr(len);
      _unassembled_bytes -= len;
      _segments.erase(it);
      _segments.emplace(_next_index, move(rest));
      break;
    }
  }

  // EOF 结束
  if (_eof_seen && _next_index == _eof_index) {
    _output.writer().close();
  }
}

uint64_t Reassembler::bytes_pending() const
{
  return _unassembled_bytes;
}

