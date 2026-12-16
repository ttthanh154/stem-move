#include "tracker.h"
void Tracker::stop() {
    if(!worker.joinable())return;
    {
        std::lock_guard lock(mutex);
        stopping=true;
    }
    cv.notify_one();
    worker.join();
    std::vector<unsigned char>().swap(pending);
}
void Tracker::start(const std::filesystem::path& assets) {
    stop();
    submitted=completed=0;
    stopping=false;
    error.clear();
    worker=std::thread([this,assets] {
        try {
            Detector detector;
            std::string problem;
            if(!detector.init(assets,problem)) {
                std::lock_guard lock(mutex);
                error=problem;
                return;
            }
            std::vector<unsigned char> input;
            for(;;) {
                std::unique_lock lock(mutex);
                cv.wait(lock,[&]{return stopping || submitted;});
                if(stopping) break;
                pending.swap(input);
                int width=w,height=h;
                Uint64 stamp=submitted;
                submitted=0;
                lock.unlock();
                auto person=detector.detect(input.data(),width,height);
                lock.lock();
                completed=stamp;
                result=person;
            }
        } catch(...) {
            std::lock_guard lock(mutex);
            error="Không chạy được mô hình nhận diện. Hãy kiểm tra bộ cài.";
        }
    });
}
void Tracker::push(std::vector<unsigned char>& rgb,int width,int height) {
    {
        std::lock_guard lock(mutex);
        rgb.swap(pending);
        w=width;h=height;
        submitted=SDL_GetTicksNS();
    }
    cv.notify_one();
}
bool Tracker::read(Detection& person,std::string& problem,Uint64& stamp) {
    std::lock_guard lock(mutex);
    problem=error;
    if(!completed)return false;
    person=result;stamp=completed;
    completed=0;
    return true;
}
