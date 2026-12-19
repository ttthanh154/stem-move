# Giải đố “Trí lực” 1.3.6 · PY Talents

**Bản 1.3.6** dùng nền bán trong suốt cho menu, cài đặt và bộ câu hỏi. Mục đang chọn được đánh dấu bằng màu xanh chanh.

**Bản 1.3.5** cho phép khóa người chơi ở ô B hoặc bấm vào thân người trên hình camera. Game theo dõi vị trí của người đã chọn khi di chuyển giữa các ô.

**Bản 1.3.4** cải thiện nhận diện người có dáng mảnh và người đứng xa camera. Khi mất dấu, game thử nhìn gần từng ô. Logo PY Talents giữ màu gốc trên cả nền sáng lẫn nền tối.

**Bản 1.3.3** xáo ngẫu nhiên ba phương án của từng câu khi bật **Trộn câu và đáp án**. Đáp án đúng đi theo nội dung. Bộ đề lưu và xuất vẫn giữ thứ tự gốc.

**Bản 1.3.2** ghi nhớ câu đã hiện giữa các lượt chơi. Vào **Cài đặt → Trò chơi → Trộn câu và đáp án** để bật. Game bật trộn khi cài mới và giữ lựa chọn cũ khi nâng cấp. Mỗi vòng dùng hết các câu trong đề trước khi trộn lại. Ví dụ, với bộ 137 câu và 15 câu mỗi lượt, 9 lượt trọn vẹn đầu tiên có 135 câu khác nhau. Lượt thứ 10 bắt đầu bằng 2 câu còn lại. Lịch sử đề mẫu và đề riêng được lưu tách biệt. Tắt trộn để chơi theo thứ tự đã soạn.

Giải đố “Trí lực” là tên mới của **STEM Move**. Đây là trò chơi đố vui vận động bằng tiếng Việt cho một người trên Windows và Linux x64. **Đọc câu hỏi, di chuyển sang ô A, B hoặc C rồi giữ vị trí để chọn.**

Từ phiên bản **1.2.2**, camera chỉ cần nhận ra người chơi. Game dùng vị trí ngang của người trong hình, kể cả khi camera chỉ thấy phần thân trên. Viền sáng là hiệu ứng hiển thị độc lập với việc chọn ô.

Ứng dụng viết bằng C++20, chạy nhận diện trên CPU và có chế độ chơi thử riêng khi chưa có camera. Xem [hướng dẫn cho người chơi và giáo viên](HUONG-DAN.txt) và [10 câu STEM mẫu](assets/stem.json).

[**Tải bộ cài Windows 1.3.6**](https://github.com/ttthanh154/stem-move/releases/download/v1.3.6/setup.exe) · [**Các bản phát hành trên GitHub**](https://github.com/ttthanh154/stem-move/releases) · [Video giao diện bản 1.2.0](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/STEM-Move-1.2.0-HUD.mp4)

![Menu chính Giải đố “Trí lực” với robot PY Talents](docs/Menu.png)

## Chơi bằng camera

### Đặt camera và thử ba ô

1. Chọn nơi có sàn phẳng, khô, đủ chỗ bước sang hai bên. Dọn ghế và dây điện khỏi lối đi. Chơi từng người một, bước ngang vừa sức, không cần nhảy.
2. Cố định camera theo chiều ngang, hướng thẳng vào người chơi. Chiếu sáng từ phía trước. Vào **Cài đặt → Camera**, chọn nguồn rồi bấm **Xem thử**. Nếu hình di chuyển ngược hướng mong muốn, đổi **Lật gương**.
3. Đứng yên ở giữa ô **B** cho đến khi có thông báo đã khóa. Nếu học viên đứng lệch, bấm vào thân người trên màn xem thử. Thử di chuyển qua ba ô A, B, C. Nếu không tới được hai ô bên, hãy lùi ra xa một chút hoặc điều chỉnh góc máy.
4. Vào giữa một ô rồi chọn **Chơi ngay** hoặc nhấn **Enter**. Từ menu chính, **Chơi ngay** dùng nguồn camera đã chọn. Giữ vị trí khoảng một giây để bắt đầu đếm ngược rồi chờ câu hỏi hiện ra.

### Chọn đáp án

![Ba ô trả lời trong Giải đố “Trí lực”](docs/Chon-dap-an.png)

*Ảnh minh họa giao diện bản 1.2.0 với ảnh người chơi do AI tạo. Từ bản 1.2.2, bạn có thể chơi khi khung hình chỉ từ thắt lưng trở lên.*

**Đợi câu hỏi hiện ra rồi di chuyển.** A ở bên trái màn hình, B ở giữa, C bên phải. Khi tâm người đi vào ô mong muốn, ô sẽ sáng lên và đồng hồ xác nhận xuất hiện. Giữ vị trí đến khi game chốt đáp án, mặc định hai giây. Đổi ô trước khi chốt sẽ bắt đầu tính lại thời gian giữ.

**Nếu đang ở sẵn ô muốn chọn**, hãy sang một ô khác rồi quay lại. Ví dụ, để chọn lại B, di chuyển sang A hoặc C. Khi ô đó sáng lên, quay về B **trước khi game chốt ô bên cạnh**. Lúc mới tập, có thể đặt **Giữ vị trí để chọn** thành 3 giây để có thêm thời gian quay lại.

Mỗi câu đúng cộng 100 điểm. Sai hoặc hết giờ được 0 điểm. Game hiện đáp án rồi tự chuyển câu.

### Khi đồng hồ giữ vị trí chưa chạy

| Dấu hiệu | Cách xử lý |
| --- | --- |
| Chưa đếm ngược hoặc đếm lại | Điều chỉnh ánh sáng, để camera thấy rõ phần thân trên và giữ vị trí ở giữa ô B. |
| Đã di chuyển mà ô chưa được chọn | Mỗi câu cần một lần đổi ô sau khi câu hỏi xuất hiện. Hãy đưa tâm người qua hẳn vạch chia. |
| Tiến độ giữ vị trí trở về đầu | Tránh ở sát vạch chia. Game bỏ qua rung nhẹ và chỉ bắt đầu đếm lại khi đổi ô hoặc vị trí không rõ quá lâu. |
| Camera mất dấu kéo dài hoặc hình bị đứng | Chờ camera nhận lại người rồi di chuyển sang ô khác để chọn lại. Khi mất dấu, đồng hồ câu hỏi tạm dừng. Sau 2,5 giây, bấm vào người chơi hoặc nhấn **R** để khóa lại ở ô B. |

**Esc** hoặc **phím cách** tạm dừng và tiếp tục. Game ngắt camera khi tạm dừng. Khi tiếp tục, chờ nhận diện lại rồi di chuyển sang ô khác. **F11** bật hoặc tắt toàn màn hình. Ở màn kết quả, **Enter** chơi lại và **Esc** về menu chính.

## Chơi thử không cần camera

Chọn **Chơi thử bằng phím** từ menu. Khi câu hỏi hiện lên, dùng **A / ←** cho ô A, **W / ↑** cho ô B, **D / →** cho ô C hoặc bấm trực tiếp vào ô. Robot sẽ di chuyển và giữ vị trí. Chọn lại sau mỗi câu, kể cả khi đáp án lặp lại. Các phím chọn ô và thao tác bấm vào đáp án chỉ hoạt động trong chế độ chơi thử.

## Cài đặt

Các tên tệp dưới đây áp dụng từ bản 1.3.1. Chọn gói phù hợp trên [trang phát hành](https://github.com/ttthanh154/stem-move/releases) và kiểm tra số phiên bản trước khi tải. Nếu tự biên dịch từ mã nguồn, hãy xem [cách đóng gói](#biên-dịch-từ-mã-nguồn).

| Hệ điều hành | Tệp | Cách chạy |
| --- | --- | --- |
| Windows 10/11 x64 | `setup.exe` | Chạy bộ cài cho tài khoản hiện tại rồi mở **Giải đố “Trí lực”** trong Start. |
| Windows x64, bản di động | `Giai-do-Tri-luc-Windows-x64.zip` | Giải nén toàn bộ rồi mở `Giai-do-Tri-luc.exe`. |
| Linux x86-64 | `Giai-do-Tri-luc-Linux-x64.tar.gz` | Giải nén rồi chạy `./Giai-do-Tri-luc` trong thư mục trò chơi. |

- **Windows** cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe) cho ONNX Runtime. Nếu máy thiếu thư viện này, màn hình cuối của bộ cài có liên kết tải từ Microsoft. Bộ cài chưa ký số. Khi cài mới, game nằm ở `%LOCALAPPDATA%\Programs\PY Talents\STEM Move`. Bản 1.3.1 sửa tên game trong bản 1.3.0, giữ dữ liệu cá nhân và tạo lối tắt mới trong Start → PY Talents.
- **Linux** cần môi trường đồ họa, glibc từ 2.34 và `libstdc++.so.6`. Nếu quyền chạy bị mất sau khi giải nén, dùng `chmod +x Giai-do-Tri-luc`.
- Giữ thư mục `assets`, SDL3 và ONNX Runtime cạnh tệp thực thi. Kiểm tra bộ cài trên PowerShell bằng `Get-FileHash .\setup.exe -Algorithm SHA256` rồi đối chiếu với `SHA256SUMS.txt` của cùng phiên bản.

## Cấu hình trò chơi

Mở **Cài đặt → Trò chơi**. Chọn **Xong** để trở về menu chính.

| Thiết lập | Phạm vi và tác dụng |
| --- | --- |
| Bộ câu hỏi | **STEM mẫu** có 10 câu. **Đề của tôi** dùng bộ đã lưu trên máy. |
| Thời gian mỗi câu | 5–120 giây. Mặc định 15 giây. |
| Số câu mỗi lượt | Từ 1 đến số câu trong bộ đang chọn. |
| Giữ vị trí để chọn | 1, 2 hoặc 3 giây. Mặc định 2 giây. |
| Trộn câu và đáp án | Ưu tiên các câu chưa gặp và trộn riêng ba phương án của mỗi câu. Khi tắt, game giữ thứ tự trong bộ đề. |
| Âm thanh | Bật hoặc tắt hiệu ứng khi chọn, đếm ngược và chấm điểm. |

### Soạn và chia sẻ bộ đề

Mở **Cài đặt → Trò chơi → Soạn / nhập đề**. Dùng hai mũi tên để chuyển câu hoặc bấm vào chỉ số câu để chọn nhanh. Điền câu hỏi và ba phương án khác nhau. Bấm chữ cái hoặc vòng tròn để đánh dấu đáp án đúng. **Thêm câu** tạo một câu mới sau khi các câu hiện có đã hợp lệ.

- **Nhập đề** đọc tệp JSON vào bản nháp. Game hỏi trước khi thay bản nháp đang sửa.
- **Xuất đề** lưu một bản riêng của bộ đang soạn. Nên xuất bộ cũ trước khi thay bằng bộ mới. Nếu hộp chọn tệp không mở được, có thể nhập đường dẫn đầy đủ.
- **Lưu bộ đề** ghi đè **Đề của tôi**, chọn bộ vừa lưu, đặt số câu bằng độ dài bộ đề và quay về **Cài đặt**. Có thể giảm số câu trước khi chơi. **STEM mẫu** vẫn giữ nguyên.

Tệp `.json` dùng UTF-8, tối đa 1 MiB và chứa 1–200 câu. Mỗi câu hỏi tối đa 120 ký tự, mỗi phương án tối đa 40 ký tự, đều trên một dòng. Trường `correct` là chữ hoa `A`, `B` hoặc `C` theo thứ tự ba phần tử trong `answers`.

```json
[
  {
    "question": "Một byte gồm bao nhiêu bit?",
    "answers": ["4 bit", "8 bit", "16 bit"],
    "correct": "B"
  }
]
```

## Camera và quyền riêng tư

Chọn **Webcam / USB** cho camera tích hợp, webcam USB hoặc điện thoại ở chế độ webcam. Dùng hai mũi tên để chọn thiết bị. Nếu thiếu thiết bị, cấp quyền camera cho ứng dụng máy tính, đóng ứng dụng khác đang giữ thiết bị rồi bấm **Tìm lại**.

Chọn **Điện thoại qua Wi-Fi** nếu có ứng dụng phát MJPEG trên cùng mạng nội bộ. Nhập địa chỉ luồng HTTP do điện thoại cung cấp, ví dụ `http://192.168.1.15:8080/video`. Dùng địa chỉ IPv4 dạng số thuộc mạng riêng 10.0.0.0/8, 172.16.0.0/12 hoặc 192.168.0.0/16. Có thể dùng `127.0.0.1` hoặc `localhost` để kiểm thử trên máy. Game cần luồng MJPEG trực tiếp, không hỗ trợ trang HTML, chuyển hướng, thông tin đăng nhập trong URL, RTSP hay HTTPS. Nếu hình bị trễ, thử nguồn 720p và giữ điện thoại thức.

HTTP truyền hình ảnh **không mã hóa**. Chỉ bật luồng trên mạng tin cậy và tắt ứng dụng phát khi chơi xong. Game không lưu địa chỉ MJPEG sau khi thoát. Với webcam trực tiếp hoặc chế độ bàn phím, có thể chơi ngoại tuyến.

Game xử lý các khung hình trong RAM, không ghi video hay tải hình lên đám mây. ONNX Runtime tắt telemetry. Trò chơi lưu bộ đề, thiết lập và tên webcam đã chọn trong `questions.json` và `options.json` tại thư mục do SDL cấp, thường là `%APPDATA%\PY Talents\STEM Move` trên Windows hoặc `~/.local/share/PY Talents/STEM Move/` trên Linux. Gỡ ứng dụng trên Windows giữ lại dữ liệu này.

## Biên dịch từ mã nguồn

Các phụ thuộc nằm trong `vendor/` và mô hình có sẵn trong `assets/models/`. Từ thư mục gốc dự án, dùng GNU Make và g++ hỗ trợ C++20 trên Linux x64.

```sh
make -j4
make test
python3 tests/phone.py
./build/linux/Giai-do-Tri-luc
```

**Bản Linux di động** có thể dùng Zig 0.14.1 làm trình điều khiển Clang để nhắm đến glibc 2.34.

```sh
make -j4 PLATFORM=portable CXX="zig c++ -target x86_64-linux-gnu.2.34 -mcpu=baseline" LINKFLAGS="-s -Wl,--gc-sections"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/portable/Giai-do-Tri-luc --self-test
```

**Bản Windows x64** biên dịch chéo trên Linux bằng LLVM-MinGW UCRT. Thêm thư mục `bin` của bộ công cụ vào `PATH`. Để tạo bộ cài, cần `makensis` của NSIS 3.11 hỗ trợ `amd64-unicode`.

```sh
make -j4 PLATFORM=windows
bash scripts/installer.sh
```

Để tạo cả bộ cài, hai gói di động, gói nguồn `Giai-do-Tri-luc-Source.zip` và `SHA256SUMS.txt`, cài `zip`, `tar` và GNU coreutils rồi chạy `bash scripts/package.sh --installer` khi đã có `build/windows` và `build/portable`. Kết quả nằm trong `release/`.

### Kiểm thử

- `make test` chạy `--self-test` với trình điều khiển SDL giả lập và thư mục dữ liệu tạm. Có thể thêm đường dẫn thư mục sau `--self-test` để lưu ảnh kiểm tra.
- `python3 tests/phone.py` biên dịch bằng g++ và chạy máy chủ MJPEG trên địa chỉ vòng lặp. Bài thử bao gồm luồng thông thường, truyền theo khối, phản hồi lỗi, giới hạn kích thước và dừng kết nối bị treo.
- `bash tests/webcam.sh` chạy các tình huống với thiết bị giả lập SDL3 trên Linux, gồm quyền truy cập, định dạng khung hình và ngắt kết nối.
- `python3 tests/stream.py build/linux/Giai-do-Tri-luc /duong/dan/nguoi-choi.jpg` phát lặp ảnh JPEG một người qua MJPEG trên máy, kiểm tra nhận diện, đếm ngược, bỏ qua phím chọn ô, ngắt và mở lại camera. Ảnh có thể chỉ chứa phần thân trên.
- Đặt biến môi trường `STEM_POSE_TEST` thành đường dẫn ảnh một người đứng giữa khung hình khi chạy `make test`. Dùng ảnh toàn thân với khoảng trống trên đầu để bài thử tự cắt các góc nhìn ngang eo và ngực. Bài thử kiểm tra cả ba ô, lật gương, người dáng hẹp đứng xa trên nền ít tương phản và một lượt chọn đáp án từ các khung hình chỉ thấy phần thân trên.
- Môi trường phát triển không có webcam vật lý. Trên thiết bị thực, nên thử cả ba ô, hai câu liên tiếp cùng đáp án, đứng sát vạch, ra khỏi hình rồi quay lại, tạm dừng và ngắt nguồn hình.

### Theo dõi vị trí người chơi

[Mô hình nhận diện người](docs/detector.md) trả về vị trí trong ảnh gốc. [capture.cpp](src/capture.cpp) lật tọa độ ngang khi bật chế độ gương, lọc rung nhẹ và phản hồi nhanh hơn khi người chơi di chuyển xa. [game.cpp](src/game.cpp) chỉ dùng vị trí ngang và độ tin cậy của lần nhận diện mới.

- Ba ô chia đều chiều rộng ảnh camera. Khi vào ô mới, tâm người cần cách vạch khoảng 2% bề rộng ảnh. Sau khi đã vào ô, khoảng cách này giảm xuống 0,4% để tránh làm gián đoạn lựa chọn khi hình hơi rung.
- Game dùng ô ban đầu làm mốc cho mỗi câu. Khi phát hiện tâm người sang ô khác, game xác nhận vị trí mới trong khoảng 0,1 giây trước khi tính thời gian giữ. Đi ngang qua một ô trong thời gian ngắn sẽ không chốt đáp án.
- Nếu vị trí không rõ, đồng hồ giữ tạm dừng. Sau 0,32 giây gián đoạn, game bỏ tiến độ giữ. Mất dấu người từ 0,45 giây hoặc quá 0,42 giây không có kết quả mới sẽ xóa cả mốc xuất phát và cần một lần chuyển ô mới.

### Kiến trúc và tài nguyên

- [glass.cpp](src/glass.cpp) chiếu ba ô kính theo phối cảnh, có bóng độc lập và chuyển động khi chọn. [silhouette.cpp](src/silhouette.cpp) dùng mặt nạ từ chính khung hình camera để vẽ viền quanh người chơi và tạo chiều sâu cho mặt sàn. Đây là lớp đồ họa phủ lên video từ camera thường, không yêu cầu cảm biến chiều sâu.
- [webcam.cpp](src/webcam.cpp) lấy hình bằng SDL3. [phone.cpp](src/phone.cpp) đọc MJPEG trên luồng riêng. [capture.cpp](src/capture.cpp) và [tracker.cpp](src/tracker.cpp) chuyển khung mới nhất cho bộ nhận diện, hạn chế tích lũy hình cũ. [Chi tiết mô hình và mã kiểm tra SHA-256](docs/detector.md).
- [editor.cpp](src/editor.cpp), [question_files.cpp](src/question_files.cpp) và [storage.cpp](src/storage.cpp) tách bản nháp, xử lý hộp chọn tệp qua sự kiện SDL và ghi qua tệp tạm cùng thư mục.
- Đồ họa có sẵn trong `assets/art/`. Để vẽ lại chữ Giải đố “Trí lực” và đường chạy, cài `@resvg/resvg-js` rồi chạy `node scripts/court.cjs`. Robot ở menu được dựng bằng Blender 4.3.2 với `blender -b -t 3 -P scripts/hero.py`. Lệnh `node scripts/mascot.cjs` tạo lại biểu tượng. Game chạy trực tiếp với các tệp PNG, không yêu cầu Blender hay Node.js.

### Thành phần và giấy phép

[MediaPipe Person Detector và Pose Estimation](docs/detector.md) dùng giấy phép Apache 2.0. [ONNX Runtime 1.20.1](assets/licenses/ONNXRuntime.txt) dùng MIT. Các thành phần khác gồm SDL3, Dear ImGui 1.92.5, nlohmann/json 3.12.0, stb_image và phông [Be Vietnam Pro](assets/licenses/BeVietnamPro.txt), Nunito, Exo 2. Xem [giấy phép và thông báo của bên thứ ba](assets/licenses/).
