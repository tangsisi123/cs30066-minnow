#include "byte_stream.hh"

using namespace std;

ByteStream::ByteStream( uint64_t capacity ) : capacity_( capacity ), buffer_() {}

bool Writer::is_closed() const
{
  return is_closed_;  // 返回关闭状态
}

void Writer::push( string data )
{
  const uint64_t n = min<uint64_t>( data.size(), available_capacity() );
  if ( n == 0 ) return;

  buffer_.append( data.data(), n );  // 连续追加
  bytes_pushed_ += n;
}

void Writer::close()
{
  is_closed_ = true;  // 标记写入关闭
}

uint64_t Writer::available_capacity() const
{
  return capacity_ - buffer_.size();  // 总容量 - 已缓冲的字节数
}

uint64_t Writer::bytes_pushed() const
{
  return bytes_pushed_;
}

bool Reader::is_finished() const
{
  return is_closed_ && buffer_.empty();  // 写入关闭且没数据了
}

uint64_t Reader::bytes_popped() const
{
  return bytes_popped_;
}

string_view Reader::peek() const
{
  return string_view( buffer_.data(), buffer_.size() );
}

void Reader::pop( uint64_t len )
{
  if ( buffer_.empty() || len == 0 ) return;
  const uint64_t n = min<uint64_t>( len, buffer_.size() );

  buffer_.erase( 0, n );  // 从头丢弃 n 个字节
  bytes_popped_ += n;
}

uint64_t Reader::bytes_buffered() const
{
   return buffer_.size();  // 缓冲区大小即当前缓冲的字节数
}

