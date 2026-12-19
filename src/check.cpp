#include "app.h"
#include "stb_image.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstring>
#include <limits>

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
    auto matches=[](const Question& shown,const Question& original) {
        return shown.text==original.text && shown.key>=0 && shown.key<3 &&
               shown.answers[shown.key]==original.answers[original.key] &&
               std::is_permutation(shown.answers.begin(),shown.answers.end(),original.answers.begin());
    };
    {
        PlayerLock lock;
        PlayerSample a{.48f,.26f,.42f,.83f,{60,70,85,54,70,89}};
        PlayerSample behind{.81f,.41f,.24f,.99f,{192,184,156,196,189,157}};
        check(lock.cost(a,1)<lock.cost(behind,1),"Prefer the nearer player over confidence alone");
        auto feed=[&](const PlayerSample* p,Uint64 ms){return lock.update(p,SDL_MS_TO_NS(ms));};
        check(feed(&a,10)==Tracking::Acquiring && feed(&a,90)==Tracking::Acquiring &&
              feed(&a,180)==Tracking::Locked,"Require a stable player");
        check(feed(&behind,250)==Tracking::Lost,"A spectator cannot take over");
        auto impostor=behind;
        impostor.x=a.x;impostor.y=a.y;impostor.radius=a.radius;
        check(feed(&impostor,310)==Tracking::Lost,"Different shirt in the same spot");
        auto jump=a;jump.x=.92f;
        check(feed(&jump,390)==Tracking::Lost,"No jump to a distant lookalike");
        auto taller=a;
        taller.y-=.095f;
        taller.radius*=1.35f;
        check(feed(&taller,500)==Tracking::Lost,"Same outfit but taller in the same lane");
        check(feed(&a,520)==Tracking::Locked,"Same player returns");
        for(int i=1;i<=6;++i) {
            a.x+=.05f;
            check(feed(&a,520+i*67)==Tracking::Locked,"Follow lateral steps");
        }
        check(feed(nullptr,1540)==Tracking::Lost && feed(&behind,3680)==Tracking::Reselect &&
              feed(&a,3800)==Tracking::Reselect,"Never unlock onto a bystander on timeout");
        lock.select(.81f,.51f);
        check(lock.cost(jump,1)>=PlayerLock::reject && lock.cost(behind,1)<PlayerLock::reject,
              "Explicit target limits acquisition");
        check(feed(&behind,4000)==Tracking::Acquiring && feed(&behind,4090)==Tracking::Acquiring &&
              feed(&behind,4170)==Tracking::Locked,"Deliberate player change");
    }
    check(options.shuffle,"Shuffle by default");
    {
        Deck bank;
        for(int i=0;i<137;i++) {
            auto q=sample[i%sample.size()];
            q.text=std::to_string(i)+" "+q.text;
            bank.push_back(q);
        }
        auto original=deck;
        deck=bank;options.count=15;
        beginQuiz();game.phase=Phase::Countdown;beginQuiz();
        check(history.cycle.empty(),"Countdown consumes no questions");
        std::array<bool,137> seen{};
        int total=0;
        for(int round=0;round<40;round++) {
            beginQuiz();
            check(game.order.size()==15,"Selected count");
            game.next({});
            for(int j=0;j<15;j++) {
                int id=game.source.at(j);
                check(!seen.at(id) && matches(game.q(),bank.at(id)),"Unique cycle and matching answers");
                check(std::find(history.previous.begin(),history.previous.end(),id)==history.previous.end(),"Avoid adjacent repeat");
                seen[id]=true;
                if(++total%137==0) seen.fill(false);
                game.update(121,{},false);game.update(3,{},false);
            }
            rememberQuestions();
            if(round==8)check(history.cycle.size()==135,"Two unseen questions remain");
        }
        beginQuiz();game.next({});showMenu();
        check(storage::history(historyPath,deck).previous.size()==1,"Early exit records one question");
        std::swap(deck[0],deck[1]);
        check(storage::history(historyPath,deck).cycle.empty(),"Changed deck starts fresh");
        fs::remove(historyPath);
        deck=original;game=Quiz{};options=Options{};
    }
    options.shuffle=false; // Scripted inputs below follow the sample order.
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
    check(string(SDL_GetWindowTitle(win))=="Giải đố “Trí lực”  |  PY Talents","Vietnamese window title");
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
        check(data && h>0 && w>0 && h<=4096 && w<=4096,"Player fixture");
        // Reframe a centred source without stretching it. Cropping at the
        // waist or chest must work in all three lanes, even in mirror mode.
        int cols=0,rows=0;
        std::vector<unsigned char> pixels;
        auto position=[&](float lane,float bottom=1.f){
            int top=bottom<1?int(h*.128f):0;
            rows=int(h*bottom)-top;
            cols=(rows*16+4)/9;
            check(rows>0 && cols>0,"Test image has enough pixels");
            pixels.resize(size_t(cols)*rows*3);
            int offset=int(cols*(.19f+.31f*lane))-w/2;
            int x0=std::max(offset,0),x1=std::min(cols,offset+w);
            for(int y=0;y<rows;++y) {
                auto row=&pixels[y*cols*3];
                auto source=data.get()+(top+y)*w*3;
                std::memcpy(row+x0*3,source+(x0-offset)*3,(x1-x0)*3);
                for(int x=0;x<x0;x++)std::memcpy(row+x*3,source,3);
                for(int x=x1;x<cols;x++)std::memcpy(row+x*3,source+(w-1)*3,3);
            }
            showFrame(pixels.data(),cols,rows);
        };
        std::array<Detection,3> players;
        Uint64 stamp=0;
        auto read=[&](){
            return detector.track(pixels.data(),cols,rows,stamp+=SDL_MS_TO_NS(67));
        };
        for(float bottom:{1.f,.55f,.46f}){
            panel=Panel::Preview;preview=online=true;demo=false;
            for(int lane=0;lane<3;lane++){
                position(lane,bottom);
                detector.select(.19f+.31f*lane,.42f);
                auto d=read();
                check(!d.found() && d.tracking==Tracking::Acquiring,"No instant selection");
                for(int i=0;i<6 && !d.found();i++)d=read();
                std::cout<<"Frame "<<bottom<<" lane "<<letters[lane]<<" confidence="<<d.confidence
                         <<" x="<<d.x<<" outline="<<bool(d.silhouette)<<std::endl;
                check(playerLane(d)==lane,"Player centre in the expected lane");
                if(bottom==1){
                    players[lane]=d;
                    if(fs::exists(assets/"models"/"pose_estimation_mediapipe_2023mar.onnx"))
                        check(bool(d.silhouette),"The bundled model still produces a visual outline");
                }
                person={};observe(d,true);
                check(person.mirrored && playerLane(person)==2-lane,"Mirror the player once");
                if(bottom==1)snap("mirror"+std::to_string(lane));
            }
            position(0,bottom);
            check(read().tracking==Tracking::Lost,"A sudden jump from C to A is not the player");
            std::fill(pixels.begin(),pixels.end(),0);
            check(!read().found(),"Tracking must not replay a missing person");
        }
        // A distant, narrow player with subdued contrast should still be
        // acquired in all lanes. Allow one search cycle and acquisition time.
        cols=640;rows=360;
        pixels.resize(cols*rows*3);
        for(int lane:{1,0,2}) {
            const float centre=cols*(.18f+.32f*lane), zoom=.61f;
            for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) {
                int u=std::clamp(int(w/2+(x-centre)*h/rows/(zoom*.67f)),0,w-1);
                int v=std::clamp(int((float(y)/rows-.16f)*h/zoom+.16f*h),0,h-1);
                for(int c=0;c<3;c++) {
                    int channel=data.get()[(v*w+u)*3+c];
                    pixels[(y*cols+x)*3+c]=int(220+(channel-220)*.45f);
                }
            }
            detector.select(centre/cols,.32f);
            for(int i=0;i<10;i++) {
                auto fresh=read();
                if(i<6 && !fresh.found())continue;
                check(playerLane(fresh)==lane,"Track a narrow player across lanes");
                person={};observe(fresh,true);
                check(playerLane(person)==2-lane,"Close view uses original camera coordinates");
            }
        }
        std::fill(pixels.begin(),pixels.end(),0);
        check(!read().found(),"A close view cannot retain a vanished player");
        // Use fresh inferences throughout a waist-up round, including the
        // initial countdown. A quick pass through B must not select it.
        panel=Panel::Play;preview=false;options.mirror=false;person={};
        game.begin(deck,options);
        detector.select(.19f,.45f);
        for(int lane:{0,1,2}){
            // Walk across each divider instead of teleporting a third
            // of the screen in one camera frame.
            if(lane)for(int step=1;step<5;++step) {
                position(lane-1+.2f*step,.55f);
                observe(read(),false);
                game.update(.067f,person,true);
            }
            position(lane,.55f);
            int frames=lane==0?68:lane==1?5:40;
            for(int i=0;i<frames;i++) {
                observe(read(),false);
                game.update(.067f,person,true);
                if(lane==2 && i==18)snap("upper-body");
            }
            if(lane==0)check(game.phase==Phase::Question && !game.armed,"Waist-up alignment and countdown");
            if(lane==1)check(game.zone==1 && game.progress<.2f,"Moving through the centre");
        }
        check(game.phase==Phase::Reveal && game.choice==2,"Waist-up answer after crossing B");
        game.next(players[0]);
        Detection missing;missing.tracking=Tracking::Lost;
        float originalTime=game.remaining;
        for(int i=0;i<12;i++)game.update(.067f,missing,true);
        check(game.remaining==originalTime && !game.armed && game.choice<0,"Lost lock freezes the timer and cancels holds");
        // The first question starts from the neighbouring lane. Only camera
        // detections feed the hold timer; no manual override of game.armed.
        panel=Panel::Play;preview=false;options.mirror=false;
        for(int lane=0;lane<3;lane++) {
            position(lane);
            person={};observe(players[lane],false);
            game.begin(deck,options);
            game.order.front()={"Thủ đô của Việt Nam là?",{"Hà Nội","Đà Nẵng","TP. Hồ Chí Minh"},0};
            game.next(players[lane==1?0:1]);
            for(int i=0;i<19;i++)game.update(1.f/30,person,true);
            check(game.zone==lane && game.hold==2 && game.progress>0 && game.progress<.5f
                  && std::ceil(game.remaining)==15,"Live HUD early hold");
            snap(string("standing")+letters[lane]);
            if(lane==1) {
                snap("live");
                for(int i=0;i<35;i++)game.update(1.f/30,person,true);
                check(game.phase==Phase::Question && game.zone==1 && game.progress>.65f,"Live B late hold");
                showFrame(pixels.data(),cols,rows);
                snap("standingB-late");
                float prevX=bubbleX,prevY=bubbleY,prevProgress=game.progress;
                observe({},false);
                game.update(.067f,person,true);
                snap("standingB-drop");
                check(game.holdPaused && bubbleLane==1 && bubbleX==prevX && bubbleY==prevY &&
                      game.progress==prevProgress,"Brief loss freezes the label and the timer together");
            }
        }
        click(1540,42);check(panel==Panel::Pause && !cameraTexture,"Release during paint");
        options.mirror=true;showMenu();
    }

    // Exercise selection directly with person boxes. None of these
    // detections contains a skeleton, outline or any leg coordinates.
    auto box=[](float x){return Detection{x,.48f,.22f,.56f,.95f};};
    auto a=box(.19f),b=box(.5f),c=box(.81f),split=box(1.f/3);
    auto weakSignal=c;weakSignal.confidence=.35f;
    auto cropped=c;cropped.h=.28f;cropped.y=.8f;
    auto vertical=c;vertical.h=.93f;vertical.y=.5f;
    auto invalidX=b;invalidX.x=std::numeric_limits<float>::quiet_NaN();
    check(playerLane(split)==-1 && Quiz::lane(.67f)==-1 && Quiz::lane(-.1f)==-1,"Neutral strip");
    check(playerLane(cropped)==2 && playerLane(vertical)==2 && !b.silhouette && playerLane(b)==1,
          "Only the horizontal person position determines the lane");
    check(playerLane(weakSignal)==-1 && playerLane(invalidX)==-1,"Weak and malformed readings are missing");
    check(playerLane(box(.345f))==-1 && playerLane(box(.345f),1)==1 && playerLane(box(.332f),1)==-1,
          "Lane hysteresis stops at the physical divider");
    person={};observe(a,true);
    auto mirrored=person;
    check(playerLane(mirrored)==2 && std::abs(a.x+mirrored.x-1)<.001f,"Mirror the box once");
    observe(a,false);check(person.x==a.x,"Mirror change clears smoothing history");
    observe(box(a.x+.002f),false);check(person.x==a.x,"Stationary detector jitter");
    observe(c,false);check(playerLane(person)==2,"Large movements follow the player immediately");
    observe({},false);check(!person.found(),"An absent detection clears the live position");
    for(int fps:{20,30,60})for(int hold:{1,2,3}){
        Quiz q;
        Options o;o.shuffle=false;o.seconds=25;o.count=3;o.hold=hold;
        auto advance=[&](float seconds,const Detection& d,bool live=true){
            for(int i=0;i<int(seconds*fps);i++)q.update(1.f/fps,d,live && !(i%(fps/10)));
        };
        auto blocked=[&](){return q.phase==Phase::Question && !q.armed && q.zone<0 && !q.progress && q.choice==-1;};
        q.begin({sample[1],sample[0],sample[2],sample[3]},o);
        for(auto invalid:{Detection{},weakSignal,invalidX,split,box(-.1f),box(1.1f)}) {
            advance(1.2f,invalid);
            check(q.phase==Phase::Align,"Missing, weak or ambiguous target cannot start");
        }
        advance(1.2f,b);check(q.phase==Phase::Countdown,"Start countdown");
        float countdownTime=q.time;
        advance(.1f,weakSignal);advance(.1f,b);
        check(q.phase==Phase::Countdown && q.time>=countdownTime,"One bad frame cannot restart countdown");
        advance(.6f,weakSignal);check(q.phase==Phase::Align,"Lost in countdown");
        advance(4.3f,b);check(blocked(),"Start turn unarmed");
        advance(3.1f,b);check(blocked(),"Stationary at start");
        advance(.55f,c);advance(.6f,split);
        check(q.armed && q.zone==-1 && !q.progress && q.phase==Phase::Question,
              "Staying on the divider clears only the hold");
        advance(.6f,a);float beforeFreeze=q.progress;
        advance(.2f,a,false);
        check(beforeFreeze>0 && q.progress==beforeFreeze,"No progress without new observations");
        advance(3.3f,a,false);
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
            if(lane<2)check(blocked() && q.index==lane+1,"Do not repeat the last answer");
        }
        check(q.phase==Phase::End && q.order.size()==3 && q.points==300,"Count and final score");
        q.begin(sample,o);q.next(b);
        advance(hold+1,box(.58f));check(blocked(),"Movement within the starting lane cannot answer");
        q.next(b);advance(.06f,c);advance(hold+.5f,b);
        check(blocked(),"A single stray reading cannot arm the original lane");
        q.next(b);advance(.65f,{});advance(hold+.5f,a);
        check(blocked(),"Disappearing and reappearing in another lane is not a step");
        // At 10 Hz each block is one new camera observation plus the display
        // frames that reuse it. A bad observation breaks the timed interval,
        // but should not throw away the player's previous valid effort.
        for(const auto& weak:{Detection{},weakSignal,a}){
            q.next(b);advance(.6f,c);
            float savedProgress=q.progress;
            check(savedProgress>0 && q.zone==2,"Established hold before noisy frame");
            advance(.1f,weak);
            check(q.armed && q.zone==2 && q.progress==savedProgress,
                  "Isolated drop or wrong-lane spike preserves hold");
            advance(.1f,c);
            check(q.zone==2 && q.progress==savedProgress,"First recovery frame earns no credit");
            advance(.2f,c);
            check(q.zone==2 && q.progress>savedProgress && q.progress<=savedProgress+.201f/hold,
                  "Fresh observations resume from saved progress");
        }
        for(const auto& lost:{Detection{},weakSignal}){
            q.next(b);advance(.6f,c);advance(.6f,lost);
            check(blocked() && !q.anchored,"Sustained loss discards anchor and hold");
            advance(hold+.5f,c);
            check(blocked(),"No free answer when the player reappears in the old lane");
        }
        q.next(b);advance(.7f,c);advance(.3f,a);
        check(q.zone==0 && q.progress>0 && q.progress<=.101f/hold,
              "A confirmed lane switch starts a new hold");
        advance(hold-.3f,a);
        check(q.phase==Phase::Question && q.zone==0,"No transfer of C time to A");
        advance(.5f,a);
        check(q.phase==Phase::Reveal && q.choice==0,"Finish in the new lane");

        for(const auto& noisy:{a,c}) {
            q.next(b);advance(.7f,c);
            for(int i=0;i<6;i++)advance(.1f,i%2?noisy:b);
            check(q.phase==Phase::Question && q.zone<0 && !q.progress,
                  "Alternating candidates cannot preserve the old hold indefinitely");
            advance(.4f,c);
            check(q.zone==2 && q.progress<=.301f/hold,"Return after prolonged oscillation starts fresh");
        }
        q.next(b);
        for(int i=0;i<hold*10+6 && q.phase==Phase::Question;i++)
            advance(.1f,i%2?cropped:vertical);
        check(q.phase==Phase::Reveal && q.choice==2,"No height or floor constraint during a hold");

        q.next(b);
        int validIntervals=0;
        for(int i=0;i<hold*16+6 && q.phase==Phase::Question;i++){
            // One lost detection every 700 ms. Neither the missing sample
            // nor the first sample after it can finish an answer early.
            if(i%7!=0 && i%7!=6)++validIntervals;
            advance(.1f,i%7==6?Detection{}:c);
        }
        check(validIntervals>=hold*10,"No credit for intermittent gaps");
        check(q.phase==Phase::Reveal && q.choice==2,"Repeated weak frames cannot starve a steady player");
        q.next(c);
        for(int i=0;i<hold*10+6 && q.phase==Phase::Question;i++)
            advance(.1f,i%3?box(.345f):box(.36f));
        check(q.phase==Phase::Reveal && q.choice==1,"Jitter on the same side keeps the established lane");
        q.next(b);
        for(int i=0;i<hold*10+6;i++)advance(.1f,i%2?box(.322f):box(.344f));
        check(blocked(),"Standing on a divider cannot select either lane");
        q.next(box(.29f));advance(hold+.5f,box(.39f));
        check(q.phase==Phase::Reveal && q.choice==1,"A clear lane change needs no minimum stride");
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
    options=Options{};options.shuffle=false;options.count=2;options.hold=1;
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
        check(wait([&]{return frameStamp && playerLane(person)>=0;},5500),"MJPEG person detection");
        snap("stream");key(SDLK_RETURN);
        check(wait([&]{return game.phase==Phase::Question;},6000),"Camera countdown");
        float anchor=game.anchor;
        key(SDLK_A);key(SDLK_D);
        check(wait([&]{return game.time>1.6f;},3000) && !game.armed && anchor==game.anchor,"Real camera ignores keys");
        pause();check(!cameraTexture && !online,"Stop camera");
        resume();check(wait([&]{return !resuming && playerLane(person)>=0;},4500) && !game.armed,"Reconnect");
        showMenu();std::cout<<"MJPEG real-time camera pipeline passed"<<std::endl;
    }
    for(auto name:{out,home/"bad.json",home/"options.json",home/"questions.json"})fs::remove(name);
    fs::remove(home);
    std::cout<<checks<<" checks passed"<<std::endl;
    return 0;
}
