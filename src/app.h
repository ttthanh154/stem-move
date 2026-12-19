#pragma once
#include "game.h"
#include "tracker.h"
#include "webcam.h"
#include "phone.h"
#include <imgui.h>
#include <unordered_map>
#include <optional>
constexpr ImU32 rgb(unsigned hex,int a=255) {
    return IM_COL32((hex>>16)&255,(hex>>8)&255,hex&255,a);
}
// Neutral surfaces, one action colour, three lane colours.
constexpr ImU32 white=rgb(0xf9faff), ink=rgb(0x0a0e1a), lime=rgb(0xd1ff38), hint=rgb(0xb4bed5);
constexpr ImU32 successColor=rgb(0x65f4b6), mutedLine=rgb(0x30384c), danger=rgb(0xff8291);
constexpr ImU32 hues[]={rgb(0x62dcff),rgb(0xffbc56),rgb(0xd4a3ff)};
constexpr ImU32 opacity(ImU32 c,int a){return (c&0xffffffu)|(ImU32(a)<<24);}
constexpr const char* letters[]={"A","B","C"};
using V=ImVec2;
enum class Panel {Home,Settings,Editor,Preview,Play,Pause,Fault,Result};
enum class Action {None,CloseEditor,Reset,Sample,Delete,Jump,Load,ImportPath,ExportPath,Overwrite};
enum class Icon {Next, Pause, Volume, Mute, File, Left, Right, Enter, Full, X, Check, Plus, Bin, Up, Down, Arrow, Restart, Settings, Power, Video, Stack, Watch, Keys, Trophy, Step};
enum class Sound {Select,Count,Go,Right,Wrong,Tick,Win,Zone};
struct App {
    SDL_Window* win=nullptr;
    SDL_Renderer* renderer=nullptr;
    std::unordered_map<string, SDL_Texture*> textures;
    SDL_Texture* tex(const string&);
    fs::path assets,home;
    bool running=true, hovered=false, clicked=false, minimized=false, active=true, testing=false;
    Options options;
    Quiz game;
    DrawHistory history;
    fs::path historyPath;
    void beginQuiz();
    void rememberQuestions();
    Deck deck, sample, saved, draft, imported;
    bool dialog=false;
    string filePath;
    void files(bool saving);
    void loadDraft(const fs::path&);
    void exportDraft(fs::path);
    void fileEvent(const SDL_Event&);
    Panel panel=Panel::Home, previous=Panel::Home;
    Action confirm=Action::None;
    int edit=0,jumpPage=0;
    string message,warning;
    float toast=0,clock=0;
    SDL_AudioStream* audio=nullptr;
    bool triedAudio=false;
    int movieFrame=-1;
    std::vector<float> mix;
    void sound(Sound,int lane=1);
    static std::vector<float> synth(Sound,int lane=1);
    ImDrawList* dl=nullptr;
    ImFont *heavy=nullptr,*bold=nullptr;
    float scale=1,ox=0,oy=0;
    float mx=-1,my=-1;
    V pos(float x,float y) const {return {x*scale+ox,y*scale+oy};}
    void line(float,float,float,float,ImU32,float=2);
    void rect(float,float,float,float,ImU32,float=0,ImU32=0,float=2);
    void circle(float,float,float,ImU32,ImU32=0,float=2);
    void pic(const string&,float,float,float,float,ImU32=white,float angle=0,float pivotX=0,float pivotY=0);
    void icon(Icon,float,float,float,ImU32=white);
    void slab(float x,float y,float w,float h,float offset,ImU32 fill,ImU32 border=0,float thickness=1);
    void marker(float x,float y,float h,ImU32 color);
    void brand(float x,float y,float width);
    void dial(float x,float y,float radius,float part,ImU32 color,float thickness);
    void specks(float,float,float,float);
    void announce();
    void text(const string&,float,float,float,ImU32=white,float=.5f,bool=true,bool=false);
    void fit(const string&,float,float,float,float,float,int=2,ImU32=white);
    bool hit(float,float,float,float);
    bool button(const string&,float,float,float,float,bool=false,std::optional<Icon> = {},bool=true);
    bool roundButton(Icon,float,float);
    void modal(float,float,float,float,const string&);
    void notify(string msg){message=std::move(msg);toast=3.8f;}
    void init(bool);
    void shutdown();
    void event(SDL_Event&);
    void update(float);
    void draw();
    void frame(const char* capture=nullptr,bool inspectHome=false);
    void openEditor();
    void closeEditor();
    void act(Action);
    bool validate();
    void questionPicker();
    void editor();
    void savedDeck();
    void save();
    void enterSettings(int tab=0);
    void settings();
    void splash();
    void backdrop();
    void activate(int);
    void showMenu();
    void playfield();
    void hud(float left,float width);
    std::weak_ptr<const Silhouette> outlineSource;
    SDL_Texture* outline=nullptr;
    void silhouette(float left,float top,float width,float height,ImU32 glow);
    float sceneAge=0;
    Panel lastScene=Panel::Home;
    void results();
    void overlay();
    void fullscreen();
    int menuIndex=0,tab=0;
    bool keyboard=true;
    std::array<float,4> glow={1,0,0,0};
    Webcam webcam;
    Phone phone;
    Tracker tracker;
    std::vector<CameraChoice> cameras;
    std::vector<unsigned char> frameBytes;
    SDL_Texture *cameraTexture=nullptr, *retired=nullptr;
    int frameWidth=0,frameHeight=0,selected=0;
    Uint64 frameStamp=0,lastFound=0,lastRun=0,started=0;
    bool demo=false,preview=false,online=false,resuming=false;
    float demoX=.5f,demoGoal=.5f;
    float countdownX=276, driftX=0, driftY=0;
    Detection person{};
    int bubbleLane=-1;
    float bubbleX=0,bubbleY=0,bubbleTime=0;
    string fault;
    void refresh();
    void connect(bool testOnly=false,bool simulate=false,bool resume=false);
    void disconnect();
    void choosePlayer(float x=-1,float y=-1);
    void failure(string);
    void pause();
    void resume();
    void showFrame(const unsigned char*,int,int);
    bool cameraTick(float);
    void observe(const Detection&,bool mirrored);
    void playTick(float,bool fresh);
    bool live() const {return panel==Panel::Play || panel==Panel::Preview;}
    int runTests(const fs::path&);
};
