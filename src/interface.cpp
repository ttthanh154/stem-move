#include "app.h"
using std::to_string;

void App::settings(){
    auto& o=options;
    modal(248,35,1104,823,"Cài đặt");
    if(hit(1264,60,63,64)){
        circle(1296,92,27,rgb(0x252e40));
        if(clicked){save();showMenu();return;}
    }
    icon(Icon::X,1296,92,31,lime);
    auto option=[&](string label,float x,float y,float w,bool chosen,bool enabled=true) {
        bool over=enabled && hit(x,y,w,57);
        rect(x,y,w,57,chosen?rgb(0xbad8ff,39):rgb(0xe3eeff,over?42:16),9,
             chosen?opacity(lime,163):rgb(0xe3eeff,over?128:35),chosen?2:1);
        text(label,x+w/2,y+28,26,chosen?lime:!enabled?rgb(0x96a1ba):white);
        if(over && clicked && !chosen){sound(Sound::Select);return true;}
        return false;
    };
    for(int i=0;i<2;i++){
        float x=295+505*i;
        bool over=hit(x,149,505,73);
        if(over && clicked && tab!=i){tab=i;if(tab==1)refresh();sound(Sound::Select);}
        ImU32 ink=tab==i?lime:over?white:hint;
        if(i)icon(Icon::Video,x+178,181,32,ink);
        else icon(Icon::Next,x+175,181,30,ink);
        text(i?"Camera":"Trò chơi",x+269,181,32,ink);
        line(x,218,x+505,218,tab==i?lime:rgb(0x30384c),tab==i?4:2);
    }
    auto toggle=[&](string label,float x,float y,float w,bool& flag){
        bool over=hit(x,y,w,57);
        if(over && clicked){flag=!flag;sound(Sound::Select);}
        text(label,x,y+28,29,white,0);
        rect(x+w-78,y+7,78,42,flag?rgb(0xd1ff38):rgb(0x353f54),22,over?white:rgb(0x465069),1);
        circle(x+w-(flag?22:56),y+28,15,flag?rgb(0x111722):white);
    };
    auto adjust=[&](float x,float y,int& value,int hi,int lo,string unit){
        rect(x,y,264,58,rgb(0x05091b,99),10,rgb(0xe3eeff,52),1.5f);
        for(float dx:{58,206})line(x+dx,y+13,x+dx,y+45,mutedLine,1.25f);
        for(int d:{-1,1}){
            float a=x+(d<0?0:206);
            bool enabled=value+d>=lo && value+d<=hi;
            bool over=enabled && hit(a,y,58,58);
            if(over)rect(a,y,58,58,rgb(0x25304b),9);
            if(over && (clicked || ImGui::IsMouseClicked(0,true)))value+=d;
            ImU32 c=enabled?lime:rgb(0x4c556a);
            line(a+19,y+29,a+39,y+29,c,3);
            if(d==1)line(a+29,y+19,a+29,y+39,c,3);
        }
        text(to_string(value)+unit,x+132,y+29,29);
    };
    if(!tab){
        line(298,625,1300,625,mutedLine,1.3f);
        text("Bộ câu hỏi",299,288,30,white,0);
        if(option("STEM mẫu",624,259,187,o.sample)) {o.sample=true;deck=sample;o.count=int(deck.size());}
        if(option("Đề của tôi",825,259,195,!o.sample,!saved.empty())){o.sample=false;deck=saved;o.count=int(deck.size());}
        if(button("Soạn / nhập đề",1035,259,266,57,false,Icon::File)){openEditor();return;}
        text("Số câu mỗi lượt",299,384,30,white,0);
        int max=int(deck.size());
        adjust(624,355,o.count,max,1," / "+to_string(max));
        if(option("Tất cả",912,355,117,o.count==max))o.count=max;
        if(max>5 && option("5 câu",1046,355,112,o.count==5))o.count=5;
        if(max>10 && option("10 câu",1175,355,126,o.count==10))o.count=10;
        text("Thời gian mỗi câu",299,480,30,white,0);
        adjust(624,451,o.seconds,120,5," giây");
        int i=0;
        for(int s:{15,30,60}) {
            if(option(to_string(s)+" giây",912+134*i++,451,121,o.seconds==s))o.seconds=s;
        }
        text("Giữ vị trí để chọn",299,576,30,white,0);
        for(int t=1;t<=3;t++)
            if(option(to_string(t)+" giây",624+232*(t-1),547,213,o.hold==t))o.hold=t;
        toggle("Trộn câu và đáp án",299,645,404,o.shuffle);
        toggle("Âm thanh",881,645,420,o.audio);
    } else {
        if(option("Webcam / USB",298,252,484,!o.phone))o.phone=false;
        if(option("Điện thoại qua Wi-Fi",801,252,500,o.phone))o.phone=true;
        if(!o.phone) {
            text("Chọn camera",300,363,29,white,0);
            if(button("Tìm lại",1111,336,190,54,false,Icon::Restart)){
                refresh();o.camera=cameras.empty()?"":cameras[selected].name;
            }
            rect(298,406,1003,73,rgb(0x05091b,112),10,rgb(0xe3eeff,61),2);
            for(int side:{-1,1}){
                float x=800+461*side;
                bool enabled=cameras.size()>1;
                bool over=enabled && hit(x-35,406,70,73);
                icon(side==1?Icon::Right:Icon::Left,x,442,30,over?white:enabled?lime:rgb(0x3a557b));
                if(over && clicked) {
                    selected=(selected+int(cameras.size())+side)%int(cameras.size());
                    o.camera=cameras[selected].name;
                }
            }
            if(cameras.empty())text("Chưa tìm thấy camera",800,443,30,hint);
            else {
                o.camera=cameras[selected].name;
                string number=cameras.size()>1?to_string(selected+1)+" / "+to_string(cameras.size())+"     ":"";
                fit(number+o.camera,800,443,822,66,31);
            }
            text("Dùng camera của máy, camera USB hoặc điện thoại ở chế độ webcam.",300,531,26,hint,0,false);
            text("Đặt máy ngang để thấy rõ phần thân trên và có chỗ di chuyển sang hai bên.",300,573,26,hint,0,false);
        } else {
            text("Địa chỉ phát MJPEG trên điện thoại",300,364,29,white,0);
            ImGui::SetNextWindowPos(pos(300,408));ImGui::SetNextWindowSize({999*scale,71*scale});
            ImGui::Begin("##url",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                         ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoSavedSettings);
            ImGui::PushFont(bold,std::round(29*scale));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{17*scale,20*scale});
            ImGui::SetNextItemWidth(999*scale);
            char buf[1024]{};
            SDL_strlcpy(buf,o.endpoint.c_str(),sizeof buf);
            if(ImGui::InputTextWithHint("##endpoint","http://192.168.1.25:8080/video",buf,sizeof buf))o.endpoint=buf;
            rect(298,406,1003,73,rgb(0x0b101c),10,ImGui::IsItemActive()?lime:rgb(0x384157),2);
            ImGui::PopStyleVar();ImGui::PopFont();ImGui::End();
            text("Kết nối cùng Wi-Fi rồi nhập địa chỉ HTTP từ ứng dụng phát MJPEG.",300,531,26,hint,0,false);
            text("Chỉ dùng mạng tin cậy vì hình ảnh không được mã hóa.",300,573,26,hint,0,false);
        }
        toggle("Lật gương",300,641,375,o.mirror);
        if(button("Xem thử",967,634,334,69,false,Icon::Video)){save();connect(true);return;}
    }
    line(298,735,1301,735,rgb(0x30384c),1.5f);
    if(button("Xong",980,761,321,65,true,Icon::Check)){save();showMenu();}
    icon(tab?Icon::Video:Icon::Trophy,320,793,28,hint);
    text(tab?"Hình ảnh được xử lý ngay trên máy.":"Mỗi câu đúng được 100 điểm.",351,793,26,hint,0,false);
}
