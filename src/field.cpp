#include "app.h"
using std::to_string;
namespace {
constexpr float topRail=148, padY=752, padHeight=118;
constexpr ImU32 panelColor=rgb(0x0a0f1e,242);
float out(float t) {
    float k=1-std::clamp(t,0.f,1.f);
    return 1-k*k*k;
}
}
void App::playfield(){
    float width=1600,h=900;
    if(!demo && cameraTexture){
        width=std::min(1600.f,900.f*frameWidth/frameHeight);
        h=width*frameHeight/frameWidth;
    }
    const float left=(1600-width)*.5f,top=(900-h)*.5f;
    bool found=person.confidence>0;
    int here=found?Quiz::lane(person.x):-1;
    bool question=!preview && game.phase==Phase::Question && !resuming;
    bool reveal=!preview && game.phase==Phase::Reveal && !resuming;
    if(!cameraTexture || left>.1f || top>.1f)backdrop();
    if(!demo && cameraTexture){
        auto id=ImTextureID(uintptr_t(cameraTexture));
        auto uv=[&](int i,int j){return V(options.mirror?1-i/5.f:i/5.f,j/3.f);};
        for(int i=0;i<5;++i)for(int j=0;j<3;++j)
            dl->AddImage(id,pos(left+i*width/5,top+j*h/3),pos(left+(i+1)*width/5,top+(j+1)*h/3),
                         uv(i,j),uv(i+1,j+1));
        if(left>1)for(float x:{left,left+width})line(x,top,x,900-top,rgb(0xeaf2ff,104),2);
    }
    if(demo) {
        float x=demoX*1600;
        float bob=std::sin(clock*3.5f);
        dl->AddEllipseFilled(pos(x,688),{scale*(145+bob*6),22*scale},rgb(0x071258,94));
        pic("hero",x-236,191+10*bob,472,472,white,(demoGoal-demoX)*.6f,x,432);
    }
    dl->AddRectFilledMultiColor(pos(0,580),pos(1600,900),0,0,rgb(0x030817,218),rgb(0x030817,218));
    dl->AddRectFilledMultiColor(pos(0,topRail),pos(1600,topRail+70),rgb(0x030817,100),rgb(0x030817,100),0,0);
    if(here>=0 && !reveal && (game.zone>=0 || !question)) {
        float x=left+here*width/3;
        auto c=opacity(question?lime:hues[here],81);
        dl->AddRectFilledMultiColor(pos(x,451),pos(x+width/3,776),0,0,c,c);
    }
    // Physical boundaries always use the whole uncut sensor view, including
    // a phone held in portrait orientation. Highlight only the tracked side.
    for(int i=1;i<=2;i++){
        float x=left+width*i/3;
        float y1=std::max(topRail,top),y2=std::min(900-top,padY-3);
        bool active=!reveal && game.zone>=0 && (i==here || i==here+1);
        auto edge=active?lime:white;
        line(x,y1,x,y2,rgb(0x08122a,90),5);
        line(x,y1,x,y2,opacity(edge,active?220:130),active?3:2);
        for(float y=y1;y<y2-10;y+=44)line(x,y,x,y+12,edge,3.5f);
        if(left>3)line(x,y2,1600*i/3.f,817,rgb(0xf5f9ff,98),2);
    }
    if(found && !reveal){
        float cx=left+person.x*width,cy=top+person.y*h;
        float w=std::clamp(person.w*width+23,66.f,518.f),bh=std::clamp(person.h*h+21,115.f,599.f);
        float y0=std::clamp(cy-bh/2,166.f,624.f), y1=std::clamp(cy+bh/2,y0+79,738.f);
        auto c=here<0?hues[1]:lime;
        for(int i:{-1,1})for(int j:{-1,1}){
            float x=std::clamp(cx+i*w*.5f,left+4,left+width-4);
            float y=j<0?y0:y1;
            for(int pass:{0,1}){
                // A short curved viewfinder corner remains visible against
                // both dark clothing and sunlit walls.
                float t=(pass?5.f:9.f)*scale;
                dl->PathLineTo(pos(x-28*i,y));
                dl->PathLineTo(pos(x-11*i,y));
                dl->PathBezierQuadraticCurveTo(pos(x,y),pos(x,y-11*j));
                dl->PathLineTo(pos(x,y-j*32));
                dl->PathStroke(pass?c:rgb(0x041329,128),0,t);
            }
        }
        if(question || preview){
            float y=std::min(727.f,y1+9);
            dl->AddTriangleFilled(pos(cx-12,y-9),pos(cx+12,y-9),pos(cx,y+8),ink);
            dl->AddTriangleFilled(pos(cx-8,y-7),pos(cx+8,y-7),pos(cx,y+4),c);
        }
    }
    hud(left,width);
}
void App::hud(float left,float width) {
    bool found=person.confidence>0;
    int here=found?Quiz::lane(person.x):-1;
    bool wait=!demo && !cameraTexture;
    bool prep=preview || resuming || game.phase==Phase::Align || game.phase==Phase::Countdown;
    bool reveal=!prep && game.phase==Phase::Reveal;
    bool gap=!demo && frameStamp && SDL_GetTicksNS()-frameStamp>SDL_MS_TO_NS(470);
    rect(0,0,1600,topRail,panelColor);
    brand(32,prep && !preview?55:25,166);
    if(prep){
        string title=preview?"Xem thử camera":resuming?"Sẵn sàng tiếp tục?":game.phase==Phase::Countdown?
                     "Chuẩn bị!":found?"Đã nhận diện người chơi":"Đứng vào khung hình";
        text(wait?"Đang kết nối camera…":title,800,51,48);
        text(demo?"Dùng các phím A, W, D hoặc phím mũi tên để chọn ô.":
             "Bước vào ô A, B hoặc C rồi giữ vị trí "+to_string(options.hold)+" giây.",800,108,30,hint,.5f,false);
        if(preview){
            if(button("Quay lại",25,81,178,52,false,Icon::Left)){enterSettings(1);return;}
            if(button("Chơi ngay",1362,42,210,65,found,Icon::Next,found)){
                preview=false;panel=Panel::Play;game.begin(deck,options);return;
            }
        }
        if(wait || (!found && !gap)) {
            rect(480,354,640,148,opacity(ink,231),23);
            circle(800,401,22,0,mutedLine,5);
            dl->PathArcTo(pos(800,401),22*scale,clock*4,clock*4+3.7f,28);
            dl->PathStroke(lime,0,5*scale);
            text(wait?"Đang chờ hình ảnh":"Lùi lại để camera thấy toàn thân",800,459,32);
        } else if(!preview && game.phase==Phase::Countdown && !resuming) {
            float t=game.time-std::floor(game.time);
            int n=std::max(1,3-int(game.time));
            float radius=103+16*std::exp(-8*t);
            circle(countdownX,423,radius+37*t,0,opacity(lime,int((1-t)*197)),4);
            circle(countdownX,423,radius,opacity(ink,229),opacity(white,96),8);
            dial(countdownX,423,radius,1-t,lime,10);
            text(to_string(n),countdownX,421,150,white);
        }
    } else {
        // A continuous broadcast band holds the question and peripheral
        // information. Never lay the question itself over the player.
        line(234,28,210,120,mutedLine,2);
        line(1341,28,1317,120,mutedLine,2);
        string score=to_string(game.points);
        float size=game.points>=10000?41:49;
        float digits=heavy->CalcTextSizeA(std::round(size*scale),FLT_MAX,0,score.c_str()).x/scale;
        icon(Icon::Trophy,104-digits*.5f,106,35,lime);
        text(score,131,105,size,white);
        string counter="CÂU "+to_string(game.index+1)+" / "+to_string(game.order.size());
        text(counter,779,31,25,lime);
        line(582,31,665,31,rgb(0x596078),1.5f);
        line(893,31,976,31,rgb(0x596078),1.5f);
        fit(game.q().text,777,92,1049,93,51,3);
        float timeFrac=game.remaining/game.seconds;
        bool last=game.remaining<=3;
        auto c=last?danger:lime;
        float ty=73;
        if(last && !reveal)circle(1422,ty,59,rgb(0xff3366,int(42+25*std::sin(clock*9))));
        circle(1422,ty,50,0,rgb(0x353e51),8);
        dial(1422,ty,50,timeFrac,c,8);
        text(to_string(int(std::ceil(game.remaining)))+"s",1422,ty,game.remaining>99?31:39,last?danger:white);
        int count=int(game.order.size()),index=game.index;
        float unit=1600.f/count;
        for(int i=0;i<count;++i) {
            float w=unit-(count==1?0:std::min(4.f,unit*.18f));
            rect(unit*i,topRail-5,w,5,i<index?rgb(0x7f8b9d):i==index?lime:rgb(0x3b455b));
        }
    }
    if(!preview) {
        if(demo){
            slab(28,170,170,45,9,rgb(0x081020,212));
            icon(Icon::Keys,60,193,23,lime);
            text("Chơi thử",85,193,23,white,0);
        }
        if(roundButton(Icon::Pause,1540,42)){pause();return;}
        if(roundButton(Icon::Full,1540,106))fullscreen();
    }
    // Keep the answer at teaching distance, independent of source aspect.
    for(int i=0;i<3;++i) {
        float cx=268+532*i;
        bool held=!prep && !reveal && i==game.zone && here==i;
        bool target=reveal?game.q().key==i:held || (prep && here==i);
        bool wrong=reveal && game.choice==i && !target;
        auto color=wrong?danger:target && !prep?lime:hues[i];
        float h=padHeight, w=510;
        float raise=target?14:0;
        if(held)raise*=out(game.progress*game.hold/.16f);
        float y=padY-raise,x=cx-w*.5f;
        if(left>44) {
            float xx=left+(i+.5f)*width/3;
            circle(xx,708,22,here==i?color:ink,color,2);
            text(letters[i],xx,708,26,here==i?ink:color);
        }
        bool focus=demo && !reveal && !prep && hit(x,y,w,h);
        if(focus && clicked){game.armed=true;demoGoal=(i+.5f)/3;}
        bool correct=reveal && target;
        auto bg=correct?lime:wrong?rgb(0x451427):held?rgb(0x182412):focus?rgb(0x1b2842):panelColor;
        float slant=22;
        slab(x,y+9,w,h,slant,rgb(0x020616,156));
        slab(x,y,w,h,slant,bg,target||wrong?color:rgb(0xe6eeff,98),target?4:1.5f);
        if(prep){
            if(target)slab(x,y,w,h,slant,color);
            text(letters[i],cx,y+h*.5f,65,target?ink:color);
        } else {
            slab(x,y,126,h,slant,correct?ink:color);
            text(letters[i],x+62,y+h*.5f,62,correct?lime:ink);
            fit(game.q().answers[i],cx+53,y+h*.5f,349,h-17,42,3,correct?ink:white);
        }
        if(held) {
            rect(x,y+h+3,w-slant,9,rgb(0x162014),3);
            if(game.progress>0)rect(x,y+h+3,(w-slant)*game.progress,9,lime,3);
            float by=left>44?631:679;
            int t=std::max(1,int(std::ceil((1-game.progress)*game.hold)));
            // Keep the time remaining directly above the active answer.
            rect(cx-147,by-41,294,82,opacity(ink,246),44,lime,2.5f);
            circle(cx-101,by,29,0,rgb(0x3f4c47),5);
            dial(cx-101,by,29,game.progress,lime,5);
            text(to_string(t)+"s",cx-101,by,26);
            text("Chọn "+string(letters[i]),cx+31,by,36,lime);
        }
    }
    if(gap){
        rect(525,371,550,108,rgb(0x081020,239),24);
        text("Đang chờ camera…",800,425,39,hues[1]);
    } else if(reveal){
        announce();
    } else if(!prep && game.zone<0) {
        string guide;
        if(!found)guide="Hãy bước vào khung hình";
        else if(here<0)guide="Bước hẳn vào một ô, tránh đứng trên vạch";
        else if(!game.armed)guide=demo?"Dùng A, W, D hoặc bấm vào ô trả lời":
            game.time<2.15f?"Bước vào ô đáp án":"Đã đúng ô? Dịch nhẹ sang bên để chọn";
        if(!guide.empty()){
            float w=guide.size()<36?458:678, y=left>44?631:678;
            rect(800-w/2,y-31,w,62,opacity(ink,227),32);
            icon(demo?Icon::Keys:Icon::Step,800-w/2+44,y,31,lime);
            fit(guide,824,y,w-100,54,28,1);
        }
    }
}
void App::announce(){
    float t=game.time;
    bool ok=game.correct();
    ImU32 color=ok?lime:danger;
    float y=235-28*(1-out(t/.27f));
    if(ok)for(int i=0;i<54;i++){
        float x=800+(i%2?1:-1)*(268+t*(133+i*83%384));
        float dy=y+16+t*(490*t-96-(i%13)*24);
        if(dy<topRail+5 || dy>711)continue;
        float a=i+t*6;
        line(x,dy,x+std::cos(a)*14,dy+std::sin(a)*14,i%4?hues[i%3]:lime,6);
    }
    slab(498,y-39,604,105,20,ink);
    slab(498,y-46,604,105,20,color);
    circle(575,y+7,32,ink);
    icon(ok?Icon::Check:game.choice<0?Icon::Watch:Icon::X,575,y+7,41,color);
    if(ok) {
        text("Chính xác!",752,y+6,48,ink);
        line(896,y-20,884,y+34,opacity(ink,110),2);
        text("+100",980,y+6,47,ink);
    } else {
        text(game.choice<0?"Hết giờ":"Chưa đúng",829,y+6,50,ink);
        float w=567;
        rect(800-w/2,y+77,w,83,opacity(ink,242),14);
        fit("Đáp án "+string(letters[game.q().key])+"  •  "+game.q().answers[game.q().key],800,y+118,w-34,78,31,2,lime);
    }
}
