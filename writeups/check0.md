Checkpoint 0 Writeup
====================

My name: [唐思思]

My StudentID: [23302010084]

I would like to credit/thank these classmates for their help: [list studentIids here]

This lab took me about [3] hours to do. I [did] attend the lab session.

My secret code from section 2.1 was: [229389]

I was surprised by or edified to learn that: [我发现现代 C++ 的内存管理方式非常安全，几乎不需要手动释放资源。
比如通过 RAII机制，很多资源在对象析构时就能自动清理。我还真正理解了 std::string_view 的作用，它可以高效地读取字符串内容而不需要拷贝数据。]

Describe ByteStream implementation. 
[我在 ByteStream 的实现中，使用了一个 std::string 作为内部缓冲区。
写入（Writer）时会往这个字符串末尾追加数据，读取（Reader）时用 peek() 返回一个 std::string_view 来查看当前内容，然后用 pop() 删除前面的字节。
主要数据结构：
std::string buffer_：用来保存还没读完的字节。
uint64_t bytes_pushed_ / bytes_popped_：统计累计写入和读取的字节数。
bool is_closed_：标记写入是否结束。
一开始我用了 std::deque<char> 作为缓冲区，但后来发现 std::deque 的内存不是连续的，string_view 指向它时会崩溃。
改成 std::string 以后内存是连续的，测试也不再报 AddressSanitizer 错误。
优点：实现简单，代码清晰，不需要自己管理内存。
缺点：调用 erase(0, n) 删除前 n 个字节时是 O(n) 的，会有一定性能开销。如果数据量非常大，可以改成“环形缓冲”来优化效率。
性能表现：所有测试（包括性能测试 check0）都通过了，速度达到了 0.1 Gbit/s 以上。]

- Optional: I had unexpected difficulty with: [一开始使用 deque 时一直报 “AddressSanitizer: DEADLYSIGNAL”，后来查到原因是 string_view 指向了非连续内存。
另外一开始编译也出错，因为 GCC 11.4 不支持 constexpr std::string，升级到 GCC 13 后才解决。]

- Optional: I think you could make this lab better by: [describe]

- Optional: I'm not sure about: [不确定使用 erase(0, n) 的做法在性能上是否完全合理，不过从实验要求来看性能已经够用了]

- Optional: I contributed a new test case that catches a plausible bug
  not otherwise caught: [provide Pull Request URL]
