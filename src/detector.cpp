#include "detector.h"
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_loadso.h>
#include <onnxruntime/onnxruntime_c_api.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace {
constexpr int side=224, pixels=side*side;
constexpr int poseSide=256, posePixels=poseSide*poseSide;
constexpr int count=28*28*2+14*14*2+7*7*6;
struct Point { float x,y; };
struct Sample {int lo,hi; float mix;};

Sample sample(float p,int size) {
    p=std::clamp(p,0.f,float(size-1));
    int lo=std::min(int(p),size-1);
    return {lo,std::min(lo+1,size-1),p-lo};
}

float sigmoid(float value) {
    return 1.f/(1.f+std::exp(-value));
}

// BlazePose's three SSD feature maps, in input pixels. Several anchor
// sizes share a centre, and all regressions are already in pixel units.
constexpr auto anchors=[] {
    std::array<Point,count> points{};
    int i=0;
    for(int stride:{8,16,32})
        for(int y=stride/2;y<side;y+=stride)
            for(int x=stride/2;x<side;x+=stride)
                for(int n=0;n<(stride==32?6:2);++n)
                    points[i++]={float(x),float(y)};
    return points;
}();

// Keep the whole square, including out-of-frame space. Cropping the ROI
// to visible pixels would stretch the limbs at the edge of a camera view.
struct Region {
    float left=0,top=0,width=0,height=0;

    void prepare(const unsigned char* rgb,int w,int h,float* out) const {
        // The landmark network takes interleaved RGB in [0,1]. The crop
        // stays upright so the segmentation and joints share the same axes.
        Sample columns[poseSide];
        for(int x=0;x<poseSide;++x) {
            float u=left+(x+.5f)*width/poseSide;
            columns[x]=(u>=0 && u<1)?sample(u*w-.5f,w):Sample{-1,-1,0};
        }
        std::fill_n(out,posePixels*3,0.f);
        for(int y=0;y<poseSide;++y) {
            float v=top+(y+.5f)*height/poseSide;
            if(v<0 || v>=1) continue;
            auto row=sample(v*h-.5f,h);
            auto a=rgb+size_t(row.lo)*w*3,b=rgb+size_t(row.hi)*w*3;
            for(int x=0;x<poseSide;++x) {
                auto col=columns[x];
                if(col.lo<0) continue;
                for(int c=0;c<3;++c) {
                    int l=col.lo*3+c,r=col.hi*3+c;
                    float u=a[l]+col.mix*(a[r]-a[l]);
                    float d=b[l]+col.mix*(b[r]-b[l]);
                    out[(y*poseSide+x)*3+c]=(u+row.mix*(d-u))*(1.f/255);
                }
            }
        }
    }

    std::shared_ptr<const Pose> decode(const float* landmarks,const float* mask) const {
        auto pose=std::make_shared<Pose>();
        pose->left=left; pose->top=top; pose->width=width; pose->height=height;
        // First 33 of 39 points are anatomical. Each is x,y,z in crop
        // pixels followed by visibility and presence logits.
        for(auto& joint:pose->joints) {
            float x=left+landmarks[0]*width/poseSide;
            float y=top+landmarks[1]*height/poseSide;
            float confidence=sigmoid(std::min(landmarks[3],landmarks[4]));
            if(std::isfinite(x+y+confidence)) joint={x,y,confidence};
            landmarks+=5;
        }
        // The network returns logits. Keep fractional edges for the outline.
        // Beyond +/-7 sigmoid already rounds to 255 or 0 in 8-bit opacity.
        for(int i=0;i<posePixels;++i) {
            float m=mask[i];
            pose->mask[i]=m>=7?255:m>-7?static_cast<unsigned char>(255*sigmoid(m)+.5f):0;
        }
        return pose;
    }
};

struct Letterbox {
    int w,h,left,top;
    explicit Letterbox(int width,int height) {
        float scale=float(side)/std::max(width,height);
        w=std::clamp(int(std::round(width*scale)),1,side);
        h=std::clamp(int(std::round(height*scale)),1,side);
        left=(side-w)/2;
        top=(side-h)/2;
    }

    // One bilinear resize, colour normalization and HWC -> CHW pass.
    // Letterbox padding is 0 in normalized space, not black.
    void prepare(const unsigned char* rgb,int width,int height,float* out) const {
        Sample columns[side];
        for(int x=0;x<w;++x) columns[x]=sample((x+.5f)*width/w-.5f,width);
        std::fill_n(out,pixels*3,0.f);
        for(int y=0;y<h;++y) {
            auto row=sample((y+.5f)*height/h-.5f,height);
            auto a=rgb+size_t(row.lo)*width*3, b=rgb+size_t(row.hi)*width*3;
            for(int x=0;x<w;++x) {
                auto col=columns[x];
                int i=(top+y)*side+left+x;
                for(int c=0;c<3;++c) {
                    int l=col.lo*3+c,r=col.hi*3+c;
                    float upper=a[l]+col.mix*(a[r]-a[l]);
                    float lower=b[l]+col.mix*(b[r]-b[l]);
                    out[i+c*pixels]=(upper+row.mix*(lower-upper))*(2.f/255)-1.f;
                }
            }
        }
    }

    Detection decode(const float* scores,const float* boxes,Region& roi) const {
        // Discard invalid regressions (notably negative-size boxes at a
        // frame edge) before ranking, so they cannot displace a real player.
        auto candidate=[&](int i) {
            if(!(scores[i]>=0.f)) return false;
            const float* p=boxes+12*i;
            return p[2]>0 && p[3]>0 && p[5]>p[1] && std::isfinite(scores[i]);
        };
        int best=-1;
        for(int i=0;i<count;++i)
            if(candidate(i) && (best<0 || scores[i]>scores[best])) best=i;
        if(best<0) return {};
        float confidence=sigmoid(scores[best]);
        if(confidence<.60f) return {};
        const float* peak=boxes+best*12;
        Point face{anchors[best].x+peak[0],anchors[best].y+peak[1]};
        // Merge nearby duplicate anchors of the strongest player. The first
        // four values describe the face, not the player's bounding box.
        float total=0;
        Point hip{},upper{};
        float radius=0;
        for(int i=0;i<count;++i) {
            if(!candidate(i)) continue;
            const float* p=boxes+i*12;
            float dx=anchors[i].x+p[0]-face.x,dy=anchors[i].y+p[1]-face.y;
            if(dx*dx+dy*dy>.25f*peak[2]*peak[2]) continue;
            float weight=sigmoid(scores[i]);
            hip.x+=weight*(anchors[i].x+p[4]);
            hip.y+=weight*(anchors[i].y+p[5]);
            upper.x+=weight*(anchors[i].x+p[8]);
            upper.y+=weight*(anchors[i].y+p[9]);
            radius+=weight*std::hypot(p[6]-p[4],p[7]-p[5]);
            total+=weight;
        }
        if(total<=0) return {};
        // Favour the hips over the shoulders, so reaching or leaning does
        // not switch lanes. Estimate the upright player's visible extent
        // from the virtual body circle, then clip it to the live image.
        float x=(.72f*hip.x+.28f*upper.x)/total-left;
        float y=hip.y/total-top;
        radius/=total;
        if(!std::isfinite(x+y+radius) || radius<5 || radius>side*3) return {};
        float l=std::clamp((x-.4f*radius)/w,0.f,1.f),r=std::clamp((x+.4f*radius)/w,0.f,1.f);
        float t=std::clamp((y-radius)/h,0.f,1.f),b=std::clamp((y+radius)/h,0.f,1.f);
        if(r<=l || b<=t) return {};
        // Recover the unclipped hip centre and add 25% margin for hands
        // and shoes. The first-stage box remains unchanged for callers.
        float half=1.25f*radius;
        roi={(hip.x/total-left-half)/w,(y-half)/h,2*half/w,2*half/h};
        return {(l+r)/2,(t+b)/2,r-l,b-t,confidence};
    }
};
} // namespace

struct Detector::State {
    SDL_SharedObject* library=nullptr;
    const OrtApi* api=nullptr;
    OrtEnv* env=nullptr;
    OrtSessionOptions* options=nullptr;
    OrtSession* session=nullptr;
    OrtMemoryInfo* info=nullptr;
    OrtValue* image=nullptr;
    OrtValue* results[2]{};
    std::array<float,pixels*3> input;
    std::array<float,count> scores;
    std::array<float,count*12> boxes;
    OrtSession* poseSession=nullptr;
    OrtValue* crop=nullptr;
    OrtValue* poseResults[3]{};
    std::array<float,posePixels*3> poseInput;
    std::array<float,39*5> landmarks;
    std::array<float,1> presence;
    std::array<float,posePixels> mask;

    ~State() {
        for(auto* value:poseResults) if(value) api->ReleaseValue(value);
        if(crop) api->ReleaseValue(crop);
        if(poseSession) api->ReleaseSession(poseSession);
        for(auto* value:results) if(value) api->ReleaseValue(value);
        if(image) api->ReleaseValue(image);
        if(info) api->ReleaseMemoryInfo(info);
        if(session) api->ReleaseSession(session);
        if(options) api->ReleaseSessionOptions(options);
        if(env) api->ReleaseEnv(env);
        if(library) SDL_UnloadObject(library);
    }

    bool open(const std::filesystem::path& assets,std::string& error) {
#ifdef _WIN32
        constexpr auto file="onnxruntime.dll";
#else
        constexpr auto file="libonnxruntime.so";
#endif
        const char* base=SDL_GetBasePath();
        if(base) library=SDL_LoadObject((std::string(base)+file).c_str());
        if(!library) {
            error=std::string("Không thể mở ")+file+". "+SDL_GetError();
            return false;
        }
        auto getApi=reinterpret_cast<decltype(&OrtGetApiBase)>(SDL_LoadFunction(library,"OrtGetApiBase"));
        const OrtApiBase* runtime=getApi?getApi():nullptr;
        if(runtime) api=runtime->GetApi(ORT_API_VERSION);
        if(!api) {
            error="Phiên bản ONNX Runtime không tương thích.";
            return false;
        }
        auto ok=[&](OrtStatus* status) {
            if(!status) return true;
            error=api->GetErrorMessage(status);
            api->ReleaseStatus(status);
            return false;
        };
        auto model=assets/"models"/"person_detection_mediapipe_2023mar.onnx";
        auto poseModel=assets/"models"/"pose_estimation_mediapipe_2023mar.onnx";
        if(!ok(api->CreateEnv(ORT_LOGGING_LEVEL_ERROR,"STEM Move",&env)) ||
           !ok(api->DisableTelemetryEvents(env)) ||
           !ok(api->CreateSessionOptions(&options)) ||
           !ok(api->SetIntraOpNumThreads(options,2)) ||
           !ok(api->AddSessionConfigEntry(options,"session.intra_op.allow_spinning","0")) ||
           !ok(api->CreateSession(env,model.c_str(),options,&session)) ||
           !ok(api->CreateSession(env,poseModel.c_str(),options,&poseSession)) ||
           !ok(api->CreateCpuMemoryInfo(OrtArenaAllocator,OrtMemTypeDefault,&info))) return false;

        // Bind caller-owned input and output storage once for the whole session.
        auto tensor=[&](auto& data,std::initializer_list<int64_t> shape,OrtValue** value) {
            return ok(api->CreateTensorWithDataAsOrtValue(info,data.data(),data.size()*sizeof(float),
                shape.begin(),shape.size(),ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,value));
        };
        return tensor(input,{1,3,side,side},&image) &&
               tensor(scores,{1,count,1},&results[0]) &&
               tensor(boxes,{1,count,12},&results[1]) &&
               tensor(poseInput,{1,poseSide,poseSide,3},&crop) &&
               tensor(landmarks,{1,39*5},&poseResults[0]) &&
               tensor(presence,{1,1},&poseResults[1]) &&
               tensor(mask,{1,poseSide,poseSide,1},&poseResults[2]);
    }

    Detection run(const unsigned char* rgb,int width,int height) {
        Letterbox frame(width,height);
        frame.prepare(rgb,width,height,input.data());
        const OrtValue* images[]={image};
        const char* inputs[]={"input_1:0"};
        const char* outputs[]={"Identity_1:0","Identity:0"};
        if(auto* status=api->Run(session,nullptr,inputs,images,1,outputs,2,results)) {
            api->ReleaseStatus(status);
            return {};
        }
        Region roi;
        auto player=frame.decode(scores.data(),boxes.data(),roi);
        if(!player.confidence) return {};

        roi.prepare(rgb,width,height,poseInput.data());
        const OrtValue* crops[]={crop};
        const char* poseInputs[]={"input_1"};
        const char* poseOutputs[]={"Identity","Identity_1","Identity_2"};
        if(auto* status=api->Run(poseSession,nullptr,poseInputs,crops,1,poseOutputs,3,poseResults)) {
            api->ReleaseStatus(status);
        } else if(presence[0]>=.5f) {
            player.pose=roi.decode(landmarks.data(),mask.data());
        }
        return player;
    }
};

Detector::Detector()=default;
Detector::~Detector()=default;

bool Detector::init(const std::filesystem::path& assets,std::string& error) {
    state.reset();
    error.clear();
    auto next=std::make_unique<State>();
    if(!next->open(assets,error)) return false;
    state=std::move(next);
    return true;
}

Detection Detector::detect(const unsigned char* rgb,int width,int height) {
    if(!state || !rgb || width<=0 || height<=0) return {};
    return state->run(rgb,width,height);
}
