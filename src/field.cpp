#include "glass.h"

using std::to_string;
namespace {
constexpr ImU32 aqua=rgb(0x56e4ff),green=rgb(0x43ff65);
float out(float t) {
    float k=1-std::clamp(t,0.f,1.f);
    return 1-k*k*k;
}
string advice(Stance state,const Detection& p){
    switch(state){
        case Stance::Missing:return "Đứng trước camera để thấy trọn người";
        case Stance::Partial:return "Lùi lại để thấy rõ từ đầu đến hai bàn chân";
        case Stance::Far:return "Tiến lại gần hơn một chút";
        case Stance::Stand:return "Đứng thẳng, đặt cả hai chân xuống sàn";
        case Stance::Feet:
            if(footY(p)<.84f || footY(p)>.955f)return "Chỉnh góc máy để bàn chân nằm trên ô sáng";
            return "Đặt cả hai chân trong cùng một ô";
        default:return "";
    }
}
void ray(App& a,float x,float y){
    for(auto [thick,alpha]:{std::pair{34,12},{23,21},{13,51},{8,76},{5,103}}){
        a.line(x,y,x,902,rgb(0x149dff,alpha),float(thick));
    }
    a.line(x,y,x,902,rgb(0xa9f7ff,220),4);
    a.line(x,y,x,902,rgb(0xf6ffff,235),1.8f);
}
void watch(App& a,float fraction){
    using namespace glass;
    constexpr float x=1411,y=69;
    bool urgent=a.game.remaining<=3;
    auto color=urgent?rgb(0xff8c72):rgb(0x17e1ff);
    panel(a,Halo,x,y,92,92);
    a.circle(x,y,47,0,rgb(0x5098e5,82),9);
    for(int i=4;i>=1;--i)a.dial(x,y,47,fraction,opacity(color,16),9+i*4.f);
    a.dial(x,y,47,fraction,color,8);
    a.dial(x,y,47,fraction,opacity(white,70),2);
    float angle=6.283185f*fraction-1.5708f;
    a.circle(x+47*std::cos(angle),y+47*std::sin(angle),3,rgb(0xd8ffff));
    int seconds=int(std::ceil(a.game.remaining));
    a.icon(Icon::Watch,x-29,y,32);
    a.text(to_string(seconds)+"s",x+14,y,seconds>=100?24:33,urgent?color:white,.5f,true,true);
}
void callout(App& a,float left,float width,int lane,bool result){
    using namespace glass;
    bool bad=result && !a.game.correct();
    auto color=bad?rgb(0xff8267):green;
    float h=900.f;
    if(!a.demo && a.frameWidth>0)h=width*a.frameHeight/a.frameWidth;
    float center=left+width*a.person.x;
    int side=(lane==2 || center>1110)?-1:1;
    float tipX=center+side*98,tipY=418;
    if(a.person.pose){
        // Follow the outer arm rather than the loose person-detector box.
        const auto& pose=*a.person.pose;
        const auto& j=pose.joints;
        auto arm=[&](int i){
            float x=.56f*j[i].x+.44f*j[i+2].x;
            return left+width*(a.person.mirrored?1-x:x);
        };
        float edge=side>0?std::max(arm(13),arm(14)):std::min(arm(13),arm(14));
        tipX=edge+side*20;
        tipY=(900-h)/2+h*(.29f*(j[13].y+j[14].y)+.21f*(j[15].y+j[16].y));
        if(side*(tipX-center)<35 || side*(tipX-center)>210)tipX=center+side*98;
        tipY=std::clamp(tipY,353.f,551.f);
    } else if(a.demo) tipX=center+side*167;
    float elapsed=result?a.game.time:a.game.hold*a.game.progress;
    float enter=out(elapsed/.19f);
    float cx=std::clamp(tipX+side*(174-12*(1-enter)),140.f,1460.f);
    float cy=tipY-89+14*(1-enter)+2*std::sin(a.clock*2.7f);
    float edgeX=cx-110*side;
    for(int k=3;k>0;k--){
        a.line(tipX,tipY,edgeX,cy+34,opacity(color,27),6*k);
        a.circle(tipX,tipY,4+4*k,opacity(color,23));
    }
    V tip=a.pos(tipX,tipY),upper=a.pos(edgeX+4*side,cy+33),lower=a.pos(edgeX+10*side,cy+57);
    a.dl->AddTriangleFilled(tip,upper,lower,opacity(color,177));
    a.dl->AddLine(tip,upper,white,2.6f*a.scale);
    a.dl->AddLine(tip,lower,white,2.6f*a.scale);
    a.circle(tipX,tipY,6,white);
    panel(a,bad?Retry:Arrow,cx,cy,224,165);
    if(result){
        a.circle(cx,cy-43,22,white);
        a.icon(bad?Icon::X:Icon::Check,cx,cy-43,25,bad?rgb(0xc82c26):rgb(0x07903c));
        a.text(bad?"Chưa đúng":"Chính xác!",cx,cy+4,31,white,.5f,true,true);
        a.text(bad?("Đáp án "+string(letters[a.game.q().key])):"+100 điểm",cx,cy+45,27,white,.5f,false);
        return;
    }
    a.circle(cx-61,cy-51,17,white);
    a.icon(Icon::Check,cx-61,cy-51,21,rgb(0x098649));
    a.text("Chọn "+string(letters[lane]),cx+17,cy-51,35,white,.5f,true,true);
    a.text("Xác nhận sau",cx,cy-10,24,white,.5f,false,true);
    a.circle(cx,cy+38,29,rgb(0x053527,68),rgb(0x85d6e7,100),5);
    a.dial(cx,cy+38,29,1-a.game.progress,rgb(0x85eaff),5);
    a.dial(cx,cy+38,29,a.game.progress,white,5);
    int count=std::max(1,int(std::ceil((1-a.game.progress)*a.game.hold)));
    a.text(to_string(count),cx,cy+38,40,white,.5f,true,true);
}
}

void App::playfield() {
    using namespace glass;
    float width=1600,h=900;
    if(!demo && cameraTexture){
        width=std::min(1600.f,900.f*frameWidth/frameHeight);
        h=width*frameHeight/frameWidth;
    }
    const float left=(1600-width)*.5f,top=(900-h)*.5f;
    const bool prep=preview || resuming || game.phase==Phase::Align || game.phase==Phase::Countdown;
    const bool reveal=!prep && game.phase==Phase::Reveal;
    int here=footLane(person);
    if(!cameraTexture || left>.1f || top>.1f)backdrop();
    if(!demo && cameraTexture){
        auto id=ImTextureID(uintptr_t(cameraTexture));
        auto uv=[&](int i,int j){return V(options.mirror?1-i/5.f:i/5.f,j/3.f);};
        for(int i=0;i<5;++i)for(int j=0;j<3;++j)
            dl->AddImage(id,pos(left+i*width/5,top+j*h/3),pos(left+(i+1)*width/5,top+(j+1)*h/3),
                         uv(i,j),uv(i+1,j+1));
    }
    // Darken only the edges. Preserve the image and its aspect ratio across
    // the full sensing area; the floor plates lie under the foreground mask.
    auto grade=[&](float y0,float y1,int a,int b) {
        auto upper=rgb(0x061232,a),lower=rgb(0x061232,b);
        dl->AddRectFilledMultiColor(pos(0,y0),pos(1600,y1),upper,upper,lower,lower);
    };
    grade(578,900,0,103);
    grade(0,70,222,210);
    grade(70,132,210,141);
    grade(132,202,141,0);
    float enter=out(sceneAge/.33f);
    float phaseIn=prep?1:out(game.time/.29f);
    float clear=(!prep && !reveal)?1-phaseIn:0;
    float lift[3],cx[3];
    bool selected[3],wrong[3];
    // Link narrow or portrait sources to the corresponding wide answer labels.
    float strip=std::max(1230.f,width);
    for(int i=1;i<3;i++){
        float x=left+width*i/3;
        ray(*this,x,142);
        if(width<strip-1){
            float end=(1600-strip)*.5f+i*strip/3;
            line(x,715,end,815,opacity(aqua,120),4);
        }
    }
    for(int i=0;i<3;i++) {
        cx[i]=800+(i-1)*strip/3;
        bool held=!prep && !reveal && i==game.zone && here==i;
        selected[i]=reveal?game.q().key==i:held || (prep && here==i);
        wrong[i]=reveal && game.choice==i && !selected[i];
        bool over=demo && !prep && !reveal && hit(cx[i]-246,743,492,135);
        if(over && clicked){game.armed=true;demoGoal=(i+.5f)/3;}
        float t=held?game.progress*game.hold:game.time;
        lift[i]=(selected[i]||wrong[i])?out(t/.18f)*7.f:(over?5.f:0.f);
        lift[i]-=18.f*clear;
        glass::floor(*this,i,wrong[i]?Mistake:selected[i]?Selected:Pad,cx[i],strip/3-31,
                     lift[i],held?game.progress:0,enter);
    }
    if(demo) {
        float x=demoX*1600;
        float bob=std::sin(clock*3.5f);
        dl->AddEllipseFilled(pos(x,760),{scale*(154+bob*6),20*scale},rgb(0x030635,115));
        pic("hero",x-276,196+11*bob,552,552,white,(demoGoal-demoX)*.6f,x,462);
    } else if(cameraTexture && person.pose) {
        silhouette(left,top,width,h,here<0?aqua:reveal && !game.correct()?danger:green);
    }

    // Use a separate, upright text plane so perspective never foreshortens
    // long Vietnamese answer strings or the diacritics close to the rim.
    for(int i=0;i<3;i++){
        float y=815-lift[i]+(1-enter)*94;
        bool ok=selected[i];
        ImU32 inkColor=wrong[i]?rgb(0xd63c30):ok?rgb(0x00ae4b):rgb(0x1753a3);
        if(prep){
            circle(cx[i],y,34,rgb(0xf0ffff,235));
            text(letters[i],cx[i],y-1,47,inkColor);
        } else {
            const auto& answer=game.q().answers[i];
            float length=heavy->CalcTextSizeA(std::round(41*scale),FLT_MAX,0,answer.c_str()).x/scale;
            float maxWidth=strip/3-159;
            float dx=std::min(maxWidth,length)*.5f+15;
            float bx=cx[i]-dx;
            circle(bx,y+2,32,rgb(0x0d2a51,77));
            circle(bx,y,32,rgb(0xf0ffff,242));
            text(letters[i],bx,y-1,48,inkColor);
            fit(answer,cx[i]+45,y,maxWidth,93,41,3);
        }
    }
    hud(left,width);
}

void App::hud(float left,float width){
    using namespace glass;
    Stance state=stance(person);
    bool ready=state==Stance::Ready;
    bool wait=!demo && !cameraTexture;
    bool prep=preview || resuming || game.phase==Phase::Align || game.phase==Phase::Countdown;
    bool reveal=!prep && game.phase==Phase::Reveal;
    bool gap=!demo && frameStamp && SDL_GetTicksNS()-frameStamp>SDL_MS_TO_NS(470);
    // The camera is still visible behind the glass as it floats into place.
    float y=-45.f*(1-out(sceneAge/.32f));
    if(!prep && !reveal)y-=24*(1-out(game.time/.29f));
    pic("brandLight",32,26,201,42);
    if(prep){
        string title=preview?"Xem thử camera":resuming?"Tiếp tục lượt chơi":
            game.phase==Phase::Countdown?"Chuẩn bị!":ready?"Đã vào vị trí":"Đứng vào ô sáng";
        glass::panel(*this,Header,800,87+y,940,108);
        text(wait?"Đang kết nối camera…":title,800,65+y,37,white,.5f,true,true);
        string tip=demo?"Dùng A, W, D hoặc các phím mũi tên để chọn ô.":
                   ready?"Bước sang ô đáp án và giữ "+to_string(game.hold)+" giây.":advice(state,person);
        text(tip,800,108+y,27,rgb(0xe1f9ff),.5f,false,true);
        if(preview){
            if(button("Quay lại",28,80,174,54,false,Icon::Left)){enterSettings(1);return;}
            if(button("Chơi ngay",1343,36,223,66,ready,Icon::Next,ready)){
                preview=false;panel=Panel::Play;game.begin(deck,options);return;
            }
        }else if(!resuming && game.phase==Phase::Countdown) {
            float t=game.time-std::floor(game.time);
            int n=std::max(1,3-int(game.time));
            float r=99+13*std::exp(-8*t);
            glass::panel(*this,Halo,countdownX,411,2*r,2*r);
            circle(countdownX,411,r+37*t,0,opacity(aqua,int((1-t)*152)),3);
            circle(countdownX,411,r,rgb(0x042966,138),opacity(white,80),8);
            dial(countdownX,411,r,1-t,aqua,9);
            text(to_string(n),countdownX,407,139,white,.5f,true,true);
        }
        if(wait || (state==Stance::Missing && !gap)){
            glass::panel(*this,Notice,800,431,544,69);
            icon(Icon::Video,578,431,33,aqua);
            text(wait?"Đang chờ hình ảnh":"Lùi lại để camera thấy toàn thân",829,431,26);
        }
    } else {
        icon(Icon::Trophy,50,99,29,aqua);
        text(to_string(game.points)+" điểm",78,99,25,white,0,true,true);
        glass::panel(*this,Header,800,88+y,932,108);
        bool compact=heavy->CalcTextSizeA(std::round(52*scale),FLT_MAX,0,game.q().text.c_str()).x/scale>701;
        if(!compact)for(int n:{1,-1}){
            line(800+n*414,109+y,800+n*374,109+y,rgb(0x4ac8ff,194),4);
            line(800+n*366,109+y,800+n*349,109+y,rgb(0x43baff,146),4);
        }
        glass::panel(*this,Counter,800,36+y,205,42);
        text("Câu "+to_string(game.index+1)+" / "+to_string(game.order.size()),800,36+y,29,white,.5f,true,true);
        fit(game.q().text,800,92+y,compact?803:701,79,52,3);
        watch(*this,game.remaining/game.seconds);
    }
    if(!preview){
        if(roundButton(Icon::Pause,1540,42)){pause();return;}
        if(roundButton(Icon::Full,1540,106))fullscreen();
    }
    if(gap || (!prep && reveal && game.choice<0)){
        glass::panel(*this,Notice,800,236,502,73);
        text(gap?"Đang chờ camera…":"Hết giờ!   Đáp án "+string(letters[game.q().key]),800,236,32);
    } else if(reveal){
        announce();
        if(person.confidence>0)callout(*this,left,width,game.choice,true);
        else {
            glass::panel(*this,Notice,800,235,513,71);
            text(game.correct()?"Chính xác!    +100 điểm":"Đáp án đúng là "+string(letters[game.q().key]),800,235,34);
        }
    } else if(!prep && game.zone>=0 && ready) {
        callout(*this,left,width,game.zone,false);
    } else if(!prep) {
        string guide;
        if(!ready && !demo)guide=advice(state,person);
        else if(!game.armed)guide=demo?"Dùng A, W, D hoặc bấm vào ô trả lời":
            game.time<2.25f?"Bước sang ô đáp án":"Muốn chọn ô này? Bước sang ô khác rồi quay lại";
        if(!guide.empty()){
            // Place the cue on the free side, never on the player's legs.
            float px=left+person.x*width;
            float x=person.confidence<=0?800:px>=790?291:1309;
            float w=guide.size()<=31?400:517;
            glass::panel(*this,Notice,x,634,w,82);
            icon(demo?Icon::Keys:Icon::Step,x-w/2+42,634,33,aqua);
            fit(guide,x+23,634,w-100,66,26,2);
        }
    }
}
void App::announce(){
    if(!game.correct())return;
    float t=game.time;
    for(int i=0;i<44;i++){
        float x=800+(i%2?1:-1)*(268+t*(133+i*83%384));
        float y=186+16+t*(490*t-96-(i%13)*24);
        if(y<154 || y>711)continue;
        float a=i+t*6;
        line(x,y,x+std::cos(a)*14,y+std::sin(a)*14,i%4?hues[i%3]:green,6);
    }
}
