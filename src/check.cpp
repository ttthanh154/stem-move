#include "app.h"
#include "stb_image.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstring>

namespace {
// QA only. Replay a local RGB24 recording through the real detector,
// quiz and renderer, with an independent timeline for audio/video capture.
int recording(App& a,Detector& detector,const fs::path& path,const char* input){
    std::ifstream video(input,std::ios::binary);
    if(!video)throw std::runtime_error("Video unavailable");
    SDL_SetWindowSize(a.win,1280,720);
    a.options.mirror=false;
    a.options.count=2;a.options.hold=1;
    a.deck={a.sample[1],a.sample[0]};
    a.movieFrame=0;
    auto render=[&](){
        auto name=std::to_string(10000+a.movieFrame)+".bmp";
        a.frame(storage::utf8(path/name).c_str());++a.movieFrame;
    };
    for(int i=0;i<56;i++){a.update(1.f/30);render();}
    a.sound(Sound::Select);
    a.panel=Panel::Play;a.online=true;
    a.game.begin(a.deck,a.options);
    std::vector<unsigned char> rgbFrame(960*540*3);
    for(int i=0;video.read(reinterpret_cast<char*>(rgbFrame.data()),rgbFrame.size());++i) {
        auto& g=a.game;
        a.clock+=1.f/30;a.sceneAge+=1.f/30;
        a.showFrame(rgbFrame.data(),960,540);
        if(i%2==0)a.observe(detector.detect(rgbFrame.data(),960,540),false);
        auto old=g.phase;
        a.playTick(1.f/30,i%2==0);
        if(a.panel==Panel::Fault)throw std::runtime_error(a.fault);
        if(old!=g.phase || i%15==0)std::cout<<i<<" x="<<a.person.x<<" phase="<<int(g.phase)
            <<" hold="<<g.progress<<" answer="<<g.choice<<" score="<<g.points<<std::endl;
        render();
        if(a.panel==Panel::Result)break;
    }
    if(a.panel!=Panel::Result)throw std::runtime_error("Not enough input for two rounds");
    for(int i=0;i<75;++i){a.update(1.f/30);render();}
    // Video attribution shown only for this QA recording.
    a.fault="credits";
    for(int i=0;i<105;++i){a.update(1.f/30);render();}
    a.mix.resize(2*(size_t(a.movieFrame)*32000/30));
    std::ofstream audio(path/"demo.f32",std::ios::binary);
    audio.write(reinterpret_cast<const char*>(a.mix.data()),a.mix.size()*sizeof(float));
    if(!audio)throw std::runtime_error("Audio write failed");
    fs::remove(a.home);return 0;
}
}

int App::runTests(const fs::path& path) {
    if(!path.empty()) fs::create_directories(path);
    int checks=0;
    auto check=[&](bool pass,const char* msg){
        if(!pass)throw std::runtime_error(msg);
        ++checks;
    };
    auto snap=[&](string name) {
        // Inspect settled controls, not the first frame of a scene fade.
        lastScene=panel;sceneAge=.7f;
        bool inspect=panel==Panel::Home;
        if(path.empty())frame(nullptr,inspect);
        else frame(storage::utf8(path/(name+".bmp")).c_str(),inspect);
        if(inspect)++checks;
    };
    auto key=[&](SDL_Keycode k) {
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=k;event(e);
    };
    SDL_SetWindowSize(win,1600,900);
    auto& io=ImGui::GetIO();
    auto click=[&](float x,float y){
        io.AddMousePosEvent(x,y);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
    };
    check(sample.size()==10 && deck==sample,"Sample");
    Detector detector;
    string error;
    if(!detector.init(assets,error))throw std::runtime_error(error);
    if(auto input=SDL_getenv("STEM_MOVIE");input && !path.empty())
        return recording(*this,detector,path,input);
    frame();snap("home");
    click(1417,66);check(!options.audio,"Quick mute");
    click(1417,66);check(options.audio,"Quick audio restore");
    auto blank=std::vector<unsigned char>(640*480*3);
    check(detector.detect(blank.data(),640,480).confidence==0,"Blank detection");
    if(auto pathToPhoto=SDL_getenv("STEM_POSE_TEST")) {
        size_t bytes=0;
        auto file=static_cast<unsigned char*>(SDL_LoadFile(pathToPhoto,&bytes));
        int w=0,h=0;
        std::unique_ptr<unsigned char,decltype(&stbi_image_free)> data(
            file?stbi_load_from_memory(file,int(bytes),&w,&h,nullptr,3):nullptr,stbi_image_free);
        SDL_free(file);
        check(data && h>0 && w>0 && h<=4096 && w<=4096,"Pose fixture");
        // A single centered standing photo supplies three real model inputs.
        // Translate horizontally only, leaving head and both feet intact.
        int cols=(h*16+4)/9;
        std::vector<unsigned char> pixels(size_t(cols)*h*3);
        auto position=[&](int lane){
            int offset=int(cols*(.19f+.31f*lane))-w/2;
            int x0=std::max(offset,0),x1=std::min(cols,offset+w);
            for(int y=0;y<h;++y) {
                auto row=&pixels[y*cols*3];
                auto source=data.get()+y*w*3;
                std::memcpy(row+x0*3,source+(x0-offset)*3,(x1-x0)*3);
                for(int x=0;x<x0;x++)std::memcpy(row+x*3,source,3);
                for(int x=x1;x<cols;x++)std::memcpy(row+x*3,source+(w-1)*3,3);
            }
            showFrame(pixels.data(),cols,h);
        };
        std::array<Detection,3> poses;
        for(int lane=0;lane<3;lane++){
            panel=Panel::Preview;preview=online=true;demo=false;
            position(lane);
            auto& d=poses[lane];
            d=detector.detect(pixels.data(),cols,h);
            std::cout<<"Pose "<<letters[lane]<<" confidence="<<d.confidence
                     <<" feet=("<<footX(d)<<","<<footY(d)<<") stance="<<int(stance(d))<<std::endl;
            check(d.pose && stance(d)==Stance::Ready && footLane(d)==lane,"Full standing photo lane");
            person={};observe(d,true);
            check(person.mirrored && footLane(person)==2-lane,"Mirrored foot lane");
            snap("mirror"+std::to_string(lane));
        }
        // The first question starts from the neighbouring lane. Only camera
        // detections feed the hold timer; no manual override of game.armed.
        panel=Panel::Play;preview=false;options.mirror=false;
        for(int lane=0;lane<3;lane++) {
            position(lane);
            person={};observe(poses[lane],false);
            game.begin(deck,options);
            game.order.front()={"Thủ đô của Việt Nam là?",{"Hà Nội","Đà Nẵng","TP. Hồ Chí Minh"},0};
            game.next(poses[lane==1?0:1]);
            for(int i=0;i<19;i++)game.update(1.f/30,person,true);
            check(game.zone==lane && game.hold==2 && game.progress>0 && game.progress<.5f
                  && std::ceil(game.remaining)==15,"Live HUD early hold");
            snap(string("standing")+letters[lane]);
            if(lane==1) {
                snap("live");
                for(int i=0;i<35;i++)game.update(1.f/30,person,true);
                check(game.phase==Phase::Question && game.zone==1 && game.progress>.65f,"Live B late hold");
                showFrame(pixels.data(),cols,h);
                snap("standingB-late");
            }
        }
        click(1540,42);check(panel==Panel::Pause && !cameraTexture,"Release during paint");
        options.mirror=true;showMenu();
    }

    // Synthetic landmark observations exercise exactly the same rules as the
    // real camera, including the head-to-foot and two-foot motion checks.
    auto pose=[](float x,float spread=.035f) {
        auto p=std::make_shared<Pose>();
        p->joints[0]={x,.22f,.95f};
        for(int side=0;side<2;side++) {
            float foot=x+(side?-spread:spread);
            p->joints[11+side]={foot,.32f,.95f};
            p->joints[23+side]={foot,.55f,.95f};
            p->joints[25+side]={foot,.70f,.95f};
            p->joints[27+side]={foot,.85f,.95f};
            p->joints[29+side]={foot,.88f,.95f};
            p->joints[31+side]={foot,.89f,.95f};
        }
        return Detection{x,.54f,.22f,.76f,.95f,p};
    };
    auto change=[](Detection d,auto edit){
        auto p=std::make_shared<Pose>(*d.pose);
        edit(p->joints);
        d.pose=p;
        return d;
    };
    auto a=pose(.19f),b=pose(.5f),c=pose(.81f),split=pose(1.f/3);
    check(Quiz::lane(1.f/3)==-1 && Quiz::lane(.67f)==-1 && Quiz::lane(-.1f)==-1,"Neutral strip");
    check(stance(b)==Stance::Ready && footLane(b)==1,"Upright stance");
    auto headless=change(b,[](auto& j){j[0].confidence=0;});
    auto partial=change(b,[](auto& j){j[28].confidence=0;});
    auto oneFoot=change(b,[](auto& j){j[29].confidence=j[31].confidence=0;});
    auto seated=change(b,[](auto& j){j[25].y=j[26].y=.56f;});
    auto high=change(b,[](auto& j){for(int i=27;i<=32;i++)j[i].y-=.12f;});
    auto abovePads=change(b,[](auto& j){for(auto& point:j)point.y=.81f+.91f*(point.y-.89f);});
    check(stance(abovePads)==Stance::Feet,"Shoes must touch the projected floor");
    auto far=change(b,[](auto& j){for(auto& point:j)point.y=.89f+.53f*(point.y-.89f);});
    auto lean=change(b,[](auto& j){for(int i:{0,11,12})j[i].x+=.23f;});
    lean.x=.74f;
    check(stance(headless)!=Stance::Ready && stance(partial)!=Stance::Ready
          && stance(oneFoot)!=Stance::Ready,"Require head, ankles and both feet");
    check(stance(seated)!=Stance::Ready && stance(high)!=Stance::Ready
          && stance(split)!=Stance::Ready,"Reject sitting, raised feet or split lanes");
    check(stance(far)==Stance::Far,"Too far to track feet reliably");
    auto mirrored=a;mirrored.mirrored=true;mirrored.x=1-a.x;
    check(footLane(mirrored)==2 && std::abs(footX(a)+footX(mirrored)-1)<.001f,"Mirror landmarks once");
    for(int fps:{20,30,60})for(int hold:{1,2,3}){
        Quiz q;
        Options o;o.seconds=25;o.count=3;o.hold=hold;
        auto advance=[&](float seconds,const Detection& d,bool live=true){
            for(int i=0;i<int(seconds*fps);i++)q.update(1.f/fps,d,live && !(i%(fps/10)));
        };
        auto blocked=[&](){return q.phase==Phase::Question && !q.armed && q.zone<0 && !q.progress && q.choice==-1;};
        q.begin({sample[1],sample[0],sample[2],sample[3]},o);
        for(auto invalid:{Detection{},Detection{.5f,.5f,.25f,.7f,.95f},headless,partial,oneFoot,seated,high,split,far,abovePads}) {
            advance(1.2f,invalid);
            check(q.phase==Phase::Align,"Partial or invalid stance cannot start");
        }
        advance(1.2f,b);check(q.phase==Phase::Countdown,"Start countdown");
        advance(.6f,partial);check(q.phase==Phase::Align,"Lost in countdown");
        advance(4.3f,b);check(blocked(),"Start turn unarmed");
        advance(3.1f,b);check(blocked(),"Stationary at start");
        advance(.55f,c);advance(.5f,split);
        check(q.zone==-1 && !q.progress && q.phase==Phase::Question,"Crossing a divider resets hold");
        advance(.6f,a);advance(3.3f,a,false);
        check(blocked(),"Frozen capture");
        advance(hold+.5f,a);check(blocked(),"Reacquisition cannot finish stale hold");
        advance(.6f,b);advance(.7f,{});
        check(blocked(),"Lost during dwell");
        advance(hold+.5f,b);check(blocked(),"Returning after loss requires a new step");

        std::array<Detection,3> lanes={a,b,c};
        for(int lane=0;lane<3;lane++){
            const auto& p=lanes[lane];
            advance(hold-.1f,p);
            check(q.phase==Phase::Question && q.zone==lane && q.progress>0,"No early answer");
            advance(.6f,p);
            check(q.phase==Phase::Reveal && q.choice==lane && q.points==(lane+1)*100,"Score once");
            advance(5.6f,p);
            if(lane<2)check(blocked() && q.index==lane+1,"Do not repeat pose");
        }
        check(q.phase==Phase::End && q.order.size()==3 && q.points==300,"Count and final score");
        q.begin(sample,o);q.next(b);
        advance(hold+1,lean);check(blocked(),"Leaning across a divider is not a step");
        q.next(b);advance(.06f,c);advance(hold+.5f,b);
        check(blocked(),"A single stray reading cannot arm the original lane");
        q.next(b);advance(.65f,{});advance(hold+.5f,a);
        check(blocked(),"Disappearing and reappearing in another lane is not a step");
        q.next(b);advance(.6f,c);advance(.1f,partial);
        check(q.armed && q.zone<0 && !q.progress,"Brief dropout keeps the step but restarts the hold");
        advance(hold-.1f,c);
        check(q.zone==2 && q.phase==Phase::Question,"No credit for time before a dropout");
        q.next(b);advance(.6f,c);advance(.3f,oneFoot);advance(hold+.5f,c);
        check(blocked(),"Partial posture resets an active hold");
        q.next(b);advance(hold+1,pose(.59f));check(blocked(),"Small sidestep in B");
        q.next(pose(.27f));advance(hold+1,pose(.39f));check(blocked(),"Small boundary crossing");
        q.next(pose(.291f,.022f));advance(hold+1,pose(.45f,.084f));
        check(blocked(),"Both feet must move");
        q.next(b);advance(.48f,a);advance(.22f,split);advance(hold+.55f,b);
        check(q.phase==Phase::Reveal && q.choice==1 && q.correct(),"Leave and return for same lane");
        q.begin(sample,o);q.next(b);advance(hold+.55f,mirrored);
        check(q.phase==Phase::Reveal && q.choice==2 && !q.correct() && !q.points,"Mirrored wrong answer");
        q.begin(sample,o);q.next(b);advance(24.8f,b);
        check(q.phase==Phase::Question && q.remaining>0,"Clock before deadline");
        advance(.5f,{});check(q.phase==Phase::Reveal && q.choice<0 && !q.points,"Timeout");
    }
    showMenu();key(SDLK_DOWN);key(SDLK_RETURN);snap("settings");
    check(panel==Panel::Settings && tab==0,"Open settings");
    click(1070,477);click(652,379);click(705,570);click(1264,663);
    check(options.seconds==30 && options.count==9 && options.hold==1 && !options.audio,"Time, count, hold and mute");
    click(1186,288);snap("editor");
    check(panel==Panel::Editor && draft==deck,"Editor");
    click(349,475);check(draft[0].key==0,"Select answer A");
    click(414,207);check(edit==10 && !validate(),"Reject incomplete question");
    click(1220,210);click(965,565);check(draft.size()==10 && validate(),"Delete invalid draft");
    fs::path out=home/u8"Vật lý.json";
    exportDraft(out);check(storage::load(out)==draft,"Unicode export");
    exportDraft(out);check(confirm==Action::Overwrite,"Confirm overwrite");
    key(SDLK_ESCAPE);
    std::ofstream(home/"bad.json")<<"[{}]";
    auto original=draft;
    loadDraft(home/"bad.json");check(!warning.empty() && draft==original,"Reject bad import");
    act(Action::Reset);loadDraft(out);check(confirm==Action::Load,"Protect draft");
    act(Action::Load);check(draft==original,"Round trip");
    click(1118,780);
    check(panel==Panel::Settings && !options.sample && saved==original && options.count==10,"Save");
    click(716,278);
    check(deck==sample && options.sample,"Sample switch");
    update(4.f);click(1054,178);snap("webcam");
    check(panel==Panel::Settings && tab==1,"Camera tab");
    click(1110,275);snap("phone");
    check(options.phone,"Phone mode");
    options.endpoint="http://invalid";
    click(1104,664);
    check(panel==Panel::Fault && preview && !online,"Bad camera input");
    snap("fault");key(SDLK_ESCAPE);key(SDLK_ESCAPE);
    auto prefs=readOptions(home/"options.json");
    check(prefs.seconds==30 && prefs.hold==1 && prefs.sample && !prefs.audio && !prefs.phone &&
          prefs.endpoint.empty(),"Persist only user options");
    check(panel==Panel::Home,"Return home");
    options=Options{};options.count=2;options.hold=1;
    click(326,816);check(panel==Panel::Play && demo,"Trial");
    auto steps=[&](int n){for(int i=0;i<n;i++)update(1.f/30);};
    steps(47);snap("countdown");steps(86);snap("question");
    check(game.phase==Phase::Question,"Question");
    key(SDLK_UP);steps(20);snap("hold");steps(17);snap("right");
    check(game.correct() && game.points==100 && game.phase==Phase::Reveal,"Keyboard B");
    steps(79);key(SDLK_ESCAPE);snap("pause");float left=game.remaining;
    steps(20);check(panel==Panel::Pause && game.remaining==left,"Pause clock");
    key(SDLK_ESCAPE);steps(14);click(1298,814);steps(43);snap("wrong");
    check(game.choice==2 && !game.correct() && game.points==100,"Mouse C");
    steps(118);snap("result");check(panel==Panel::Result && !online,"Result releases camera");
    key(SDLK_RETURN);check(panel==Panel::Play && game.points==0,"Replay");
    for(auto [code,lane]:std::array<std::pair<SDL_Keycode,int>,3>{{{SDLK_A,0},{SDLK_W,1},{SDLK_D,2}}}){
        connect(false,true);game.next({});steps(12);
        check(person.simulated && game.zone==-1 && !game.armed,"Trial waits for explicit input");
        key(code);steps(44);
        check(game.phase==Phase::Reveal && game.choice==lane,"Trial A/W/D direct selection");
    }
    showMenu();connect(false,true);game.next({});
    game.order[0]={string(120,'M'),{string(40,'W'),string(40,'M'),string(40,'O')},0};
    steps(1);snap("long");
    game.remaining=.25f;steps(15);
    check(game.phase==Phase::Reveal && game.choice==-1,"HUD timeout");snap("timeout");
    showMenu();
    if(!path.empty()){
        for(auto dims:{std::pair{800,450},std::pair{1366,768},std::pair{1024,768}}){
            SDL_SetWindowSize(win,dims.first,dims.second);
            string suffix=std::to_string(dims.first);
            snap("home"+suffix);
            enterSettings();snap("prefs"+suffix);openEditor();snap("editor"+suffix);
            showMenu();connect(false,true);steps(151);key(SDLK_D);steps(24);
            check(game.zone==2 && game.progress>0,"Scaled HUD lane");
            snap("hud"+suffix);showMenu();
        }
        SDL_SetWindowSize(win,1600,900);
    }
    if(auto source=SDL_getenv("STEM_STREAM_TEST")){
        options.phone=true;options.endpoint=source;
        connect(true);
        auto wait=[&](auto ready,Uint64 timeout){
            Uint64 now=SDL_GetTicks(),until=now+timeout;
            while(live() && !ready() && now<until){
                SDL_Delay(14);
                Uint64 next=SDL_GetTicks();update(float(next-now)*.001f);now=next;
            }
            if(panel==Panel::Fault)throw std::runtime_error(fault);
            return ready();
        };
        check(wait([&]{return frameStamp && stance(person)==Stance::Ready;},5500),"MJPEG standing inference");
        snap("stream");key(SDLK_RETURN);
        check(wait([&]{return game.phase==Phase::Question;},6000),"Camera countdown");
        float anchor=game.anchor;
        key(SDLK_A);key(SDLK_D);
        check(wait([&]{return game.time>1.6f;},3000) && !game.armed && anchor==game.anchor,"Real camera ignores keys");
        pause();check(!cameraTexture && !online,"Stop camera");
        resume();check(wait([&]{return !resuming && stance(person)==Stance::Ready;},4500) && !game.armed,"Reconnect");
        showMenu();std::cout<<"MJPEG real-time camera pipeline passed"<<std::endl;
    }
    for(auto name:{out,home/"bad.json",home/"options.json",home/"questions.json"})fs::remove(name);
    fs::remove(home);
    std::cout<<checks<<" checks passed"<<std::endl;
    return 0;
}
