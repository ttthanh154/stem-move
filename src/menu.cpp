#include "app.h"
using std::to_string;

void App::backdrop(){
    // Subdivide to keep UV interpolation in range on SDL's software renderer.
    auto id=ImTextureID(uintptr_t(tex(panel==Panel::Home || panel==Panel::Result?"court":"venue")));
    for(int i=0;i<5;i++)for(int j=0;j<3;j++)
        dl->AddImage(id,pos(i*320,j*300),pos((i+1)*320,(j+1)*300),
                     {i/5.f,j/3.f},{(i+1)/5.f,(j+1)/3.f});
}
void App::specks(float x,float y,float radius,float phase) {
    // A few pieces of paper spinning through the air. All motion comes from
    // the presentation clock, independently of the camera and score timer.
    for(int i=0;i<26;++i){
        float a=i*2.39f+.06f*phase,d=radius*(.74f+.37f*((i*41)%19)/19);
        float f=1.8f*phase+i*1.86f,rot=.92f*phase+i*23;
        float cx=x+d*std::cos(a)*1.18f,cy=y+d*std::sin(a)*.87f+16*std::sin(f);
        if(cx<726 || cy<14 || cy>841 || (cx>1360 && cy<122))continue;
        float w=3+5*std::abs(std::cos(f)),h=5+4*std::sin(i*1.7f);
        auto p=[&](float u,float v){return pos(cx+u*std::cos(rot)-v*std::sin(rot),cy+u*std::sin(rot)+v*std::cos(rot));};
        dl->AddQuadFilled(p(-w,0),p(0,-h),p(w,0),p(0,h),i%4==0?lime:i%3==0?white:hues[i%3]);
    }
}
void App::splash(){
    float beat=std::sin(clock*2.41f);
    float cx=1101-driftX*.28f,cy=427-driftY*.28f;
    // A moving open track behind the runner.
    auto bend=[&](float radius,float start,float length,ImU32 c,float weight) {
        dl->PathArcTo(pos(cx,cy),radius*scale,start,start+length,128);
        dl->PathStroke(c,0,weight*scale);
    };
    float turn=.065f*clock;
    bend(315,-2.41f,4.82f,rgb(0x090c3b,85),117);
    bend(310,-2.32f+.09f*beat,4.32f,lime,77);
    bend(357,turn-2.6f,3.72f,white,2);
    bend(262,turn+.92f,4.83f,rgb(0xffffff,156),2);
    for(int i=0;i<9;++i)bend(310,2.08f+.073f*i+.09f*beat,.027f,white,76);
    for(int i=0;i<12;++i){
        float t=std::fmod(.52f*clock+.618f*i,1.f);
        float x=679+t*1120,y=632+(i%6-3)*93-t*462;
        if(i>=6){x-=120;y+=258;}
        if(x<718 || y<112)continue;
        float len=47+38*std::sin(i*41.f);
        line(x,y,x+len,y-len*.46f,rgb(0xdfeeff,int(119*std::sin(t*3.14159f))),i%3+1);
    }
    specks(cx,cy,399,clock);
    const float jump=std::sin(clock*2.38f);
    for(int i=0;i<3;++i){
        float x=871+168*i, y=739+(i-1)*-13;
        float rise=std::max(0.f,std::sin(clock*2.38f-1.56f*i+1.56f))*9;
        y-=rise;
        auto quad=[&](float dy,ImU32 c,float w=0) {
            V p[]={pos(x-36,y+dy),pos(x+100,y+dy-10),pos(x+47,y+dy+64),pos(x-115,y+dy+76)};
            if(w==0)dl->AddConvexPolyFilled(p,4,c);
            else dl->AddPolyline(p,4,c,ImDrawFlags_Closed,w*scale);
        };
        quad(17,rgb(0x080f36,188));quad(12,hues[i]);quad(9,rgb(0x0d1744));
        quad(0,hues[i]);quad(0,opacity(white,208),1.8f);
        text(letters[i],x-1,y+32,54,ink);
    }
    float jumpY=-13*jump;
    pic("hero",cx-378+driftX,10+jumpY+driftY,756,756,white,.034f*beat+.0015f*driftX,cx,cy);
    // The original wordmark's slope is repeated in the controls and ribbons.
    brand(117,46,235);
    text("ĐỐ VUI VẬN ĐỘNG",415,73,23,hint,0);
    if(roundButton(options.audio?Icon::Volume:Icon::Mute,1417,66)){
        options.audio=!options.audio;save();sound(Sound::Select);
    }
    if(roundButton(Icon::Full,1491,66))fullscreen();
    pic("wordmark",83,159,637,244);
    icon(Icon::Stack,127,460,30,lime);
    text(to_string(options.count)+" câu hỏi",157,460,29,white,0,false);
    circle(328,461,3,hint);
    icon(Icon::Watch,377,460,30,lime);
    text(to_string(options.seconds)+" giây / câu",404,460,29,white,0,false);
    auto over=[&](int i,float x,float y,float w,float h) {
        bool hot=hit(x,y,w,h);
        if(hot && (!keyboard || clicked))menuIndex=i;
        return hot && clicked;
    };
    float offset=glow[0]*6;
    bool start=over(0,96,522,524,104);
    slab(96,529,524,101,19,rgb(0x95ca16));
    slab(96,525-offset,524,101,19,lime);
    icon(Icon::Next,169,575-offset,41,ink);
    text("Chơi ngay",221,575-offset,46,ink,0);
    for(int i=0;i<3;i++){
        float x=504+i*24+8*glow[0],y=575-offset;
        ImU32 col=opacity(ink,62+i*80);
        dl->PathLineTo(pos(x,y-16));dl->PathLineTo(pos(x+13,y));dl->PathLineTo(pos(x,y+16));
        dl->PathStroke(col,0,5*scale);
    }
    if(start){activate(0);return;}
    for(int i=1;i<3;i++){
        float x=i==1?108:381,w=i==1?250:217;
        bool chosen=over(i,x,651,w,73);
        float y=688-3*glow[i];
        ImU32 col=menuIndex==i?lime:white;
        icon(i==1?Icon::Settings:Icon::Power,x+35,y,31,col);
        text(i==1?"Cài đặt":"Thoát",x+70,y,33,col,0);
        if(chosen){activate(i);return;}
    }
    line(355,669,355,706,rgb(0x3e4964),2);
    bool trial=over(3,94,782,456,78);
    ImU32 c=menuIndex==3?lime:hint;
    icon(Icon::Keys,125,818,32,c);
    text("Chơi thử bằng phím",163,818,27,c,0,false);
    icon(Icon::Arrow,398+glow[3]*7,818,22,c);
    if(trial)activate(3);
}
void App::overlay(){
    if(panel==Panel::Pause) {
        modal(462,163,676,574,"Tạm dừng");
        text("Câu "+to_string(game.index+1)+" / "+to_string(game.order.size())+"    •    "+to_string(game.points)+" điểm",800,320,31,hint);
        if(button("Tiếp tục",531,372,538,80,true,Icon::Next)){resume();return;}
        if(button("Chơi lại",531,480,538,78,false,Icon::Restart)){connect(false,demo);return;}
        if(button("Về menu",531,588,538,78))showMenu();
    } else {
        modal(392,148,816,604,"Kiểm tra camera");
        fit(fault,800,344,697,146,32,4);
        if(button("Cài đặt camera",450,445,362,72,true,Icon::Video)){enterSettings(1);return;}
        if(button("Thử lại",836,445,314,72,false,Icon::Restart)){connect(preview,false,resuming);return;}
        if(button("Chơi thử bằng phím",450,545,700,72,false,Icon::Keys)){connect(false,true);return;}
        if(hit(615,640,370,67) && clicked)showMenu();
        text("Về menu",800,674,29,hint);
    }
}
void App::results(){
    float k=std::clamp(game.time,0.f,1.f);
    int n=int(game.order.size()),correct=game.points/100;
    bool perfect=correct==n;
    brand(117,46,235);
    text("KẾT QUẢ",102,229,30,lime,0);
    line(280,229,544,229,rgb(0x8393ce,128),2);
    text(perfect?"Điểm tuyệt đối!":"Hoàn thành!",93,319,80,white,0);
    text(to_string(int(std::round(game.points*(1-(1-k)*(1-k)*(1-k)))))+" điểm",90,456,108,lime,0);
    text("Trả lời đúng "+to_string(correct)+" / "+to_string(n)+" câu",100,561,39,hint,0,false);
    float r=280+30*std::sin(k*1.57f);
    circle(1136,431,r,rgb(0x162588,155),lime,18);
    specks(1136,431,362,clock*2);
    float h=611.f-68*(1-k);
    pic("trophy",1136-h*3.f/7,432-h/2+8*std::sin(clock*3),h*6/7,h);
    if(button("Về menu",102,693,242,78))showMenu();
    else if(button("Chơi lại",360,693,287,78,true,Icon::Restart))connect(false,demo);
}
