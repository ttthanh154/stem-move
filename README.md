# STEM Move 1.2.0 · PY Talents

STEM Move là trò chơi đố vui vận động bằng tiếng Việt cho một người trên Windows và Linux x64. **Đọc câu hỏi, bước cả hai chân vào ô đáp án rồi đứng yên để xác nhận.** Phiên bản 1.2.0 nhận diện tư thế toàn thân và vị trí hai bàn chân bằng camera. Mỗi câu cần một lần chuyển ô mới.

Ứng dụng viết bằng C++20, chạy nhận diện trên CPU và có chế độ chơi thử riêng khi chưa có camera. Xem [hướng dẫn cho người chơi và giáo viên](HUONG-DAN.txt) và [10 câu STEM mẫu](assets/stem.json).

[**Tải bản 1.2.0**](https://github.com/ttthanh154/stem-move/releases/tag/v1.2.0) · [Bộ cài Windows](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/setup.exe) · [Linux x64](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/STEM-Move-Linux-x64.tar.gz) · [Video giao diện](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/STEM-Move-1.2.0-HUD.mp4)

![Menu chính STEM Move với robot PY Talents](docs/Menu.png)

## Chơi bằng camera

### Đặt camera và thử ba ô

1. Chọn nơi có sàn phẳng, khô, đủ chỗ bước sang hai bên. Dọn ghế và dây điện khỏi lối đi. Chơi từng người một, bước ngang vừa sức, không cần nhảy.
2. Cố định camera theo chiều ngang, hướng thẳng vào người chơi. Chiếu sáng từ phía trước. Vào **Cài đặt → Camera**, chọn nguồn rồi bấm **Xem thử**. Nếu hình di chuyển ngược hướng mong muốn, đổi **Lật gương**.
3. Đứng thẳng, mặt hướng về camera. Căn để cơ thể chiếm khoảng hai phần ba chiều cao khung hình. Chừa khoảng trống trên đầu và một dải sàn dưới cả hai bàn chân. Thử bước qua cả ba ô để chắc chắn camera vẫn thấy rõ từ đầu tới chân ở hai bên.
4. Khi đã đứng gọn trong một ô, chọn **Chơi ngay** hoặc nhấn **Enter**. Từ menu chính, **Chơi ngay** dùng nguồn camera đã chọn. Đứng yên khoảng một giây rồi giữ tư thế suốt ba giây đếm ngược.

### Chọn đáp án

![Màn hình chọn đáp án bằng vị trí hai chân trong STEM Move](docs/Chon-dap-an.png)

*Ảnh chụp màn hình STEM Move 1.2.0 khi kiểm thử nhận diện toàn thân. Trò chơi nhận ảnh người đứng do AI tạo làm nguồn hình đầu vào.*

**Đợi câu hỏi xuất hiện rồi mới bước.** A ở bên trái màn hình, B ở giữa, C bên phải. Bước ngang sang ô muốn chọn, đưa chân còn lại theo và đứng thẳng. Giữ cả hai bàn chân, mắt cá và hông trong cùng ô, cách xa vạch chia. Khi đồng hồ giữ vị trí bắt đầu, đứng yên đến lúc game chốt đáp án, mặc định hai giây.

**Đã đứng sẵn trong ô đúng?** Ví dụ, bạn đang ở B và muốn chọn B. Sau khi câu hỏi hiện ra, bước cả hai chân sang A hoặc C. Đợi tín hiệu bắt đầu giữ vị trí ở ô đó, rồi quay lại B **trước khi ô bên cạnh được chốt**. Đứng yên ở B đến khi đủ thời gian. Cách này cũng áp dụng khi hai câu liên tiếp có cùng đáp án. Khi mới tập, đặt **Giữ vị trí để chọn** thành 3 giây để có thêm thời gian quay lại.

Mỗi câu đúng cộng 100 điểm. Sai hoặc hết giờ được 0 điểm. Game hiện đáp án rồi tự chuyển câu.

### Khi đồng hồ giữ vị trí chưa chạy

| Dấu hiệu | Cách xử lý |
| --- | --- |
| Chưa đếm ngược hoặc đếm lại | Đứng thẳng, hai chân chạm sàn, cách xa vạch chia. Lùi lại nếu ảnh cắt đầu hoặc bàn chân. Tiến lại gần nếu người quá nhỏ. |
| Đã di chuyển mà ô chưa được chọn | Bước hẳn sang ô khác bằng cả hai chân. Vẫy tay, nghiêng người, nhấc một chân hoặc xê dịch trong ô cũ đều chưa đủ. |
| Tiến độ giữ vị trí trở về đầu | Đặt hai chân và hông gọn trong cùng ô. Đứng vắt qua vạch, khuỵu gối sâu hoặc đổi ô sẽ ngắt thời gian giữ. |
| Vừa ra khỏi hình, bị che khuất hoặc mất tín hiệu | Đứng lại cho camera nhận đủ toàn thân, sau đó bước sang ô khác để chọn lại. Nếu hình vẫn chạy nhưng mất dấu người, đồng hồ câu hỏi vẫn đếm. |

**Esc** hoặc **phím cách** tạm dừng và tiếp tục. Game ngắt camera khi tạm dừng. Khi tiếp tục, chờ nhận diện lại rồi thực hiện bước mới. **F11** bật hoặc tắt toàn màn hình. Ở màn kết quả, **Enter** chơi lại và **Esc** về menu chính.

## Chơi thử không cần camera

Chọn **Chơi thử bằng phím** từ menu. Khi câu hỏi hiện lên, dùng **A / ←** cho ô A, **W / ↑** cho ô B, **D / →** cho ô C hoặc bấm trực tiếp vào ô. Robot sẽ di chuyển và giữ vị trí. Chọn lại sau mỗi câu, kể cả khi đáp án lặp lại. Các phím chọn ô và thao tác bấm vào đáp án chỉ hoạt động trong chế độ chơi thử.

## Cài đặt

Dùng các tệp trong bản phát hành **1.2.0**. Nếu tự biên dịch từ mã nguồn, hãy xem [cách đóng gói](#biên-dịch-từ-mã-nguồn).

| Hệ điều hành | Tệp | Cách chạy |
| --- | --- | --- |
| Windows 10/11 x64 | [setup.exe](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/setup.exe) | Chạy bộ cài cho tài khoản hiện tại rồi mở **STEM Move** trong Start. |
| Windows x64, bản di động | [STEM-Move-Windows-x64.zip](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/STEM-Move-Windows-x64.zip) | Giải nén toàn bộ rồi mở `STEM-Move.exe`. |
| Linux x86-64 | [STEM-Move-Linux-x64.tar.gz](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/STEM-Move-Linux-x64.tar.gz) | Giải nén rồi chạy `./STEM-Move` trong thư mục trò chơi. |

- **Windows** cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe) cho ONNX Runtime. Nếu máy thiếu thư viện này, màn hình cuối của bộ cài có liên kết tải từ Microsoft. Bộ cài chưa ký số. Cài mặc định vào `%LOCALAPPDATA%\Programs\PY Talents\STEM Move`.
- **Linux** cần môi trường đồ họa, glibc từ 2.34 và `libstdc++.so.6`. Nếu quyền chạy bị mất sau khi giải nén, dùng `chmod +x STEM-Move`.
- Giữ thư mục `assets`, SDL3 và ONNX Runtime cạnh tệp thực thi. Kiểm tra bộ cài trên PowerShell bằng `Get-FileHash .\setup.exe -Algorithm SHA256` rồi đối chiếu với [SHA256SUMS.txt](https://github.com/ttthanh154/stem-move/releases/download/v1.2.0/SHA256SUMS.txt) của cùng phiên bản.

## Cấu hình trò chơi

Mở **Cài đặt → Trò chơi**. Chọn **Xong** để trở về menu chính.

| Thiết lập | Phạm vi và tác dụng |
| --- | --- |
| Bộ câu hỏi | **STEM mẫu** có 10 câu. **Đề của tôi** dùng bộ đã lưu trên máy. |
| Thời gian mỗi câu | 5–120 giây. Mặc định 15 giây. |
| Số câu mỗi lượt | Từ 1 đến số câu trong bộ đang chọn. |
| Giữ vị trí để chọn | 1, 2 hoặc 3 giây. Mặc định 2 giây. |
| Trộn câu hỏi | Trộn toàn bộ đề trước khi lấy số câu đã chọn. Nếu tắt, game lấy các câu đầu theo thứ tự. |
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
./build/linux/STEM-Move
```

**Bản Linux di động** có thể dùng Zig 0.14.1 làm trình điều khiển Clang để nhắm đến glibc 2.34.

```sh
make -j4 PLATFORM=portable CXX="zig c++ -target x86_64-linux-gnu.2.34 -mcpu=baseline" LINKFLAGS="-s -Wl,--gc-sections"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/portable/STEM-Move --self-test
```

**Bản Windows x64** biên dịch chéo trên Linux bằng LLVM-MinGW UCRT. Thêm thư mục `bin` của bộ công cụ vào `PATH`. Để tạo bộ cài, cần `makensis` của NSIS 3.11 hỗ trợ `amd64-unicode`.

```sh
make -j4 PLATFORM=windows
bash scripts/installer.sh
```

Để tạo cả bộ cài, hai gói di động, gói nguồn `STEM-Move-Source.zip` và `SHA256SUMS.txt`, cài `zip`, `tar` và GNU coreutils rồi chạy `bash scripts/package.sh --installer` khi đã có `build/windows` và `build/portable`. Kết quả nằm trong `release/`.

### Kiểm thử

- `make test` chạy `--self-test` với trình điều khiển SDL giả lập và thư mục dữ liệu tạm. Có thể thêm đường dẫn thư mục sau `--self-test` để lưu ảnh kiểm tra.
- `python3 tests/phone.py` biên dịch bằng g++ và chạy máy chủ MJPEG trên địa chỉ vòng lặp. Bài thử bao gồm luồng thông thường, truyền theo khối, phản hồi lỗi, giới hạn kích thước và dừng kết nối bị treo.
- `bash tests/webcam.sh` chạy các tình huống với thiết bị giả lập SDL3 trên Linux, gồm quyền truy cập, định dạng khung hình và ngắt kết nối.
- `python3 tests/stream.py build/linux/STEM-Move /duong/dan/toan-than.jpg` phát lặp ảnh JPEG qua MJPEG trên máy, kiểm tra nhận diện, đếm ngược, bỏ qua phím chọn ô, ngắt và mở lại camera. Dùng ảnh rõ một người đứng thẳng, hai bàn chân cùng ô, với bố cục như hướng dẫn đặt camera.
- Đặt biến môi trường `STEM_POSE_TEST` thành đường dẫn ảnh toàn thân một người đứng giữa hình khi chạy `make test`. Bài thử đặt ảnh lần lượt vào ba vùng để kiểm tra vị trí bàn chân, lật gương và thời gian giữ.
- Môi trường phát triển không có webcam vật lý. Trên thiết bị thực, nên thử cả ba ô, hai câu liên tiếp cùng đáp án, đứng vắt qua vạch, che một bàn chân, ra khỏi hình rồi quay lại, tạm dừng và ngắt nguồn hình.

### Nhận diện toàn thân

[Hai mô hình MediaPipe](docs/detector.md) lần lượt tìm người và ước lượng 33 điểm cơ thể. [game.cpp](src/game.cpp) kiểm tra độ tin cậy của các điểm ở mũi, vai, hông, gối, mắt cá và ít nhất một điểm ở gót hoặc mũi mỗi bàn chân. Game ước lượng vị trí từng bàn chân từ mắt cá và các điểm nhìn thấy ở bàn chân đó. Hai dải hẹp tại vạch chia là vùng trung tính.

- Tư thế hợp lệ cần hai chân duỗi xuống, hai bàn chân ở khoảng 84–95,5% chiều cao ảnh tính từ mép trên và khoảng trống trên đầu ít nhất 13% chiều cao ảnh. Các điểm hông, mắt cá và bàn chân phải thuộc cùng một ô.
- Khi câu hỏi bắt đầu, game ghi nhận tư thế hợp lệ làm mốc. Để kích hoạt lựa chọn, người chơi cần sang ô khác, dịch trung điểm hai chân ít nhất 15% bề rộng ảnh và dịch **mỗi chân** ít nhất 10% theo cùng hướng. Game kiểm tra lại tư thế trong ô mới khoảng 0,1 giây trước khi bắt đầu tính thời gian giữ.
- Chỉ các kết quả nhận diện mới làm tăng thời gian giữ. Qua vạch sẽ xóa tiến độ của ô cũ nhưng vẫn cho phép quay về ô ban đầu. Mất dấu toàn thân quá 0,17 giây hoặc gián đoạn nhận diện quá 0,42 giây sẽ xóa cả mốc xuất phát và yêu cầu một bước mới.

### Kiến trúc và tài nguyên

- [glass.cpp](src/glass.cpp) chiếu ba ô kính theo phối cảnh, có bóng độc lập và chuyển động khi chọn. [silhouette.cpp](src/silhouette.cpp) dùng mặt nạ từ chính khung hình camera để vẽ viền và giữ chân người chơi ở phía trước mặt sàn. Đây là lớp đồ họa phủ lên video từ camera thường, không yêu cầu cảm biến chiều sâu.
- [webcam.cpp](src/webcam.cpp) lấy hình bằng SDL3. [phone.cpp](src/phone.cpp) đọc MJPEG trên luồng riêng. [capture.cpp](src/capture.cpp) và [tracker.cpp](src/tracker.cpp) chuyển khung mới nhất cho bộ nhận diện, hạn chế tích lũy hình cũ. [Chi tiết mô hình và mã kiểm tra SHA-256](docs/detector.md).
- [editor.cpp](src/editor.cpp), [question_files.cpp](src/question_files.cpp) và [storage.cpp](src/storage.cpp) tách bản nháp, xử lý hộp chọn tệp qua sự kiện SDL và ghi qua tệp tạm cùng thư mục.
- Đồ họa có sẵn trong `assets/art/`. Để vẽ lại chữ STEM MOVE và đường chạy, cài `@resvg/resvg-js` rồi chạy `node scripts/court.cjs`. Robot ở menu được dựng bằng Blender 4.3.2 với `blender -b -t 3 -P scripts/hero.py`. Lệnh `node scripts/mascot.cjs` tạo lại biểu tượng. Game chạy trực tiếp với các tệp PNG, không yêu cầu Blender hay Node.js.

### Thành phần và giấy phép

[MediaPipe Person Detector và Pose Estimation](docs/detector.md) dùng giấy phép Apache 2.0. [ONNX Runtime 1.20.1](assets/licenses/ONNXRuntime.txt) dùng MIT. Các thành phần khác gồm SDL3, Dear ImGui 1.92.5, nlohmann/json 3.12.0, stb_image và phông [Be Vietnam Pro](assets/licenses/BeVietnamPro.txt), Nunito, Exo 2. Xem [giấy phép và thông báo của bên thứ ba](assets/licenses/).
