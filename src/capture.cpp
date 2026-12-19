#include "app.h"
#include <cmath>

void App::refresh() {
    // SDL assigns new instance IDs on replug. Preserve an exact device if
    // possible, and only fall back to its saved name when the ID changed.
    auto old=selected<int(cameras.size())?cameras[selected].id:SDL_CameraID{};
    cameras=webcam.list();
    selected=0;
    bool named=false;
    for(int i=0;i<int(cameras.size());i++) {
        if(cameras[i].name!=options.camera)continue;
        if(cameras[i].id==old){selected=i;break;}
        if(!named){selected=i;named=true;}
    }
}
void App::connect(bool testOnly,bool simulate,bool resumeRound) {
    disconnect();
    preview=testOnly;demo=simulate;resuming=resumeRound;
    fault.clear();toast=0;
    if(!resuming)beginQuiz();
    if(!demo) {
        if(options.phone) {
            if(!phone.open(options.endpoint)) {failure(phone.error);return;}
        } else {
            refresh();
            if(cameras.empty()){failure(webcam.error);return;}
            if(!options.camera.empty() && cameras[selected].name!=options.camera) {
                failure("Camera đã chọn không còn kết nối. Hãy chọn lại trong Cài đặt.");return;
            }
            if(!webcam.open(cameras[selected].id)) {failure(webcam.error);return;}
            options.camera=cameras[selected].name;
        }
        try {tracker.start(assets);}
        catch(...){failure("Không khởi động được bộ nhận diện.");return;}
    } else demoGoal=demoX=.5f;
    frameStamp=lastFound=lastRun=0;
    started=SDL_GetTicksNS();
    panel=preview?Panel::Preview:Panel::Play;
    online=true;person={};
    sound(Sound::Select);
}
void App::disconnect() {
    online=false;
    tracker.stop();webcam.close();phone.close();
    // Button actions may close a stream with an image still queued for this frame.
    if(cameraTexture){if(retired) SDL_DestroyTexture(retired);retired=cameraTexture;cameraTexture=nullptr;}
    std::vector<unsigned char>().swap(frameBytes);
    frameWidth=frameHeight=0;person={};
}
void App::failure(string detail) {
    if(online && panel==Panel::Play){resuming=true;game.cancelHold();}
    disconnect();
    panel=Panel::Fault;fault=std::move(detail);
}
void App::showFrame(const unsigned char* bytes,int w,int h) {
    if(!cameraTexture || w!=frameWidth || h!=frameHeight) {
        if(cameraTexture)SDL_DestroyTexture(cameraTexture);
        cameraTexture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGB24,SDL_TEXTUREACCESS_STREAMING,w,h);
        frameWidth=w;frameHeight=h;person={};
    }
    if(!cameraTexture || !SDL_UpdateTexture(cameraTexture,nullptr,bytes,w*3)) {
        failure("Không hiển thị được camera. Hãy giảm độ phân giải nguồn phát.");return;
    }
    frameStamp=SDL_GetTicksNS();
}
void App::choosePlayer(float x,float y) {
    tracker.select(x,y);
    person={};person.tracking=Tracking::Acquiring;
    game.cancelHold();
}
void App::observe(const Detection& incoming,bool mirrored) {
    if(!incoming.found()) {person={};person.tracking=incoming.tracking;return;}
    auto p=incoming;
    p.mirrored=mirrored;
    if(mirrored)p.x=1-p.x;
    if(person.found() && person.mirrored==mirrored) {
        // Smooth stationary jitter without lagging behind big sideways steps.
        float dx=p.x-person.x;
        float k=std::abs(dx)>.06f?.9f:.4f;
        p.x=std::abs(dx)<.003f?person.x:person.x+dx*k;
        p.y=person.y+(p.y-person.y)*.34f;
        p.w=person.w+(p.w-person.w)*.31f;
        p.h=person.h+(p.h-person.h)*.31f;
    }
    person=p;
}
bool App::cameraTick(float dt) {
    if(!online)return false;
    if(demo) {
        demoX+=(demoGoal-demoX)*(-std::expm1(-11.f*dt));
        person={demoX,.52f,.25f,.52f,1};
        person.simulated=true;
        return true;
    }
    int width=0,height=0;
    bool frame=options.phone?phone.poll(frameBytes,width,height):webcam.poll(frameBytes,width,height);
    const auto& problem=options.phone?phone.error:webcam.error;
    if(!problem.empty()){failure(problem);return false;}
    if(frame) {
        frameStamp=SDL_GetTicksNS();
        // During model startup and on underpowered machines keep showing
        // the raw feed. Never apply an old contour to these newer pixels.
        if(!lastFound || frameStamp-lastFound>SDL_MS_TO_NS(370)) {
            showFrame(frameBytes.data(),width,height);
            if(!online)return false;
            person={};
        }
        if(frameStamp-lastRun>=SDL_MS_TO_NS(30)) {
            lastRun=frameStamp;
            tracker.push(frameBytes,width,height);
        }
    }
    Uint64 stamp=0;
    string error;
    Detection current;
    bool fresh=tracker.read(current,error,stamp,frameBytes,width,height);
    if(!error.empty()) {failure(error);return false;}
    Uint64 now=SDL_GetTicksNS();
    if(fresh && now-stamp<SDL_MS_TO_NS(370)) {
        // The disconnect watchdog measures capture time, not inference time.
        auto received=frameStamp;
        showFrame(frameBytes.data(),width,height);
        if(!online)return false;
        frameStamp=received;
        observe(current,options.mirror);
        lastFound=stamp;
    } else fresh=false;
    if(!lastFound || now-lastFound>SDL_MS_TO_NS(370)) person={};
    if(frameStamp && now-frameStamp>SDL_SECONDS_TO_NS(3)) {
        failure("Camera ngừng gửi hình. Hãy kiểm tra kết nối và thử lại.");return false;
    }
    if(!frameStamp && now-started>SDL_SECONDS_TO_NS(15)){
        failure("Chưa nhận được hình ảnh. Hãy kiểm tra quyền camera và nguồn phát.");return false;
    }
    return fresh;
}
void App::playTick(float dt,bool fresh) {
    if(resuming) {
        if(!fresh || playerLane(person)<0)return;
        resuming=false;
        if(game.phase==Phase::Question)game.rearm(person);
    }
    // Pause the question clock during an actual interruption of the feed.
    if(!demo && frameStamp && SDL_GetTicksNS()-frameStamp>SDL_MS_TO_NS(470)) {
        game.cancelHold();return;
    }
    auto state=game.phase;
    int last=game.zone,tick=int(std::ceil(game.remaining)),beat=int(game.time);
    game.update(dt,person,fresh);
    if(game.phase==Phase::End) {
        rememberQuestions();
        panel=Panel::Result;disconnect();sound(Sound::Win);
    } else if(game.phase==Phase::Reveal && state!=Phase::Reveal) {
        sound(game.correct()?Sound::Right:Sound::Wrong,game.choice<0?1:game.choice);
    } else if(game.phase==Phase::Countdown && (state!=game.phase || int(game.time)!=beat)) {
        // Choose a side once so the number stays still as the player moves.
        if(state!=game.phase)countdownX=person.x>=.5f?283.f:1317.f;
        sound(Sound::Count);
    } else if(game.phase==Phase::Question) {
        if(state!=game.phase)sound(Sound::Go);
        else if(game.zone>=0 && game.zone!=last)sound(Sound::Zone,game.zone);
        else if(game.remaining<=3 && tick!=int(std::ceil(game.remaining)))sound(Sound::Tick);
    }
}
