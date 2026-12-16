// Standalone loopback client. Run with python3 tests/phone.py.
#include "phone.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb_image.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

using namespace std::chrono_literals;
int main(int argc,char** argv) {
    assert(argc==2);
    const std::string url=argv[1];
    Phone p;
    for(auto blocked:{"https://192.168.1.1/video","http://user:pw@127.0.0.1/",
                     "http://example.org/","http://169.254.169.254/","http://172.32.0.1/",
                     "http://10.0.0.256/","http://192.168.1.01/","http://10.0.1.2:65536/",
                     "http://127.0.0.1:0/","http://10.0.1.2/\r\nX-Test: test",
                     "http://192.168.1.5/%0d%0Atest","http://127.0.0.1//otherhost/"})
        assert(!p.open(blocked) && !p.error.empty());

    int width=0,height=0;
    std::vector<unsigned char> pixels;
    auto next=[&](){
        auto limit=std::chrono::steady_clock::now()+7s;
        while(std::chrono::steady_clock::now()<limit && p.error.empty()){
            if(p.poll(pixels,width,height))return true;
            std::this_thread::sleep_for(2ms);
        }
        assert(!p.error.empty());
        return false;
    };
    for(auto path:{"/plain","/chunked"}) {
        assert(p.open(url+path) && p.error.empty());
        for(int i=0;i<2;i++) {
            assert(next());
            assert(width==32 && height==16 && pixels.size()==32*16*3);
            assert(pixels[0]>230 && pixels[2]<30);
            assert(pixels[93]<30 && pixels[95]>230);
            assert(!p.poll(pixels,width,height));
        }
        assert(!next());
        p.close();
    }
    for(auto path:{"/redirect","/html","/bad-chunk","/oversize","/headers"}) {
        assert(p.open(url+path));
        assert(!next());
    }
    assert(p.open(url+"/stall"));
    std::this_thread::sleep_for(80ms);
    auto start=std::chrono::steady_clock::now();
    p.close();
    auto elapsed=std::chrono::steady_clock::now()-start;
    assert(elapsed<250ms);
    p.close();
    std::cout<<"MJPEG and URL checks passed. Stalled stream closed in "
             <<std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()<<" ms.\n";
}
