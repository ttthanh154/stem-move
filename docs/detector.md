# Nhận diện người chơi trên CPU

`Detector` nhận khung hình RGB24 liền hàng, xử lý trong RAM và trả về vị trí chưa lật. Nên để một người chơi đứng trọn trong hình và đủ sáng. Bộ nhận diện không lưu ảnh, không gửi ảnh qua mạng và tắt telemetry của ONNX Runtime.

Mô hình đầu chọn người có độ tin cậy cao nhất từ 0,60 trở lên và ước lượng tâm hông, vai, bán kính cơ thể. Mô hình thứ hai chỉ chạy khi đã tìm thấy người. Vùng xử lý là hình vuông quanh tâm hông, nới thêm 25% theo bán kính. Phần ngoài khung hình được đệm đen để giữ nguyên tỉ lệ.

Nếu độ tin cậy của tư thế đạt 0,50, `Detection::pose` chứa 33 điểm cơ thể theo thứ tự MediaPipe và mặt nạ 256 × 256. Giá trị mỗi điểm ảnh của mặt nạ chạy từ 0 đến 255 theo xác suất thuộc về người chơi. Tọa độ khớp và vùng mặt nạ tính theo chiều rộng và chiều cao ảnh gốc. Chúng có thể vượt ngoài ảnh. Độ tin cậy của khớp lấy giá trị thấp hơn giữa xác suất hiện diện và xác suất nhìn thấy. Khi tư thế chưa đủ rõ, kết quả nhận diện người vẫn còn và `pose` để trống.

## Nguồn và giấy phép

- [MediaPipe Person Detector trong OpenCV Zoo](https://github.com/opencv/opencv_zoo/tree/main/models/person_detection_mediapipe), tệp [ONNX tháng 3/2023](https://media.githubusercontent.com/media/opencv/opencv_zoo/main/models/person_detection_mediapipe/person_detection_mediapipe_2023mar.onnx) nguyên bản ở `assets/models/`. Xem [Apache 2.0](../assets/licenses/MediaPipe-Person.txt).
- [MediaPipe Pose Estimation trong OpenCV Zoo](https://github.com/opencv/opencv_zoo/tree/main/models/pose_estimation_mediapipe), tệp [ONNX tháng 3/2023](https://media.githubusercontent.com/media/opencv/opencv_zoo/main/models/pose_estimation_mediapipe/pose_estimation_mediapipe_2023mar.onnx) nguyên bản ở `assets/models/`. Xem [Apache 2.0](../assets/licenses/MediaPipe-Pose.txt).
- [Microsoft.ML.OnnxRuntime 1.20.1](https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime/1.20.1) bản CPU x64, trích từ [gói NuGet](https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.20.1/microsoft.ml.onnxruntime.1.20.1.nupkg). Thư mục `vendor/onnxruntime` chứa `build/native/include/onnxruntime_c_api.h` và thư viện từ `runtimes/{linux-x64,win-x64}/native`. Xem [MIT](../assets/licenses/ONNXRuntime.txt) và [thông báo bên thứ ba](../assets/licenses/ONNXRuntime-ThirdPartyNotices.txt).

Đặt `libonnxruntime.so` trên Linux hoặc `onnxruntime.dll` trên Windows cạnh tệp thực thi. Windows cần [Microsoft Visual C++ Redistributable x64](https://aka.ms/vs/17/release/vc_redist.x64.exe). Bộ nhận diện chỉ nạp thư viện qua đường dẫn tuyệt đối trong thư mục ứng dụng.

| Tệp | SHA-256 |
| --- | --- |
| `person_detection_mediapipe_2023mar.onnx` | `47fd5599d6fa17608f03e0eb0ae230baa6e597d7e8a2c8199fe00abea55a701f` |
| `pose_estimation_mediapipe_2023mar.onnx` | `9d89c599319a18fb7d2e28451a883476164543182bafca5f09eb2cf767ed2f3f` |
| `microsoft.ml.onnxruntime.1.20.1.nupkg` | `9c32108e9a1c78b090a95c2a219f244dd5f067d4caf68fb0f967103f3f20839c` |
| `libonnxruntime.so` | `a5faaf78a37590d3fe640f887620e74f6022d34550172b91ad2131bf0ad77d64` |
| `onnxruntime.dll` | `4cb41e89b8bf30578e1dd95e9c40292d61974a4bfcd666409302c4f0c5aa8ce0` |
