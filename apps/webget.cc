#include "socket.hh"

#include <cstdlib>
#include <iostream>
#include <span>
#include <string>

using namespace std;

void get_URL( const string& host, const string& path )
{

    TCPSocket socket;
    socket.connect(Address(host, "http"));  

    string request = "GET " + path + " HTTP/1.1\r\n"; 
    request += "Host: " + host + "\r\n";              // 主机头
    request += "Connection: close\r\n";               // 告诉服务器发送完数据就关闭连接
    request += "\r\n";                                // 空行表示请求结束

    //发送请求给服务器
    socket.write(request);
    // 读取服务器返回的所有数据，并输出到cout
    string response;
    while (!socket.eof()) {  // 循环读取直到连接关闭
        string buffer;
        socket.read(buffer);  // 读取数据到缓冲区
        response += buffer;   // 拼接缓冲区内容
    }

    cout << response;
    // 关闭连接
    socket.close();
}
int main( int argc, char* argv[] )
{
  try {
    if ( argc <= 0 ) {
      abort(); // For sticklers: don't try to access argv[0] if argc <= 0.
    }

    auto args = span( argv, argc );

    // The program takes two command-line arguments: the hostname and "path" part of the URL.
    // Print the usage message unless there are these two arguments (plus the program name
    // itself, so arg count = 3 in total).
    if ( argc != 3 ) {
      cerr << "Usage: " << args.front() << " HOST PATH\n";
      cerr << "\tExample: " << args.front() << " stanford.edu /class/cs144\n";
      return EXIT_FAILURE;
    }

    // Get the command-line arguments.
    const string host { args[1] };
    const string path { args[2] };

    // Call the student-written function.
    get_URL( host, path );
  } catch ( const exception& e ) {
    cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
