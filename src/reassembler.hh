#pragma once

#include "byte_stream.hh"
#include <map>
#include <string>


class Reassembler
{
public:
  // Construct Reassembler to write into given ByteStream.
  explicit Reassembler( ByteStream&& output )
  : _output( std::move(output) ),
    _next_index( 0 ),
    _segments(),                // 明确默认构造
    _unassembled_bytes( 0 ),
    _eof_seen( false ),
    _eof_index( 0 ) {}

  /*
   * Insert a new substring to be reassembled into a ByteStream.
   *   `first_index`: the index of the first byte of the substring
   *   `data`: the substring itself
   *   `is_last_substring`: this substring represents the end of the stream
   *   `output`: a mutable reference to the Writer
   *
   * The Reassembler's job is to reassemble the indexed substrings (possibly out-of-order
   * and possibly overlapping) back into the original ByteStream. As soon as the Reassembler
   * learns the next byte in the stream, it should write it to the output.
   *
   * If the Reassembler learns about bytes that fit within the stream's available capacity
   * but can't yet be written (because earlier bytes remain unknown), it should store them
   * internally until the gaps are filled in.
   *
   * The Reassembler should discard any bytes that lie beyond the stream's available capacity
   * (i.e., bytes that couldn't be written even if earlier gaps get filled in).
   *
   * The Reassembler should close the stream after writing the last byte.
   */
  void insert( uint64_t first_index, std::string data, bool is_last_substring );

  // How many bytes are stored in the Reassembler itself?
  uint64_t bytes_pending() const;

  // Access output stream reader
  Reader& reader() { return _output.reader(); }
  const Reader& reader() const { return _output.reader(); }

  // Access output stream writer, but const-only (can't write from outside)
  const Writer& writer() const { return _output.writer(); }

private:
  ByteStream _output; // the Reassembler writes to this ByteStream
  uint64_t _next_index {0};                         // 下一个要写入到 ByteStream 的索引
  std::map<uint64_t, std::string> _segments;        // 未拼接的片段：起点 -> 内容（不重叠、去重后）
  uint64_t _unassembled_bytes {0};                  // _segments 中所有字节总数（去重后）
  bool _eof_seen {false};                           // 是否收到最后一段
  uint64_t _eof_index {0};                          // EOF 的位置：最后一个字节之后的索引（[0, eof_index) 为完整流）
};
