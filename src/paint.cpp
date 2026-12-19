#include "app.h"
#include <cfloat>

void App::line(float x,float y,float u,float v,ImU32 c,float w) {
    dl->AddLine(pos(x,y),pos(u,v),c,w*scale);
}
void App::rect(float x,float y,float w,float h,ImU32 c,float r,ImU32 stroke,float t) {
    if(c) dl->AddRectFilled(pos(x,y),pos(x+w,y+h),c,r*scale);
    if(stroke) dl->AddRect(pos(x,y),pos(x+w,y+h),stroke,r*scale,0,t*scale);
}
void App::circle(float x,float y,float r,ImU32 c,ImU32 stroke,float t) {
    if(c) dl->AddCircleFilled(pos(x,y),r*scale,c,40);
    if(stroke) dl->AddCircle(pos(x,y),r*scale,stroke,40,t*scale);
}
void App::pic(const string& name,float x,float y,float w,float h,ImU32 tint,float angle,float px,float py) {
    auto id=(ImTextureID)(uintptr_t)tex(name);
    // Keep triangles small on the fixed-point SDL software backend.
    // A single full-size triangle can overflow its interpolation math at
    // desktop resolutions and hide large sprites entirely. Share vertices
    // at all tile boundaries, including during rotation.
    float s=std::sin(angle),c=std::cos(angle);
    auto point=[&](float u,float v) {
        float a=x+w*u,b=y+h*v;
        if(!angle)return pos(a,b);
        return pos(px+c*(a-px)-s*(b-py),py+s*(a-px)+c*(b-py));
    };
    int tiles=std::max(1,int(std::ceil(std::max(w,h)*scale/300.f)));
    for(int i=0;i<tiles;i++)for(int j=0;j<tiles;j++){
        float u=float(i)/tiles,v=float(j)/tiles,r=(i+1.f)/tiles,b=(j+1.f)/tiles;
        if(!angle)dl->AddImage(id,point(u,v),point(r,b),{u,v},{r,b},tint);
        else dl->AddImageQuad(id,point(u,v),point(r,v),point(r,b),point(u,b),{u,v},{r,v},{r,b},{u,b},tint);
    }
}
void App::text(const string& value,float x,float y,float size,ImU32 color,float anchor,bool thick,bool shadow) {
    auto font=thick?heavy:bold;
    auto f=std::round(size*scale);
    auto origin=pos(x,y);
    origin.x=roundf(origin.x-anchor*font->CalcTextSizeA(f,FLT_MAX,0,value.c_str()).x);
    origin.y=roundf(origin.y-f*.52f);
    if(shadow) dl->AddText(font,f,{origin.x,origin.y+std::max(1.f,f*.055f)},rgb(0x010a31,(color>>24)/2),value.c_str());
    dl->AddText(font,f,origin,color,value.c_str());
}
// Fit long custom questions and answers by measuring glyphs, including
// unbroken words. Use a small discrete set of sizes to bound atlas usage.
void App::fit(const string& s,float x,float y,float width,float height,float size,int limit,ImU32 color) {
    std::vector<string> lines;
    const char* end=s.c_str()+s.size();
    for(;;size-=2) {
        float f=std::round(size*scale);
        lines.clear();
        auto cur=s.c_str();
        while(cur<end) {
            auto cut=heavy->CalcWordWrapPosition(f,cur,end,width*scale);
            if(cut<=cur) break;
            lines.emplace_back(cur,cut);
            cur=cut;
            while(cur<end && *cur==' ') ++cur;
        }
        if(size<=14 || (int(lines.size())<=limit && size*lines.size()<=height)) break;
    }
    float step=size*.97f;
    for(int i=0;i<int(lines.size());i++)
        text(lines[i],x,y+step*(i-(lines.size()-1)*.5f),size,color,.5f,true,true);
}
bool App::hit(float x,float y,float w,float h) {
    bool inside=mx>=x && mx<x+w && my>=y && my<y+h;
    hovered|=inside;
    return inside;
}
void App::slab(float x,float y,float w,float h,float offset,ImU32 fill,ImU32 border,float t) {
    V p[]={pos(x+offset,y),pos(x+w,y),pos(x+w-offset,y+h),pos(x,y+h)};
    if(fill)dl->AddConvexPolyFilled(p,4,fill);
    if(border)dl->AddPolyline(p,4,border,ImDrawFlags_Closed,t*scale);
}
void App::marker(float x,float y,float h,ImU32 color){
    for(int i=0;i<3;i++)slab(x+i*h*.3f,y-h*.5f,h*.49f,h,h*.28f,color);
}
void App::dial(float x,float y,float r,float part,ImU32 c,float thickness){
    if(part<=.001f)return;
    dl->PathArcTo(pos(x,y),r*scale,-1.5708f,-1.5708f+std::min(part,1.f)*6.283185f,72);
    dl->PathStroke(c,0,thickness*scale);
}
bool App::button(const string& title,float x,float y,float w,float h,bool primary,std::optional<Icon> symbol,bool enabled) {
    bool focus=enabled && hit(x,y,w,h);
    ImU32 fg=!enabled?rgb(0x798196):primary?lime:white;
    ImU32 bg=!enabled?rgb(0xffffff,9):primary?rgb(0xbad8ff,focus?64:39):rgb(0xe3eeff,focus?47:20);
    float lift=focus?2:0;
    rect(x,y-lift,w,h,bg,11,primary?opacity(lime,focus?255:175):rgb(0xe2efff,focus?140:45),1.5f);
    float size=std::min(29.f,h*.49f),len=0,space=symbol?size*1.26f:0;
    do{
        len=heavy->CalcTextSizeA(std::round(size*scale),FLT_MAX,0,title.c_str()).x/scale;
        if(len+space<w-18 || size<=17)break;
        size-=1;
    }while(true);
    if(symbol)icon(*symbol,x+(w-len-space)*.5f+size*.42f,y+h*.5f-lift,size*.84f,fg);
    text(title,x+(w+space)*.5f,y+h*.5f-lift,size,fg);
    return focus && clicked;
}
bool App::roundButton(Icon type,float x,float y) {
    bool over=hit(x-29,y-29,58,58);
    circle(x,y,27,over?lime:rgb(0x081028,128),over?0:rgb(0xffffff,67),1.5f);
    icon(type,x,y,25,over?ink:white);
    return over && clicked;
}
void App::icon(Icon id,float x,float y,float size,ImU32 color) {
    float u=size/24.f;
    auto l=[&](float a,float b,float c,float d,float z=2.5f){line(x+a*u,y+b*u,x+c*u,y+d*u,color,z*u);};
    auto r=[&](float a,float b,float w,float h){rect(x+a*u,y+b*u,w*u,h*u,color,1.4f*u);};
    auto v=[&](float a,float b){return pos(x+a*u,y+b*u);};
    auto arc=[&](float radius,float start,float end){
        dl->PathArcTo(pos(x,y),radius*u*scale,start,end,24);
        dl->PathStroke(color,0,2.4f*u*scale);
    };
    switch(id) {
        case Icon::X: l(-7,-7,7,7);l(7,-7,-7,7);break;
        case Icon::Pause:r(-7,-9,5,18);r(2,-9,5,18);break;
        case Icon::Next:dl->AddTriangleFilled(v(-6,-9),v(10,0),v(-6,9),color);break;
        case Icon::Volume:case Icon::Mute:
            r(-11,-4,6,8);dl->AddQuadFilled(v(-7,-4),v(0,-10),v(0,10),v(-7,4),color);
            if(id==Icon::Mute){l(4,-4,11,4);l(4,4,11,-4);}
            else {arc(5,-.9f,.9f);arc(10,-.8f,.8f);}break;
        case Icon::File:
            rect(x-9*u,y-9*u,18*u,20*u,0,3*u,color,2*u);r(-5,-11,10,5);
            l(-5,-1,5,-1,2);l(-5,4,2,4,2);break;
        case Icon::Left:case Icon::Right:case Icon::Up:case Icon::Down:{
            bool horizontal=id==Icon::Left || id==Icon::Right;
            float dx=horizontal?(id==Icon::Left?-1.f:1.f):0;
            float dy=horizontal?0:(id==Icon::Up?-1.f:1.f);
            l(dx*-9,dy*-9,dx*9,dy*9,3.6f);
            for(int i:{-1,1}) l(dx*10,dy*10,dx*2+dy*i*8,dy*2+dx*i*8,3.6f);
            break;
        }
        case Icon::Full:
            for(int i:{-1,1}) for(int j:{-1,1}) {l(i*9,j*10,i*9,j*4);l(i*9,j*9,i*4,j*9);}break;
        case Icon::Check:l(-9,-1,-3,6,3);l(-4,6,9,-7,3);break;
        case Icon::Plus:l(0,-9,0,9);l(-9,0,9,0);break;
        case Icon::Bin:r(-9,-8,18,2);r(-4,-11,8,3);l(-7,-5,-6,9);l(7,-5,6,9);l(-7,9,7,9);l(0,-3,0,6);break;
        case Icon::Arrow:l(-3,-6,3,0);l(3,0,-3,6);break;
        case Icon::Restart:arc(9,-2.5f,2.7f);l(-8,-11,-8,-4);l(-9,-4,-1,-4);break;
        case Icon::Video:
            rect(x-10*u,y-7*u,14*u,14*u,0,2*u,color,2*u);
            l(4,-2,10,-5);l(10,-5,10,5);l(10,5,4,2);break;
        case Icon::Power:arc(9,-.96f,4.1f);l(0,-10,0,0);break;
        case Icon::Settings:
            circle(x,y,7*u,0,color,2.6f*u);
            circle(x,y,2.8f*u,color);
            for(int i=0;i<8;i++){
                float c=std::cos(i*.7854f),s=std::sin(i*.7854f);
                l(7*c,7*s,10*c,10*s,3.4f);
            }break;
        case Icon::Stack:
            for(int i:{-1,1}) {l(-10,-4,0,-4+i*5,2);l(0,-4+i*5,10,-4,2);}
            for(int j:{0,5}) {l(-10,j,0,j+5,2);l(0,j+5,10,j,2);}break;
        case Icon::Watch:
            circle(x,y+u,8.4f*u,0,color,2*u);
            l(-3,-11,3,-11,2);l(0,1,4,-3,2);l(7,-6,9,-8,2);break;
        case Icon::Keys:
            rect(x-13*u,y-8*u,26*u,16*u,0,3*u,color,1.8f*u);
            for(int i=-2;i<=2;i++)for(int j=0;j<=1;j++)circle(x+i*4.3f*u,y+(-4+3.8f*j)*u,.95f*u,color);
            l(-5,4,5,4,1.8f);break;
        case Icon::Trophy:
            l(-6,-9,6,-9,2);l(0,3,0,8,2);l(-5,9,5,9,2);
            for(int i:{-1,1}){
                l(6*i,-9,6*i,-3,2);l(6*i,-7,10*i,-7,2);
                dl->AddBezierQuadratic(v(10*i,-7),v(10*i,0),v(5*i,-.5f),color,2*u*scale);
            }
            dl->AddBezierCubic(v(-6,-3),v(-6,5),v(6,5),v(6,-3),color,2*u*scale);break;
        case Icon::Step:
            circle(x+2*u,y-9*u,2.4f*u,color);
            l(-3,2,1,-5);l(1,-5,-5,-4);l(-5,-4,-9,0);
            l(1,-5,5,-1);l(5,-1,10,-3);l(-3,2,3,4);l(3,4,5,10);
            l(-3,2,-5,7);l(-5,7,-11,7);break;
        default:break;
    }
}


// Use the entire PY Talents vector lockup on an opaque strip, even if
// the camera feed changes brightness. Only the backing is slanted.
void App::brand(float x,float y,float width) {
    float h=width*313.f/1496.f,pad=width*.0625f,skew=.19f*(h+2*pad);
    slab(x-pad-skew,y-pad,width+2*(pad+skew),h+2*pad,skew,rgb(0xffffff));
    pic(width*scale<=233?"brandSmall":"brand",x,y,width,h,rgb(0xffffff));
}

void App::modal(float x,float y,float w,float h,const string& title) {
    // A single tint preserves the venue lights behind the menu.
    rect(x,y,w,h,rgb(0x070e21,151),22,rgb(0xe5f2ff,75),1.5f);
    line(x+23,y+1,x+w-23,y+1,rgb(0xffffff,45),1);
    marker(x+46,y+55,29,lime);
    text(title,x+96,y+55,41,white,0);
    if(w>=1072)pic("brandLight",x+w-310,y+36,181,181*313.f/1496.f,rgb(0xffffff));
    line(x+1,y+106,x+w-1,y+106,mutedLine,1.25f);
}
