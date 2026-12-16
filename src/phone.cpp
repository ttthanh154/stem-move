#include "phone.h"
#include "stb_image.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string_view>
#include <thread>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
using Bytes=std::vector<unsigned char>;
using View=std::string_view;

struct Endpoint {
    sockaddr_in address{};
    std::string request;
};

bool number(View s,unsigned& out,int base=10) {
    if(s.empty())return false;
    auto result=std::from_chars(s.data(),s.data()+s.size(),out,base);
    return result.ec==std::errc{} && result.ptr==s.data()+s.size();
}

std::string lower(View s) {
    std::string result(s);
    for(char& c:result) if(c>='A' && c<='Z') c+=('a'-'A');
    return result;
}

// Construct the socket address from the validated octets directly. No DNS,
// proxy, redirects or remembered credentials are involved.
bool parseUrl(View url,Endpoint& endpoint) {
    if(url.size()>2048 || lower(url.substr(0,7))!="http://")return false;
    url.remove_prefix(7);
    for(size_t i=0;i<url.size();i++) {
        unsigned char c=url[i];
        if(c<=32 || c>=127 || c=='#' || c=='@' || c=='\\')return false;
        if(c=='%'){
            unsigned v=0;
            if(i+2>=url.size() || !number(url.substr(i+1,2),v,16) || v<32 || v==127)return false;
            i+=2;
        }
    }
    size_t slash=url.find('/');
    View authority=url.substr(0,slash);
    View target=slash==View::npos?View("/"):url.substr(slash);
    if(target.starts_with("//"))return false;
    size_t colon=authority.find(':');
    View host=authority.substr(0,colon);
    unsigned port=80;
    if(colon!=View::npos && (!number(authority.substr(colon+1),port) || !port || port>65535))return false;
    if(lower(host)=="localhost")host="127.0.0.1";
    uint32_t ip=0;
    for(int i=0;i<4;i++) {
        size_t dot=host.find('.');
        if((dot==View::npos)!=(i==3))return false;
        auto part=host.substr(0,dot);
        unsigned byte=0;
        if((part.size()>1 && part.front()=='0') || !number(part,byte) || byte>255)return false;
        ip=(ip<<8)|byte;
        if(i<3)host.remove_prefix(dot+1);
    }
    if((ip>>24)!=10 && (ip>>20)!=0xac1 && (ip>>16)!=0xc0a8 && ip!=0x7f000001)return false;
    endpoint.address.sin_family=AF_INET;
    endpoint.address.sin_port=htons(static_cast<unsigned short>(port));
    endpoint.address.sin_addr.s_addr=htonl(ip);
    endpoint.request="GET "+std::string(target)+" HTTP/1.1\r\nHost: "+std::string(authority)+
        "\r\nAccept: multipart/x-mixed-replace, image/jpeg\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
    return true;
}

constexpr auto unavailable="Không thể kết nối. Kiểm tra địa chỉ và Wi-Fi trên điện thoại.";
constexpr auto disconnected="Đã mất kết nối với camera điện thoại.";
constexpr auto invalidStream="Đường dẫn này không phát video MJPEG.";
struct Cancelled {};

#ifdef _WIN32
struct Network {
    Network() {
        WSADATA data{};
        if(WSAStartup(MAKEWORD(2,2),&data))throw unavailable;
    }
    ~Network(){WSACleanup();}
};
bool pending() {
    int e=WSAGetLastError();
    return e==WSAEWOULDBLOCK || e==WSAEINPROGRESS || e==WSAEINTR;
}
#else
bool pending(){return errno==EAGAIN || errno==EWOULDBLOCK || errno==EINPROGRESS || errno==EINTR;}
#endif

struct Connection {
#ifdef _WIN32
    Network network;
    SOCKET fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    ~Connection(){if(fd!=INVALID_SOCKET)closesocket(fd);}
#else
    int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    ~Connection(){if(fd>=0)::close(fd);}
#endif
    const std::atomic<bool>& stop;
    Clock::time_point deadline=Clock::now()+4s;
    explicit Connection(const std::atomic<bool>& flag):stop(flag){}

    // Nonblocking sockets plus short waits keep switching cameras responsive,
    // including when a phone goes to sleep during TCP connection setup.
    void wait(bool writing) {
        for(;;) {
            if(stop.load())throw Cancelled{};
            if(Clock::now()>=deadline)
                throw writing?unavailable:"Camera không gửi hình. Kiểm tra đường dẫn MJPEG.";
#ifdef _WIN32
            WSAPOLLFD event{fd,short(writing?POLLWRNORM:POLLRDNORM),0};
            int n=WSAPoll(&event,1,35);
#else
            pollfd event{fd,short(writing?POLLOUT:POLLIN),0};
            int n=::poll(&event,1,35);
#endif
            if(n>0)return;
            if(n<0 && !pending())throw disconnected;
        }
    }

    void start(const Endpoint& endpoint) {
#ifdef _WIN32
        u_long on=1;
        if(fd==INVALID_SOCKET || ioctlsocket(fd,FIONBIO,&on))throw unavailable;
        int length=sizeof(int);
#else
        if(fd<0 || fcntl(fd,F_SETFL,O_NONBLOCK)<0)throw unavailable;
        socklen_t length=sizeof(int);
#endif
        auto p=reinterpret_cast<const sockaddr*>(&endpoint.address);
        if(connect(fd,p,sizeof(endpoint.address))!=0) {
            if(!pending())throw unavailable;
            wait(true);
            int failure=0;
            if(getsockopt(fd,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&failure),&length) || failure)
                throw unavailable;
        }
        View request=endpoint.request;
        while(!request.empty()) {
            wait(true);
#ifdef _WIN32
            int n=send(fd,request.data(),int(request.size()),0);
#else
            int n=int(send(fd,request.data(),request.size(),MSG_NOSIGNAL));
#endif
            if(n<0 && pending())continue;
            if(n<=0)throw unavailable;
            request.remove_prefix(size_t(n));
        }
        deadline=Clock::now()+5s;
    }

    int read(char* data,int length) {
        for(;;) {
            wait(false);
            int n=int(recv(fd,data,length,0));
            if(n<0 && pending())continue;
            if(n<=0)throw disconnected;
            return n;
        }
    }
};

View trim(View s) {
    auto start=s.find_first_not_of(" \t\r");
    if(start==View::npos)return {};
    return s.substr(start,s.find_last_not_of(" \t\r")-start+1);
}

// HTTP and chunk framing can be split anywhere, even between the two bytes
// of a marker. Never allocate according to a server-supplied length.
struct Response {
    enum class State { Headers, Raw, Size, Data, CR, LF };
    State state=State::Headers;
    std::string metadata;
    unsigned remaining=0;

    void headers() {
        std::string text=lower(metadata);
        View h=text;
        auto first=h.find('\n');
        View status=trim(h.substr(0,first));
        if(!status.starts_with("http/1.0 ") && !status.starts_with("http/1.1 "))throw invalidStream;
        if(status.substr(9,3)!="200" || (status.size()>12 && status[12]!=' '))throw invalidStream;
        h.remove_prefix(first+1);
        state=State::Raw;
        while(!h.empty()) {
            auto i=h.find('\n');
            View line=trim(h.substr(0,i));
            if(line.empty())break;
            auto colon=line.find(':');
            if(colon==View::npos)throw invalidStream;
            View key=trim(line.substr(0,colon)),value=trim(line.substr(colon+1));
            if(key=="transfer-encoding") {
                if(value!="chunked")throw invalidStream;
                state=State::Size;
            }
            if(key=="content-encoding" && value!="identity")throw invalidStream;
            if(key=="content-type") {
                View type=trim(value.substr(0,value.find(';')));
                if(type!="multipart/x-mixed-replace" && type!="image/jpeg" &&
                   type!="application/octet-stream" && type!="video/x-motion-jpeg" &&
                   type!="video/mjpeg")throw invalidStream;
            }
            if(i==View::npos)break;
            h.remove_prefix(i+1);
        }
        metadata.clear();
    }

    bool payload(unsigned char c) {
        switch(state) {
        case State::Headers:
            if(metadata.size()>=16384)throw invalidStream;
            metadata+=char(c);
            if(c=='\n' && (metadata.ends_with("\r\n\r\n") || metadata.ends_with("\n\n")))headers();
            break;
        case State::Raw:return true;
        case State::Size:
            if(metadata.size()>=1024)throw invalidStream;
            if(c!='\n')metadata+=char(c);
            else {
                View size=trim(View(metadata).substr(0,metadata.find(';')));
                if(!number(size,remaining,16))throw invalidStream;
                if(!remaining)throw disconnected;
                metadata.clear();
                state=State::Data;
            }
            break;
        case State::Data:
            if(!--remaining)state=State::CR;
            return true;
        case State::CR:
            if(c!='\r')throw invalidStream;
            state=State::LF;
            break;
        case State::LF:
            if(c!='\n')throw invalidStream;
            state=State::Size;
            break;
        }
        return false;
    }
};

// Ignore multipart separator text and skip the length-delimited JPEG
// segments so that thumbnails embedded in EXIF do not split a frame.
struct Jpeg {
    Bytes data;
    unsigned length=0,lengthBytes=0,skip=0;
    bool marker=false;
    bool consume(unsigned char byte) {
        if(data.size()>=4*1024*1024)throw "Khung hình quá lớn. Hãy giảm chất lượng camera.";
        if(!data.empty())data.push_back(byte);
        if(skip){--skip;return false;}
        if(lengthBytes) {
            length=length*256+byte;
            if(!--lengthBytes) {
                if(length<2)throw invalidStream;
                skip=length-2;
            }
            return false;
        }
        if(marker && byte!=255) {
            marker=false;
            if(byte==0xd8)data.assign({0xff,0xd8});
            else if(!data.empty()) {
                if(byte==0xd9)return true;
                if(byte>1 && (byte<0xd0 || byte>0xd7)){lengthBytes=2;length=0;}
            }
        } else marker=(byte==255);
        return false;
    }
};
}

struct Phone::Worker {
    std::atomic<bool> stop{false};
    std::thread thread;
    std::mutex mutex;
    Bytes latest;
    int w=0,h=0;
    const char* failure=nullptr;

    void run(const Endpoint& endpoint) {
        Connection connection(stop);
        connection.start(endpoint);
        Response response;
        Jpeg picture;
        std::array<char,32768> packet;
        Bytes staging;
        while(!stop.load()) {
            int n=connection.read(packet.data(),int(packet.size()));
            for(int i=0;i<n;i++) {
                unsigned char c=static_cast<unsigned char>(packet[i]);
                if(!response.payload(c) || !picture.consume(c))continue;
                if(stop.load())return;
                int x=0,y=0;
                auto& bytes=picture.data;
                if(!stbi_info_from_memory(bytes.data(),int(bytes.size()),&x,&y,nullptr))throw invalidStream;
                if(x<=0 || y<=0 || x>4096 || y>4096 || int64_t(x)*y>2560*1440)
                    throw "Hình quá lớn. Hãy chuyển camera về 720p hoặc 1080p.";
                std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> rgb(
                    stbi_load_from_memory(bytes.data(),int(bytes.size()),&x,&y,nullptr,3),stbi_image_free);
                if(!rgb)throw invalidStream;
                bytes.clear();
                staging.assign(rgb.get(),rgb.get()+3*x*y);
                {
                    std::lock_guard lock(mutex);
                    latest.swap(staging);
                    w=x;
                    h=y;
                }
                connection.deadline=Clock::now()+5s;
            }
        }
    }
};

Phone::Phone()=default;
Phone::~Phone(){close();}

bool Phone::open(const std::string& url) {
    close();
    error.clear();
    Endpoint endpoint;
    if(!parseUrl(url,endpoint)) {
        error="Nhập địa chỉ HTTP trong mạng nội bộ, ví dụ http://192.168.1.15:8080/video";
        return false;
    }
    try {
        worker=std::make_unique<Worker>();
        worker->thread=std::thread([w=worker.get(),endpoint=std::move(endpoint)]{
            const char* reason=nullptr;
            try { w->run(endpoint); }
            catch(Cancelled&) { return; }
            catch(const char* message){reason=message;}
            catch(...){reason="Không thể đọc hình từ điện thoại.";}
            std::lock_guard lock(w->mutex);
            w->failure=reason;
        });
    } catch(...) {
        worker.reset();
        error="Không thể khởi động camera điện thoại.";
        return false;
    }
    return true;
}

bool Phone::poll(Bytes& rgb,int& width,int& height) {
    if(!worker)return false;
    std::lock_guard lock(worker->mutex);
    if(!worker->w) {
        if(worker->failure)error=worker->failure;
        return false;
    }
    rgb.swap(worker->latest);
    width=worker->w;
    height=worker->h;
    worker->w=0;
    return true;
}

void Phone::close() {
    if(!worker)return;
    worker->stop.store(true);
    if(worker->thread.joinable())worker->thread.join();
    worker.reset();
}
