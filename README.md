# STEM Move 1.1.1 · PY Talents

Trò chơi đố vui vận động bằng tiếng Việt cho một người trên Windows và Linux x64. Khi câu hỏi xuất hiện, người chơi bước sang trái, vào giữa hoặc sang phải để chọn A, B hoặc C. Game nhận diện vị trí cơ thể trên CPU. Có thể thử một lượt bằng bàn phím và chuột khi chưa có camera.

STEM Move là ứng dụng C++20 độc lập, có bộ cài và thư mục dữ liệu riêng. Xem [hướng dẫn cho người chơi và giáo viên](HUONG-DAN.txt) và [10 câu STEM mẫu](assets/stem.json).

[**Tải game**](https://github.com/ttthanh154/stem-move/releases/latest) · [Video chơi thử](https://github.com/ttthanh154/stem-move/releases/latest/download/STEM-Move.mp4) · [Mã kiểm tra SHA-256](https://github.com/ttthanh154/stem-move/releases/latest/download/SHA256SUMS.txt)

![Menu chính STEM Move với robot PY Talents](docs/Menu.png)

## Nhận diện PY Talents 1.1.1

Logo ngang giữ nguyên chữ và hai mảng đỏ, vàng trên menu, bảng điểm, cài đặt, trình soạn đề và màn kết quả. Bản hai dòng trên ngực robot dùng cùng các đường nét từ [brand.svg](scripts/brand.svg). Chạy `node scripts/mascot.cjs` để kết xuất các phiên bản ngang và `blender -b -t 3 -P scripts/hero.py` để dựng robot với huy hiệu hai dòng.

## Giao diện 1.1

Chữ lớn ở đầu màn hình giúp đọc câu hỏi từ xa. Trong lúc bạn giữ vị trí, ô đáp án nâng lên, đồng hồ đếm thời gian còn lại và vạch bên dưới chạy từ trái sang phải. Khi có kết quả, màu xanh chanh đánh dấu đáp án đúng. Màu đỏ đánh dấu lựa chọn sai.

Góc trên bên phải menu có nút âm thanh và toàn màn hình. Phiên bản 1.1 dùng lại bộ đề và cài đặt đã lưu của bản 1.0.

## Cài đặt

| Hệ điều hành | Tệp | Cách chạy |
| --- | --- | --- |
| Windows 10/11 x64 | [setup.exe](https://github.com/ttthanh154/stem-move/releases/latest/download/setup.exe) | Chạy bộ cài cho tài khoản hiện tại rồi mở **STEM Move** trong Start. |
| Windows x64, bản di động | [STEM-Move-Windows-x64.zip](https://github.com/ttthanh154/stem-move/releases/latest/download/STEM-Move-Windows-x64.zip) | Giải nén toàn bộ rồi mở `STEM-Move.exe`. |
| Linux x86-64 | [STEM-Move-Linux-x64.tar.gz](https://github.com/ttthanh154/stem-move/releases/latest/download/STEM-Move-Linux-x64.tar.gz) | Giải nén rồi chạy `./STEM-Move` trong thư mục trò chơi. |

- **Windows** cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe) cho ONNX Runtime. Nếu máy thiếu thư viện này, màn hình cuối của bộ cài có liên kết tải từ Microsoft. Bộ cài chưa ký số. Cài mặc định vào `%LOCALAPPDATA%\Programs\PY Talents\STEM Move`.
- **Linux** cần môi trường đồ họa, glibc từ 2.34 và `libstdc++.so.6`. Nếu quyền chạy bị mất sau khi giải nén, dùng `chmod +x STEM-Move`.
- Giữ thư mục `assets`, SDL3 và ONNX Runtime cạnh tệp thực thi. Kiểm tra bộ cài trên PowerShell bằng `Get-FileHash .\setup.exe -Algorithm SHA256` rồi đối chiếu với `SHA256SUMS.txt`.

## Một lượt chơi

![Người chơi đứng trong vùng B để chọn Sao Hỏa](docs/Chon-dap-an.png)

*Ảnh minh họa dùng khung hình thu nhỏ từ [Walking in the sands của sgu18ify](https://commons.wikimedia.org/wiki/File:Walking_in_the_sands.webm) theo [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), có thêm giao diện trò chơi.*

1. Mở **Cài đặt → Camera**, chọn nguồn và bấm **Xem thử**. Đặt camera cố định, đủ sáng, chỉ để một người đứng trọn trong hình. Dọn khoảng trống hai bên. Bật hoặc tắt **Lật gương** để hướng dịch chuyển trên màn hình khớp với người chơi.
2. Khi được nhận diện, bấm **Chơi ngay** hoặc nhấn **Enter**. Cũng có thể chọn **Chơi ngay** từ menu chính để dùng nguồn camera đang chọn. Đứng ổn định khoảng một giây rồi chờ đếm ngược ba giây.
3. **Đợi câu hỏi xuất hiện rồi mới bước ngang.** Chọn vùng A bên trái, B ở giữa hoặc C bên phải. Đứng trong vùng cho đến khi lựa chọn được xác nhận, mặc định hai giây. Đổi vùng, đứng trên vạch chia hoặc ra khỏi hình sẽ đặt lại thời gian giữ vị trí.
4. **Nếu đang đứng sẵn ở vùng muốn chọn**, dịch thân người sang ngang khoảng 6% chiều rộng toàn khung hình và giữ vị trí trong vùng đó. Cách này áp dụng cả khi hai câu liên tiếp có cùng đáp án. Game chờ một chuyển động mới ở mỗi câu để tránh tự chọn theo vị trí cũ.

Mỗi đáp án đúng cộng 100 điểm. Sai hoặc hết giờ được 0 điểm. Game hiện đáp án rồi tự chuyển câu. Nhấn **Esc** hoặc **phím cách** để tạm dừng và tiếp tục. Khi tạm dừng, game ngắt camera. **F11** đổi chế độ toàn màn hình. Ở màn kết quả, **Enter** chơi lại và **Esc** về menu chính.

**Chơi thử bằng phím** dùng **A / ←**, **W / ↑**, **D / →** tương ứng với trái, giữa, phải. Có thể bấm trực tiếp vào phương án. Sau khi câu mới hiện lên, nhấn phím hoặc bấm lại kể cả khi chọn cùng vùng. Chế độ này không cần webcam.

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
- `python3 tests/stream.py build/linux/STEM-Move /duong/dan/anh-mot-nguoi.jpg` kiểm tra luồng ảnh thật trên máy, đếm ngược, ngắt và mở lại camera. Dùng ảnh chụp rõ một người đứng một mình.
- Biến môi trường `STEM_POSE_TEST` có thể trỏ tới ảnh một người ở chính giữa. Bài thử di chuyển ảnh vào từng phần ba khung ngang để kiểm tra nhận diện, lật gương và vị trí A/B/C.
- Video minh họa riêng dùng [Walking in the sands của sgu18ify](https://commons.wikimedia.org/wiki/File:Walking_in_the_sands.webm), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Đoạn trích thu nhỏ còn 960 × 540, thay âm thanh và thêm giao diện game. Video không đi kèm bản cài.
- Môi trường phát triển không có webcam vật lý. Khi kiểm tra trên thiết bị, mở **Xem thử**, đi qua ba vùng, chọn cùng một vùng trong hai câu liên tiếp, thử tạm dừng rồi tiếp tục và kiểm tra phản hồi khi mất nguồn hình.

### Kiến trúc và tài nguyên

- [game.cpp](src/game.cpp) quản lý vòng chơi. Hai dải hẹp sát vạch chia là vùng trung tính. Để bắt đầu chọn, tâm người phải đổi vùng hoặc dịch ngang ít nhất 5,5% bề rộng khung hình so với khi hiện câu hỏi. Tiến độ giữ vị trí chỉ tăng khi có kết quả nhận diện mới.
- [webcam.cpp](src/webcam.cpp) lấy hình bằng SDL3. [phone.cpp](src/phone.cpp) đọc MJPEG trên luồng riêng. [capture.cpp](src/capture.cpp) và [tracker.cpp](src/tracker.cpp) chuyển khung mới nhất cho bộ nhận diện, hạn chế tích lũy hình cũ. [Chi tiết mô hình và mã kiểm tra SHA-256](docs/detector.md).
- [editor.cpp](src/editor.cpp), [question_files.cpp](src/question_files.cpp) và [storage.cpp](src/storage.cpp) tách bản nháp, xử lý hộp chọn tệp qua sự kiện SDL và ghi qua tệp tạm cùng thư mục.
- Đồ họa có sẵn trong `assets/art/`. Để vẽ lại chữ STEM MOVE và đường chạy, cài `@resvg/resvg-js` rồi chạy `node scripts/court.cjs`. Robot ở menu được dựng bằng Blender 4.3.2 với `blender -b -t 3 -P scripts/hero.py`. Lệnh `node scripts/mascot.cjs` tạo lại biểu tượng. Game chạy trực tiếp với các tệp PNG, không yêu cầu Blender hay Node.js.

### Thành phần và giấy phép

[MediaPipe Person Detector](docs/detector.md) dùng giấy phép Apache 2.0. [ONNX Runtime 1.20.1](assets/licenses/ONNXRuntime.txt) dùng MIT. Các thành phần khác gồm SDL3, Dear ImGui 1.92.5, nlohmann/json 3.12.0, stb_image và phông [Be Vietnam Pro](assets/licenses/BeVietnamPro.txt), Nunito, Exo 2. Xem [giấy phép và thông báo của bên thứ ba](assets/licenses/).
