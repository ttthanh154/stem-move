#include "identity.h"
#include "app.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include <iostream>
#include <stdexcept>
#include <cstring>
#include <random>
#include <SDL3/SDL_main.h>
static fs::path utf8path(const char* p){return fs::path(reinterpret_cast<const char8_t*>(p));}

void App::init(bool headless) {
    testing=headless;
    SDL_SetAppMetadata(GAME_TITLE,GAME_VERSION,"vn.pytalents.stemmove");
    if(!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    assets=utf8path(SDL_GetBasePath())/"assets";
    if(!testing) {
        // Keep the original data directory so upgrades find existing decks.
        char* dir=SDL_GetPrefPath("PY Talents","STEM Move");
        if(!dir) throw std::runtime_error(SDL_GetError());
        home=utf8path(dir);
        SDL_free(dir);
        options=readOptions(home/"options.json");
    } else {
        std::random_device random;
        home=fs::temp_directory_path()/("stem-move-test-"+std::to_string(random())+"-"+std::to_string(random()));
        if(!fs::create_directory(home))throw std::runtime_error("Could not make isolated test directory");
    }
    sample=storage::load(assets/"stem.json");
    if(fs::exists(home/"questions.json")) {
        try { saved=storage::load(home/"questions.json"); }
        catch(...) {notify("Không đọc được đề đã lưu. Đang dùng bộ mẫu.");}
    }
    if(saved.empty()) options.sample=true;
    deck=options.sample?sample:saved;
    options.count=std::min(int(deck.size()),options.count);
    win=SDL_CreateWindow(GAME_TITLE "  |  PY Talents",testing?1920:1280,testing?1080:720,
                         SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIDDEN);
    if(!win) throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(win,800,450);
    renderer=SDL_CreateRenderer(win,testing && !SDL_getenv("STEM_TEST_GPU")?"software":nullptr);
    if(!renderer) throw std::runtime_error(SDL_GetError());
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;
    ImFontConfig cfg;
    cfg.OversampleH=2;cfg.OversampleV=1;
    bold=io.Fonts->AddFontFromFileTTF(storage::utf8(assets/"fonts/Body.ttf").c_str(),22,&cfg);
    heavy=io.Fonts->AddFontFromFileTTF(storage::utf8(assets/"fonts/Display.ttf").c_str(),32,&cfg);
    if(!bold || !heavy) throw std::runtime_error("Thiếu phông chữ.");
    ImGui_ImplSDL3_InitForSDLRenderer(win,renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);
    auto& style=ImGui::GetStyle();
    style.WindowPadding={0,0};
    style.FrameRounding=8;
    style.Colors[ImGuiCol_FrameBg]={.04f,.063f,.11f,1};
    style.Colors[ImGuiCol_FrameBgHovered]={.08f,.105f,.17f,1};
    style.Colors[ImGuiCol_FrameBgActive]={.075f,.09f,.16f,1};
    style.Colors[ImGuiCol_Text]={1,1,1,1};
    style.Colors[ImGuiCol_TextDisabled]={.55f,.71f,.91f,1};
    tex("appIcon");
    if(!testing) {SDL_MaximizeWindow(win);SDL_ShowWindow(win);}
}
void App::beginQuiz() {
    rememberQuestions();
    historyPath=home/(options.sample?"sample-shuffle.json":"shuffle.json");
    if(options.shuffle) history=storage::history(historyPath,deck);
    game.begin(deck,options,history);
}
void App::rememberQuestions() {
    // Only consume questions already displayed, once per round.
    if(game.source.empty() || game.phase==Phase::Align || game.phase==Phase::Countdown) return;
    history.record(game.source,game.index+1);
    game.source.clear();
    try {storage::write(historyPath,history);}
    catch(const std::exception&){notify("Không lưu được lịch sử trộn câu hỏi.");}
}
void App::shutdown() {
    rememberQuestions();
    disconnect();
    if(outline)SDL_DestroyTexture(outline);
    if(retired)SDL_DestroyTexture(retired);
    if(audio) SDL_DestroyAudioStream(audio);
    for(auto& [key,t]:textures) SDL_DestroyTexture(t);
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
void App::save() {
    if(!writeOptions(home/"options.json",options)) notify("Không thể lưu cài đặt vào máy.");
}
void App::savedDeck() {
    saved=deck;options.sample=false;options.count=int(saved.size());
    panel=Panel::Settings;tab=0;
    notify("Đã lưu bộ đề gồm "+std::to_string(saved.size())+" câu.");save();
}
void App::fullscreen() {
    if(!SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN)))
        notify("Không thể chuyển chế độ toàn màn hình.");
}
void App::showMenu(){
    disconnect();
    panel=Panel::Home;menuIndex=0;keyboard=true;confirm=Action::None;
    toast=0;rememberQuestions();sound(Sound::Select);
}
void App::enterSettings(int page){
    disconnect();panel=Panel::Settings;tab=page;toast=0;rememberQuestions();confirm=Action::None;
    if(tab==1) refresh();
}
void App::activate(int i) {
    if(panel!=Panel::Home)return;
    sound(Sound::Select);
    if(i==0) connect();
    else if(i==1) enterSettings();
    else if(i==2) running=false;
    else if(i==3) connect(false,true);
}
void App::pause() {
    if(panel!=Panel::Play)return;
    disconnect();
    panel=Panel::Pause;
    game.cancelHold();
    if(audio)SDL_ClearAudioStream(audio);
}
void App::resume(){
    if(panel==Panel::Pause)connect(false,demo,true);
}
void App::event(SDL_Event& e) {
    ImGui_ImplSDL3_ProcessEvent(&e);
    webcam.event(e);
    switch(e.type) {
    case SDL_EVENT_USER:fileEvent(e);break;
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        if(dialog)break;
        if(panel==Panel::Editor && draft!=deck)closeEditor();
        else running=false;
        break;
    case SDL_EVENT_WINDOW_MINIMIZED:minimized=true;break;
    case SDL_EVENT_WINDOW_RESTORED:minimized=false;break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        active=false;
        if(!testing && panel==Panel::Play && (demo || frameStamp))pause();
        if(!testing && panel==Panel::Preview && frameStamp)enterSettings(1);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:active=true;break;
    case SDL_EVENT_MOUSE_MOTION:
        if(e.motion.xrel || e.motion.yrel)keyboard=false;
        break;
    case SDL_EVENT_KEY_DOWN: {
        if(e.key.repeat || dialog)break;
        auto k=e.key.key;
        if(k==SDLK_F11){fullscreen();break;}
        if(k==SDLK_ESCAPE) {
            if(confirm!=Action::None)confirm=Action::None;
            else if(panel==Panel::Editor)closeEditor();
            else if(panel==Panel::Play)pause();
            else if(panel==Panel::Pause)resume();
            else if(panel==Panel::Preview)enterSettings(1);
            else if(panel==Panel::Settings){save();showMenu();}
            else if(panel==Panel::Fault && preview)enterSettings(1);
            else if(panel!=Panel::Home)showMenu();
            else {menuIndex=0;keyboard=true;}
            break;
        }
        if(panel==Panel::Editor || ImGui::GetIO().WantTextInput)break;
        if(k==SDLK_R && live() && !demo && !(e.key.mod&(SDL_KMOD_CTRL|SDL_KMOD_ALT|SDL_KMOD_GUI))) {
            choosePlayer();break;
        }
        bool accept=k==SDLK_RETURN || k==SDLK_KP_ENTER;
        if(panel==Panel::Home){
            if(accept || k==SDLK_SPACE)activate(menuIndex);
            else if(k==SDLK_UP || k==SDLK_DOWN || k==SDLK_TAB) {
                bool up=k==SDLK_UP || (k==SDLK_TAB && (e.key.mod&SDL_KMOD_SHIFT));
                menuIndex=(menuIndex+(up?3:1))%4;
                keyboard=true;sound(Sound::Select);
            }
        } else if(panel==Panel::Play) {
            if(k==SDLK_SPACE){pause();break;}
            if(demo){
                if(k==SDLK_LEFT || k==SDLK_A)demoGoal=1.f/6;
                if(k==SDLK_UP || k==SDLK_W)demoGoal=.5f;
                if(k==SDLK_RIGHT || k==SDLK_D)demoGoal=5.f/6;
                if(game.phase==Phase::Question && (k==SDLK_LEFT || k==SDLK_RIGHT || k==SDLK_UP ||
                    k==SDLK_A || k==SDLK_W || k==SDLK_D))game.armed=true;
            }
        } else if(panel==Panel::Pause && (accept || k==SDLK_SPACE))resume();
        else if(panel==Panel::Result && accept)connect(false,demo);
        else if(panel==Panel::Fault && accept)connect(preview,false,resuming);
        else if(panel==Panel::Preview && accept && playerLane(person)>=0){
            panel=Panel::Play;preview=false;beginQuiz();
        }
        break;
    }
    }
}
void App::update(float dt) {
    clock+=std::min(.1f,dt);
    sceneAge+=std::min(.1f,dt);
    toast=std::max(0.f,toast-dt);
    if(panel==Panel::Home) {
        for(int i=0;i<4;i++)
            glow[i]+=((i==menuIndex?1.f:0.f)-glow[i])*(-std::expm1(-16*dt));
        bool inBounds=!keyboard && mx>=0 && mx<=1600 && my>=0 && my<=900;
        float follow=-std::expm1(-5*dt);
        driftX+=((inBounds?(mx-800)*.016f:0)-driftX)*follow;
        driftY+=((inBounds?(my-450)*.016f:0)-driftY)*follow;
    }
    if(panel==Panel::Result)game.time+=dt;
    if(!live())return;
    bool fresh=cameraTick(dt);
    if(panel==Panel::Play)playTick(dt,fresh);
}
void App::draw() {
    auto& io=ImGui::GetIO();
    scale=std::min(io.DisplaySize.x/1600.f,io.DisplaySize.y/900.f);
    if(scale<=0)return;
    ox=(io.DisplaySize.x-1600*scale)*.5f;oy=(io.DisplaySize.y-900*scale)*.5f;
    hovered=false;mx=(io.MousePos.x-ox)/scale;my=(io.MousePos.y-oy)/scale;
    clicked=ImGui::IsMouseClicked(0) && !dialog;
    dl=ImGui::GetBackgroundDrawList();
    if(testing && movieFrame>=0 && fault=="credits") {
        backdrop();
        modal(210,163,1180,563,GAME_TITLE);
        text("Video minh họa nhận diện người",800,338,39,lime);
        text("“Walking in the sands”  •  sgu18ify  •  CC BY 3.0",800,417,35);
        text("https://commons.wikimedia.org/wiki/File:Walking_in_the_sands.webm",800,487,29,hint,.5f,false);
        text("https://creativecommons.org/licenses/by/3.0/",800,534,29,hint,.5f,false);
        text("Trích đoạn đã thay đổi kích thước, thêm giao diện và âm thanh của game.",800,639,27);
        return;
    }
    dl->PushClipRect(pos(0,0),pos(1600,900),true);
    if(lastScene!=panel){sceneAge=0;lastScene=panel;}
    if(live())playfield();
    else {
        backdrop();
        if(panel==Panel::Home)splash();
        else if(panel==Panel::Result)results();
        else {
            dl->AddRectFilled({0,0},io.DisplaySize,rgb(0x070913,51));
            if(panel==Panel::Editor)editor();
            else if(panel==Panel::Settings)settings();
            else overlay();
        }
    }
    if(toast>0){
        rect(353,830,894,60,ink,14,mutedLine);
        fit(message,800,860,853,51,26,2,lime);
    }
    dl->PopClipRect();
    if(hovered)ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
}
void App::frame(const char* capture,bool inspectHome) {
    ImGui_ImplSDLRenderer3_NewFrame();ImGui_ImplSDL3_NewFrame();ImGui::NewFrame();
    draw();
    ImGui::Render();
    SDL_SetRenderDrawColor(renderer,7,11,22,255);
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(),renderer);
    if(capture || inspectHome){
        auto pixels=SDL_RenderReadPixels(renderer,nullptr);
        if(!pixels)throw std::runtime_error(SDL_GetError());
        bool ok=!capture || SDL_SaveBMP(pixels,capture);
        int lit=0;
        if(inspectHome) {
            // Check actual rendered pixels. Neither the court nor its
            // motion trails should pass for the helmet's two cyan eyes.
            for(int y=170;y<350;y+=4)for(int x=880;x<1160;x+=4){
                auto p=pos(x,y);
                Uint8 r=0,g=0,b=0;
                if(SDL_ReadSurfacePixel(pixels,int(p.x),int(p.y),&r,&g,&b,nullptr)
                   && b>213 && g>192 && r<176)++lit;
            }
        }
        SDL_DestroySurface(pixels);
        if(!ok)throw std::runtime_error(SDL_GetError());
        if(inspectHome && lit<65)throw std::runtime_error("Robot absent from rendered home screen");
    }
    SDL_RenderPresent(renderer);
    if(retired){SDL_DestroyTexture(retired);retired=nullptr;}
}
int main(int argc,char** argv) {
    App app;
    bool test=argc>1 && !std::strcmp(argv[1],"--self-test");
    try{
        app.init(test);
        if(test){
            int code=app.runTests(argc>2?utf8path(argv[2]):fs::path{});
            app.shutdown();return code;
        }
        Uint64 last=SDL_GetTicksNS();
        while(app.running) {
            SDL_Event event;
            while(SDL_PollEvent(&event))app.event(event);
            if(!app.running)break;
            if(app.minimized || !app.active) {
                if(SDL_WaitEventTimeout(&event,240))app.event(event);
                last=SDL_GetTicksNS();continue;
            }
            Uint64 now=SDL_GetTicksNS();
            app.update(float(now-last)*1e-9f);
            last=now;
            app.frame();
            bool animate=app.live() || app.panel==Panel::Home || app.panel==Panel::Result;
            int cap=app.live() && !app.demo ? 30:60;
            Uint64 target=now+SDL_NS_PER_SECOND/cap,done=SDL_GetTicksNS();
            if(target>done)SDL_DelayNS(target-done);
            if(!animate && !app.live()) {
                if(SDL_WaitEventTimeout(&event,app.panel==Panel::Editor || app.panel==Panel::Settings?85:350))
                    app.event(event);
                if(app.live())last=SDL_GetTicksNS();
            }
        }
        app.shutdown();
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        if(!test) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,GAME_TITLE,e.what(),nullptr);
        return 1;
    }
    return 0;
}
