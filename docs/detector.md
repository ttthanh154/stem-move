# Theo dõi người chơi trên CPU

`Detector` xử lý các khung hình RGB24 trong RAM và trả về tọa độ chuẩn hóa trước khi lật gương. Mỗi lượt dành cho một người chơi. ONNX Runtime tắt telemetry. Game không lưu ảnh hay gửi ảnh ra ngoài.

## Khóa học viên trong một phiên camera

Game khóa tự động sau ít nhất ba quan sát ổn định trong tối thiểu 150 mili giây ở giữa hình. Giáo viên có thể bấm vào phần thân trên của học viên trong hình xem thử. Tọa độ chuột được chuyển về ảnh camera gốc, bao gồm phần đệm và chế độ gương. Việc chọn lại hủy các kết quả còn chờ từ lần khóa trước.

Khi có nhiều người, game so sánh vị trí, kích thước ước lượng và hai mẫu màu trên áo. Các mẫu chỉ tồn tại trong RAM của phiên camera. Game không ghi khuôn mặt hay lưu hồ sơ nhận dạng. Nếu bị che hoặc có hai ứng viên tương đương, game bỏ qua quan sát. Khi mất dấu liên tục 2,5 giây, cần chọn lại bằng phím **R** hoặc bấm vào người chơi trên màn xem thử. Tắt camera, tạm dừng hay đổi thiết bị sẽ kết thúc phiên khóa.

Nên đặt camera ngang tầm học viên. Tránh để người khác đứng sát ngay sau lưng hoặc đi cắt ngang, nhất là khi mặc đồng phục giống nhau. Khóa dựa trên tín hiệu hình ảnh có thể nhầm nếu nhiều người che nhau ở cùng vị trí.

## Tọa độ chọn ô

MediaPipe Person Detector tìm người với độ tin cậy từ 0,60. Nếu quá 350 mili giây chưa có tọa độ mới, game bỏ vùng cắt cũ nhưng giữ khóa học viên.

Game đo độ tương phản trên một mẫu nhỏ của ảnh. Khi nền và áo gần màu nhau, bước thu phóng điều chỉnh độ tương phản đầu vào của mô hình và giữ nguyên hình xem trước. Nếu mất dấu trên toàn khung ngang, mỗi ảnh mới thử thêm tối đa một vùng gần hơn, tại hai mức phóng đại quanh vị trí dự kiến hoặc ở các ô khác. Ở vùng phóng to, game yêu cầu độ tin cậy từ 0,70 và loại tâm quá sát biên vùng cắt. Khi đã thấy người, vùng cắt có thể bám theo vị trí mới. Nếu mất dấu trong vùng đó, game kiểm tra lại toàn ảnh ngay. Game luôn đọc điểm ảnh của khung mới và đổi tọa độ về ảnh gốc trước khi chọn ô hay vẽ viền.

Mô hình trả về hai tâm ước lượng, một ở vùng hông và một ở phần thân trên. Game tăng trọng số của phần thân trên khi vùng hông tiến tới hoặc vượt mép dưới hình. Tọa độ ngang được lấy trước khi cắt khung bao theo biên ảnh để người chơi ở sát mép vẫn chọn đúng ô. Việc chọn đáp án chỉ dùng tọa độ ngang của người và độ tin cậy. Trò chơi không kiểm tra tư thế, chiều cao, chân hay vị trí trên sàn.

## Hiệu ứng viền sáng

Sau khi nhận ra người, game dùng vùng xử lý nới thêm 25% theo bán kính cơ thể. Phần ngoài khung hình được đệm đen trước khi đưa vào mô hình. Trò chơi chỉ yêu cầu đầu ra độ tin cậy và mặt nạ của mô hình thứ hai. Khi độ tin cậy đạt 0,50, `Detection::silhouette` chứa mặt nạ 256 × 256 với độ đục từ 0 đến 255. Vùng mặt nạ và khung hình dùng chung tọa độ để viền bám theo ảnh gốc.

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
