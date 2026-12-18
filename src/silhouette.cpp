#include "app.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
constexpr int n=256, supersample=4, resolution=n*supersample;
constexpr float cutoff=120.f, reach=15.f;
// Retain a little of the virtual floor's colour beneath bright shoes. The
// glass appears gradually, with no hard horizontal seam across the shins.
float glass(float y) {
    float t=std::clamp((y-737.f)/57.f,0.f,1.f);
    return t*t*(3-2*t);
}
struct Mask {
    // One separable tent filter suppresses single-pixel fluctuations without
    // throwing away the fractional coverage at hair, fingers and shoe tips.
    std::array<unsigned char,n*n> a{};
    int x0=n-1,y0=n-1,x1=0,y1=0;
    explicit Mask(const Silhouette& p,float pixel) {
        auto row=[](const unsigned char* s){return s[-1]+s[0]*2+s[1];};
        for(int y=1;y<n-1;++y) {
            int first=n,last=0;
            for(int x=1;x<n-1;++x) {
                int i=y*n+x;
                auto m=p.mask.data()+i;
                a[i]=(row(m-n)+2*row(m)+row(m+n)+8)>>4;
                if(a[i]>=cutoff){first=std::min(first,x);last=x;}
            }
            if(last==0) continue;
            x0=std::min(x0,first);x1=std::max(x1,last);
            y0=std::min(y0,y);y1=y;
        }
        if(x1<x0) return;
        int pad=2+int(std::ceil(reach/pixel));
        x0=std::max(0,x0-pad);x1=std::min(n-1,x1+pad);
        y0=std::max(0,y0-pad);y1=std::min(n-1,y1+pad);
    }
};

// Rasterize distances on the inference grid. The zero level set passes between
// samples. Thresholding the input before interpolation makes a 4 px staircase.
bool updateOutline(SDL_Texture* texture,const Mask& mask,float pixel,ImU32 tint,float origin,float span) {
    float outside=reach/pixel+1;
    int radius=int(std::ceil(outside));
    std::vector<float> distance(n*n,outside*outside);
    auto segment=[&](V a,V b) {
        float dx=b.x-a.x,dy=b.y-a.y;
        float inv=1.f/std::max(.00001f,dx*dx+dy*dy);
        int u=std::max(mask.x0,int(a.x)-radius), v=std::min(mask.x1,int(a.x)+radius+1);
        int t=std::max(mask.y0,int(a.y)-radius), w=std::min(mask.y1,int(a.y)+radius+1);
        for(int y=t;y<=w;y++)for(int x=u;x<=v;x++){
            float f=std::clamp(((x-a.x)*dx+(y-a.y)*dy)*inv,0.f,1.f);
            float ex=x-a.x-dx*f,ey=y-a.y-dy*f;
            auto& d=distance[n*y+x];
            d=std::min(d,ex*ex+ey*ey);
        }
    };
    for(int y=mask.y0;y<mask.y1;y++)for(int x=mask.x0;x<mask.x1;x++) {
        auto m=mask.a.data()+n*y+x;
        float a=m[0]-cutoff,b=m[1]-cutoff,c=m[n+1]-cutoff,d=m[n]-cutoff;
        V edge[4];
        int k=0;
        if((a<0)!=(b<0))edge[k++]={x+a/(a-b),float(y)};
        if((b<0)!=(c<0))edge[k++]={float(x+1),y+b/(b-c)};
        if((c<0)!=(d<0))edge[k++]={x+d/(d-c),float(y+1)};
        if((d<0)!=(a<0))edge[k++]={float(x),y+a/(a-d)};
        if(k==4) {
            // Asymptotic decider for opposite corners of a saddle cell.
            if(a*c<b*d)std::swap(edge[1],edge[3]);
            segment(edge[2],edge[3]);
        }
        if(k) segment(edge[0],edge[1]);
    }
    for(int y=mask.y0;y<=mask.y1;y++)for(int x=mask.x0;x<=mask.x1;x++) {
        int i=y*n+x;
        distance[i]=std::sqrt(distance[i])*(mask.a[i]>=cutoff?-pixel:pixel);
    }

    // A bright 3 px core, shifted one pixel toward the background, and a
    // softer falloff on each side. Tint stays unpremultiplied at alpha zero.
    constexpr int steps=16;
    std::array<ImU32,int(reach*steps)+1> colors;
    for(int i=0;i<int(colors.size());i++) {
        float d=float(i)/steps;
        float line=std::clamp(2.1f-d,0.f,1.f);
        float glow=.54f*std::exp(-d*d/45.f)+.29f*std::exp(-d*d/10.f);
        float a=glow+line*(1-glow);
        auto channel=[&](int shift) {
            int c=(tint>>shift)&255;
            return int(c+(255-c)*.40f*line);
        };
        colors[i]=IM_COL32(channel(IM_COL32_R_SHIFT),channel(IM_COL32_G_SHIFT),
                           channel(IM_COL32_B_SHIFT),int(255*a+.5f));
    }
    colors.back()=opacity(tint,0);
    // Upload just the moving subject's bounds; padding keeps all edges
    // transparent and prevents linear sampling from picking up stale pixels.
    SDL_Rect area{0,0,(mask.x1-mask.x0)*supersample+1,(mask.y1-mask.y0)*supersample+1};
    void* bytes=nullptr;
    int pitch=0;
    if(!SDL_LockTexture(texture,&area,&bytes,&pitch))return false;
    int stride=pitch/int(sizeof(ImU32));
    auto dest=static_cast<ImU32*>(bytes);
    std::fill_n(dest+(area.h-1)*stride,area.w,colors.back());
    for(int i=0;i<area.h;i++)dest[i*stride+area.w-1]=colors.back();
    for(int y=mask.y0;y<mask.y1;++y) {
        auto row=dest+(y-mask.y0)*stride*supersample;
        float fade=1-.35f*glass(origin+span*((y+1.f)/n));
        for(int x=mask.x0;x<mask.x1;++x,row+=supersample) {
            const float* f=&distance[n*y+x];
            for(int j=0;j<supersample;++j) {
                auto pixels=row+j*stride;
                float t=(j+.5f)/supersample;
                float l=f[0]+(f[n]-f[0])*t,r=f[1]+(f[n+1]-f[1])*t;
                for(int i=0;i<supersample;++i) {
                    float d=l+(r-l)*((i+.5f)/supersample);
                    int slot=std::min(int(std::abs(d-.85f)*steps+.5f),int(colors.size())-1);
                    ImU32 c=colors[slot];
                    pixels[i]=fade<1?opacity(c,int((c>>IM_COL32_A_SHIFT)*fade+.5f)):c;
                }
            }
        }
    }
    SDL_UnlockTexture(texture);
    return true;
}
} // namespace

void App::silhouette(float left,float top,float width,float height,ImU32 glow) {
    auto layer=person.silhouette;
    if(!layer || !cameraTexture || !person.confidence || width<=0 || height<=0)return;
    float pixel=(layer->width*width+layer->height*height)*(.5f/n);
    if(!std::isfinite(pixel) || pixel<.5f)return;
    Mask mask(*layer,pixel);
    if(mask.x1<mask.x0)return;
    if(!outline) {
        outline=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,
                                  resolution,resolution);
        if(!outline)return;
        SDL_SetTextureBlendMode(outline,SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(outline,SDL_SCALEMODE_LINEAR);
        outlineSource.reset();
    }
    // A reveal can change the accent while the detector holds its last mask.
    constexpr auto tintKey="vn.pytalents.move.outline_rgb";
    auto properties=SDL_GetTextureProperties(outline);
    auto tint=opacity(glow,0);
    if(outlineSource.lock()!=layer || SDL_GetNumberProperty(properties,tintKey,-1)!=tint){
        if(!updateOutline(outline,mask,pixel,tint,top+height*layer->top,height*layer->height))return;
        SDL_SetNumberProperty(properties,tintKey,tint);
        outlineSource=layer;
    }
    // Keep UVs in raw sensor space. Only the destination is reflected, never
    // the pixels or their crop, and the ROI may extend past the frame.
    auto u=[&](int x){return layer->left+layer->width*((x+.5f)/n);};
    auto v=[&](int y){return layer->top+layer->height*((y+.5f)/n);};
    auto place=[&](float s,float t){
        return pos(left+width*(person.mirrored?1-s:s),top+height*t);
    };
    dl->PushClipRect(pos(left,top),pos(left+width,top+height),true);
    // Restore the live camera over virtual floor pads and lane separators.
    // Compress solid interior rows to single spans and feather only perimeter
    // cells. No second camera upload and no readback from the renderer.
    SDL_SetTextureBlendMode(cameraTexture,SDL_BLENDMODE_BLEND);
    dl->PushTexture(ImTextureID(uintptr_t(cameraTexture)));
    auto alpha=[](int p,float fade){
        return IM_COL32(255,255,255,int(std::clamp((p-61)*3,0,255)*fade+.5f));
    };
    // The ungraded centre already contains the original camera image. Avoid
    // resampling it in thin strips (noticeable on software SDL), unless a
    // lane beam is actually crossing the player's silhouette.
    auto overlaps=[&](float x){
        return u(mask.x0)*width<=x+19 && u(mask.x1)*width>=x-19;
    };
    bool beam=overlaps(width/3) || overlaps(2*width/3);
    for(int y=mask.y0;y<mask.y1;++y) {
        float t=std::clamp(v(y),0.f,1.f), b=std::clamp(v(y+1),0.f,1.f);
        float y0=top+t*height,y1=top+b*height;
        if(t>=b || (!beam && y0>202 && y1<578))continue;
        float ft=1-.48f*glass(y0),fb=1-.48f*glass(y1);
        for(int x=mask.x0;x<mask.x1;) {
            auto m=mask.a.data()+y*n+x;
            int first=x++;
            if(m[0]<=61 && m[n]<=61 && m[1]<=61 && m[n+1]<=61)continue;
            if(m[0]>=146 && m[n]>=146 && m[1]>=146 && m[n+1]>=146)
                while(x<mask.x1 && m[x+1-first]>=146 && m[n+x+1-first]>=146)++x;
            float l=std::clamp(u(first),0.f,1.f),r=std::clamp(u(x),0.f,1.f);
            if(l>=r)continue;
            int w=x-first;
            dl->PrimReserve(6,4);
            auto base=dl->_VtxCurrentIdx;
            for(int i:{0,1,2,2,3,0})dl->PrimWriteIdx(ImDrawIdx(base+i));
            dl->PrimWriteVtx(place(l,t),{l,t},alpha(m[0],ft));
            dl->PrimWriteVtx(place(r,t),{r,t},alpha(m[w],ft));
            dl->PrimWriteVtx(place(r,b),{r,b},alpha(m[n+w],fb));
            dl->PrimWriteVtx(place(l,b),{l,b},alpha(m[n],fb));
        }
    }
    dl->PopTexture();
    // Smaller tiles stay within the software renderer's UV precision range.
    int step=std::clamp(int(290/(pixel*scale)),1,70);
    auto id=ImTextureID(uintptr_t(outline));
    for(int y=mask.y0;y<mask.y1;y+=step)for(int x=mask.x0;x<mask.x1;x+=step) {
        int x1=std::min(x+step,mask.x1), y1=std::min(y+step,mask.y1);
        int a=person.mirrored?x1:x, b=person.mirrored?x:x1;
        auto uv=[&](int i,int j){return V{float(i-mask.x0)/n,float(j-mask.y0)/n};};
        dl->AddImage(id,place(u(a),v(y)),place(u(b),v(y1)),uv(a,y),uv(b,y1),
                     opacity(IM_COL32_WHITE,int(glow>>IM_COL32_A_SHIFT)));
    }
    dl->PopClipRect();
}
