#include "tcp_receiver.hh"

using namespace std;

void TCPReceiver::receive( TCPSenderMessage message )
{
    // 处理 RST：只记录标志，不去改 Writer
    if ( message.RST ) {
        rst_ = true;
        auto &w = const_cast<Writer &>( reassembler_.writer() );
        w.set_error();
        return;
    }

    if ( message.SYN && !isn_.has_value() ) {
        isn_ = message.seqno;
    }

    if ( !isn_.has_value() ) {
        return;
    }

    uint64_t abs_seq = message.seqno.unwrap( *isn_, reassembler_.writer().bytes_pushed() + 1 );
    if ( message.SYN ) {
        abs_seq += 1;
    }

    uint64_t stream_index = abs_seq - 1;

    reassembler_.insert( stream_index, message.payload, message.FIN );
}



TCPReceiverMessage TCPReceiver::send() const
{
    TCPReceiverMessage msg;

    // 1. RST 标志直接照抄我们记录的状态
    msg.RST = rst_ || writer().has_error();

    // 2. 设置 window_size：等于 ByteStream 剩余容量，最大 65535
    uint64_t cap = writer().available_capacity();
    if ( cap > UINT16_MAX ) {
        cap = UINT16_MAX;
    }
    msg.window_size = static_cast<uint16_t>( cap );

    // 3. 如果还没收到 SYN，就没有 ackno
    if ( !isn_.has_value() ) {
        msg.ackno = std::nullopt;
        return msg;
    }

    // 4. 已经收到 SYN：计算绝对 ack 序号
    //
    // bytes = 已经成功写入 ByteStream 的字节数
    uint64_t bytes = writer().bytes_pushed();

    // 绝对 ack 从 SYN 之后开始，所以先 +1（为 SYN）
    uint64_t abs_ack = 1 + bytes;

    // 如果 ByteStream 已经结束（FIN 收到且组装完成），再 +1 给 FIN
    if ( writer().is_closed() ) {
        abs_ack += 1;
    }

    // 5. 把绝对 ack 转换成 Wrap32
    msg.ackno = Wrap32::wrap( abs_ack, *isn_ );

    return msg;
}


