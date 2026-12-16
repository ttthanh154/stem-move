# Nhận diện người chơi trên CPU

`Detector` nhận khung hình RGB24 liền hàng, xử lý trong RAM và trả về vị trí chưa lật. Mô hình ước lượng tâm hông, vai và bán kính cơ thể. Game chọn người có độ tin cậy cao nhất từ 0,60 trở lên. Khung bao ước lượng cho tư thế đứng có thể không bao hết tay dang rộng. Nên để một người chơi đứng trọn trong hình và đủ sáng. Bộ nhận diện không lưu ảnh, không gửi ảnh qua mạng và tắt telemetry của ONNX Runtime.

## Nguồn và giấy phép

- [MediaPipe Person Detector trong OpenCV Zoo](https://github.com/opencv/opencv_zoo/tree/main/models/person_detection_mediapipe), tệp [ONNX tháng 3/2023](https://media.githubusercontent.com/media/opencv/opencv_zoo/main/models/person_detection_mediapipe/person_detection_mediapipe_2023mar.onnx) nguyên bản ở `assets/models/`. Xem [Apache 2.0](../assets/licenses/MediaPipe-Person.txt).
- [Microsoft.ML.OnnxRuntime 1.20.1](https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime/1.20.1) bản CPU x64, trích từ [gói NuGet](https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.20.1/microsoft.ml.onnxruntime.1.20.1.nupkg). Thư mục `vendor/onnxruntime` chứa `build/native/include/onnxruntime_c_api.h` và thư viện từ `runtimes/{linux-x64,win-x64}/native`. Xem [MIT](../assets/licenses/ONNXRuntime.txt) và [thông báo bên thứ ba](../assets/licenses/ONNXRuntime-ThirdPartyNotices.txt).

Đặt `libonnxruntime.so` trên Linux hoặc `onnxruntime.dll` trên Windows cạnh tệp thực thi. Windows cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe). Bộ nhận diện chỉ nạp thư viện qua đường dẫn tuyệt đối trong thư mục ứng dụng.

| Tệp | SHA-256 |
| --- | --- |
| `person_detection_mediapipe_2023mar.onnx` | `47fd5599d6fa17608f03e0eb0ae230baa6e597d7e8a2c8199fe00abea55a701f` |
| `microsoft.ml.onnxruntime.1.20.1.nupkg` | `9c32108e9a1c78b090a95c2a219f244dd5f067d4caf68fb0f967103f3f20839c` |
| `libonnxruntime.so` | `a5faaf78a37590d3fe640f887620e74f6022d34550172b91ad2131bf0ad77d64` |
| `onnxruntime.dll` | `4cb41e89b8bf30578e1dd95e9c40292d61974a4bfcd666409302c4f0c5aa8ce0` |
