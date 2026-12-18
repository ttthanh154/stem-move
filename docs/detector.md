# Theo dõi người chơi trên CPU

`Detector` xử lý các khung hình RGB24 trong RAM và trả về tọa độ chuẩn hóa trước khi lật gương. Trò chơi dành cho một người trong khung hình. ONNX Runtime tắt telemetry. Game không lưu ảnh hay gửi ảnh ra ngoài.

## Tọa độ chọn ô

MediaPipe Person Detector tìm người với độ tin cậy từ 0,60. Khi có nhiều ứng viên, trò chơi ưu tiên vị trí gần người vừa nhận diện. Nếu trong 350 mili giây không nhận ra người hoặc độ phân giải thay đổi, game bỏ vị trí cũ và tìm lại trên toàn khung hình.

Mô hình trả về hai tâm ước lượng, một ở vùng hông và một ở phần thân trên. Game tăng trọng số của phần thân trên khi vùng hông tiến tới hoặc vượt mép dưới hình. Tọa độ ngang được lấy trước khi cắt khung bao theo biên ảnh để người chơi ở sát mép vẫn chọn đúng ô. Việc chọn đáp án chỉ dùng tọa độ ngang của người và độ tin cậy. Trò chơi không kiểm tra tư thế, chiều cao, chân hay vị trí trên sàn.

## Hiệu ứng viền sáng

Sau khi nhận ra người, game dùng vùng xử lý hình vuông nới thêm 25% theo bán kính cơ thể. Phần ngoài khung hình được đệm đen để giữ nguyên tỉ lệ. Trò chơi chỉ yêu cầu đầu ra độ tin cậy và mặt nạ của mô hình thứ hai. Khi độ tin cậy đạt 0,50, `Detection::silhouette` chứa mặt nạ 256 × 256 với độ đục từ 0 đến 255. Vùng mặt nạ và khung hình dùng chung tọa độ để viền bám theo ảnh gốc.

Nếu thiếu mô hình tạo viền hoặc không có mặt nạ phù hợp, nhận diện người và đồng hồ chọn đáp án vẫn hoạt động. Mô hình nhận diện người và thư viện ONNX Runtime luôn cần thiết khi chơi bằng camera.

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
