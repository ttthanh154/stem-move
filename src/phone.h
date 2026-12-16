#pragma once

#include <memory>
#include <string>
#include <vector>

// Private-LAN HTTP MJPEG input. Only call this interface on the main thread.
class Phone {
    struct Worker;
    std::unique_ptr<Worker> worker;
public:
    Phone();
    ~Phone();
    Phone(const Phone&)=delete;
    Phone& operator=(const Phone&)=delete;

    // True means the URL was accepted and connection has started. poll()
    // publishes connection errors without waiting for a network operation.
    bool open(const std::string& url);
    bool poll(std::vector<unsigned char>& rgb,int& width,int& height);
    void close();
    std::string error;
};
