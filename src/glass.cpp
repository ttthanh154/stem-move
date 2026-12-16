#include "glass.h"
#include <stdexcept>
namespace glass {
namespace {
constexpr int margin=38;
struct Recipe {
    int width,height;
    float inset,radius;
    unsigned edge,body;
};
constexpr Recipe surfaces[]={
    {940,108,62,30,0x47ddff,0x0b265b}, // header
    {204,42,17,19,0x65efff,0x1151cf},
    {502,132,0,24,0x57dfff,0x163d7e},
    {502,132,0,24,0x84ff8e,0x04912c},
    {502,132,0,24,0xff957d,0x95253a},
    {222,165,0,31,0xb0ffd3,0x07862a},
    {130,130,0,65,0x47dbff,0x0c213e},
    {514,120,0,27,0,0},
    {546,63,0,30,0x5ed9ff,0x092044},
    {222,165,0,31,0xffc2a8,0x8e2234}
};
float sat(float x){return std::clamp(x,0.f,1.f);}
struct Layer {
    float rgb[3]{}, a=0;
    void paint(unsigned color,float alpha) {
        float t=sat(alpha);
        if(t<=.001f)return;
        for(int i=0;i<3;i++)
            rgb[i]+=(((color>>(16-8*i))&255)-rgb[i])*t;
        a+=(1-a)*t;
    }
    ImU32 value()const{
        if(a<.002f)return 0;
        return IM_COL32(int(rgb[0]/a+.5f),int(rgb[1]/a+.5f),int(rgb[2]/a+.5f),int(a*255+.5f));
    }
};

// Signed distance to the inset polygon, dilated by the bevel radius. Using
// true circular corners keeps the optical rim continuous along the slopes.
float distance(const Recipe& spec,float x,float y) {
    float r=spec.radius, h=spec.height/2.f-r, k=spec.inset/spec.height;
    float hw=spec.width/2.f-r*(std::sqrt(1+k*k)-k);
    x=std::abs(x);
    float t=std::clamp((k*(x-hw+spec.inset*.5f)+y)/(1+k*k),-h,h);
    float dx=x-hw+spec.inset*.5f-k*t,dy=y-t;
    float edge=std::sqrt(dx*dx+dy*dy);
    if(x<hw-spec.inset*.5f+k*std::clamp(y,-h,h)) {
        if(std::abs(y)>h)edge=std::min(edge,std::abs(y)-h);
        else edge=-std::min(edge,h-std::abs(y));
    }
    return edge-r;
}
// Bake once per surface; no blur passes or full-screen intermediates per frame.
ImU32 material(Style style,float x,float y) {
    auto& s=surfaces[style];
    float d=distance(s,x,y);
    if(d>margin-1)return 0;
    float u=std::abs(x)*2/s.width, v=sat(.5f+y/s.height);
    auto soft=[](float z,float size){return std::exp(-z*z/(size*size));};
    float fill=sat(.5f-d);
    Layer c;
    if(style==FloorShade) {
        c.paint(0x03102c,.26f*soft(std::max(0.f,d),19));
        return c.value();
    }
    bool floor=style>=Pad && style<=Mistake;
    bool shine=style==Selected || style==Mistake;
    bool bubble=style==Arrow || style==Retry;
    bool badge=style==Counter;
    if(!floor)c.paint(0x000f2d,.38f*soft(std::max(0.f,d-6),12));
    if(style==Halo) {
        c.paint(0x0f2247,fill*.4f);
        c.paint(0x04bfff,.25f*soft(d,12));
        return c.value();
    }
    float depth=floor?(shine?.60f:.33f):(style==Header?.74f:bubble?.72f:.9f);
    c.paint(s.body,fill*depth);
    c.paint(0x061738,fill*(.16f+.16f*soft(v-.56f,.36f))*(shine || bubble?.20f:floor?.62f:1.f));
    c.paint(s.edge,soft(d,19)*(shine?.64f:bubble?.33f:.17f));
    c.paint(s.edge,soft(d,6)*(shine?.65f:.38f));
    if(badge || style==Header) {
        c.paint(0x005dff,fill*(badge?.38f:.16f));
        c.paint(0x34a8ff,fill*(badge?.65f:.18f)*soft(v, .21f));
        c.paint(0x056cff,fill*.18f*soft(1-u,.1f));
    }
    if(floor) {
        c.paint(s.edge,soft(d,26)*.16f*sat((margin-1-d)/12));
        c.paint(shine?s.edge:0x438fff,fill*.13f*soft(v,.41f));
        c.paint(shine?0x00ff4c:0x0076ff,fill*(shine?.4f:.12f)*soft(1-v,.31f));
    }
    float brightness=soft(v-1,.1f)+soft(u-.74f,.125f)*soft(v,.08f);
    c.paint(s.edge,sat(2.4f-std::abs(d))*.97f);
    c.paint(0xeaffff,sat(1.6f-std::abs(d))*(bubble?.98f:.22f+.6f*brightness));
    c.paint(0xffffff,sat(2.1f-std::abs(d+2))*soft(v,.06f)*.25f);
    c.a*=sat((margin-1-d)/9.f);
    if(c.a<.002f)return 0;
    for(auto& v:c.rgb)v*=sat((margin-1-d)/9.f);
    return c.value();
}
SDL_Texture* surface(App& a,Style style){
    string name="glass-"+std::to_string(int(style));
    auto cached=a.textures.find(name);
    if(cached!=a.textures.end())return cached->second;
    auto& s=surfaces[style];
    int w=s.width+2*margin,h=s.height+2*margin;
    std::vector<ImU32> pixels(w*h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)
        pixels[y*w+x]=material(style,x+.5f-w*.5f,y+.5f-h*.5f);
    auto t=SDL_CreateTexture(a.renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,w,h);
    if(!t || !SDL_UpdateTexture(t,nullptr,pixels.data(),w*4)) {
        if(t)SDL_DestroyTexture(t);
        throw std::runtime_error(SDL_GetError());
    }
    SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);
    SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);
    a.textures[name]=t;
    return t;
}
}
void panel(App& a,Style style,float cx,float cy,float w,float h,float alpha) {
    const auto& s=surfaces[style];
    surface(a,style);
    w*=1+2.f*margin/s.width;
    h*=1+2.f*margin/s.height;
    a.pic("glass-"+std::to_string(int(style)),cx-w/2,cy-h/2,w,h,rgb(0xffffff,int(255*sat(alpha))));
}

// Ground-plane coordinates use a camera one unit from the near edge.
// Each pad has its own off-axis viewport so even the rear corners remain
// inside the physical A / B / C sensor boundaries.
void floor(App& a,int lane,Style style,float center,float width,float lift,float part,float enter){
    const float horizon=147, depth=.181f;
    const float eye=center+(1-lane)*133.f;
    const float nearY=868+(1-enter)*97;
    auto project=[&](float across,float into,float elevation){
        float inv=1/(1+depth*into);
        return a.pos(eye+(center+across*width-eye)*inv,
                     horizon+(nearY-horizon-elevation)*inv);
    };
    auto plane=[&](Style skin,float elevation,int alpha){
        const auto& s=surfaces[skin];
        float mx=margin/float(s.width), my=margin/float(s.height);
        ImTextureID id=(ImTextureID)(uintptr_t)surface(a,skin);
        auto point=[&](float x,float y){
            return project((x-.5f)*(1+2*mx),1+my-y*(1+2*my),elevation);
        };
        // Subdivide in depth for perspective-correct highlights with SDL's
        // affine textured triangles, including the software renderer.
        for(int j=0;j<10;++j)for(int i=0;i<4;++i){
            float u=i*.25f,r=u+.25f,v=j*.1f,b=v+.1f;
            a.dl->AddImageQuad(id,point(u,v),point(r,v),point(r,b),point(u,b),
                               {u,v},{r,v},{r,b},{u,b},rgb(0xffffff,int(alpha*enter)));
        }
    };
    plane(FloorShade,-12,183);
    // The rim has a real near face. Its thickness increases as the selected
    // plate rises above the fixed contact shadow.
    plane(style,lift-7,87);
    plane(style,lift,255);
    if(part>0){
        float t=std::clamp(part,0.f,1.f);
        a.dl->AddLine(project(-.443f,0,lift-2),project(-.443f+.886f*t,0,lift-2),
                       rgb(0xeefffa,235),4*a.scale);
    }
}
} // namespace glass
