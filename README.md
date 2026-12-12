# LED text — nhánh khôi phục

Nhánh `codex/restore-led-text` khởi động ứng dụng chạy chữ và web điều khiển cũ; không khởi động đồng hồ hay MQTT lịch lời chúc. Giữ nguyên chân HUB75 của ESP32-S3. Bản đồng hồ vẫn ở `feature/p5-clock`.

Kết nối AP `HUB75-LED-xxxx` rồi mở `http://192.168.4.1` để chỉnh chữ, font, màu và tốc độ. Tên AP thực tế tùy cấu hình riêng của mạch và được ghi trong log khởi động.

---

# Đồng hồ P5 — ESP32-S3, panel HUB75 64×32

Nhánh `feature/p5-clock` chuyển ứng dụng sang đồng hồ Việt Nam (UTC+7).

![Xem trước bitmap giờ và lịch](docs/clock-preview.png)

[Chuyển động hai chấm theo giây](docs/clock-colon-bounce.gif)

- Chỉ hai hàng: giờ/phút 24 giờ kiểu **LED 7 đoạn**, cao **21 px**, lịch bitmap cao **8 px** (nét gốc, không kéo giãn).
- Thanh giây rainbow chỉ cao 1 pixel ở hàng 22 giữa giờ và lịch: 30 giây đi trái → phải, 30 giây quay phải → trái, đủ một phút. Chuyển động cập nhật theo deadline mỗi 10 ms, không có viền quanh màn hình.
- Hai chấm của dấu `:` chuyển động vào nhau rồi nảy ra mỗi giây; màu giờ thay đổi mỗi giờ, màu lịch thay đổi mỗi ngày tại UTC+7. Dấu `/` luôn màu trắng để dễ phân biệt với chữ lịch.
- Hàng lịch luân phiên mỗi **6 giây**: `T6 27/11/26` và `19/10 AL` (thêm `N` nếu tháng nhuận).
- Khi đổi lịch, dòng mới trượt lên trong **400 ms**; giờ luôn đứng yên. Có thể chỉnh trong `main/config/app_config.h`.
- Âm lịch tính tại máy theo UTC+7, có tháng nhuận; không phụ thuộc API lịch.
- Khi tắt lời chúc MQTT: sau đồng bộ NTP thành công, tắt Wi-Fi hoàn toàn 24 giờ. Khi bật MQTT: giữ Wi-Fi để nhận lời chúc, vẫn đồng bộ giờ mỗi ngày. Tác vụ chờ giữa các lần cập nhật; DMA tiếp tục quét LED. Độ sáng mặc định 48/255.

## Lời chúc từ xa

Web điện thoại: **https://led.zanis.id.vn**. Chọn ngày dương lịch theo giờ Việt Nam, thêm lời chúc rồi lưu. Trong đúng ngày đó, mỗi phút đồng hồ hiện một lời chúc toàn màn hình; nhiều lời chúc được luân phiên. Mặc định 10 giây/lần, có thể chọn 5–30 giây. Chữ tiếng Việt dùng DejaVu Sans Bold cỡ 16; dòng dài chạy ngang với nội suy độ sáng giữa hai cột LED. Hết ngày tự trở lại đồng hồ.

Bật/tắt hoặc đổi MQTT bằng mục **Lời chúc từ xa** trên trang cấu hình AP. Lịch nhận được lưu trên ESP để tiếp tục hiển thị khi mất mạng; sau mất nguồn hoàn toàn vẫn cần Internet để lấy lại giờ. Hướng dẫn server, sao lưu và Cloudflare: [server/README.md](server/README.md).

## Cấu hình Wi-Fi

1. Lần đầu, kết nối mạng **P5-CLOCK-xxxx** (không mật khẩu).
2. Mở **http://192.168.4.1**: trang tự quét Wi-Fi **2.4 GHz**, chọn mạng rồi nhập mật khẩu. Có nút **Quét lại Wi-Fi**, mức sóng và ô nhập thủ công cho mạng ẩn.
3. Mạch thử kết nối và lấy giờ trong 60 giây. Chỉ lưu Wi-Fi vào NVS sau khi lấy giờ thành công; sau đó AP tắt; Wi-Fi tiếp tục chạy nếu đã bật MQTT.
4. Sai mật khẩu / mất Internet: AP vẫn mở để nhập lại. Cấu hình đã lưu trước đó được giữ nguyên.
5. Giữ **BOOT (GPIO0) 2 giây** để mở lại AP. Nếu đồng hồ đã có giờ và Wi-Fi đã lưu, AP tự đóng sau 5 phút không thử kết nối.

Khởi động lại sẽ tự dùng Wi-Fi đã lưu để lấy giờ. Nếu đồng bộ hàng ngày thất bại, đồng hồ tiếp tục chạy bằng giờ hệ thống và thử lại sau 1 giờ. Khi chưa có cấu hình Wi-Fi và chưa lấy được giờ, màn hình chỉ hiện `SETTING`; đã lưu Wi-Fi hoặc đang thử kết nối thì hiện `CONNECTING`, không hiện IP. Mất nguồn hoàn toàn cần lấy giờ lại qua Internet; chưa có RTC pin dự phòng.

Không dùng deep sleep/light sleep khi hiển thị liên tục: các chế độ này dừng ngoại vi quét HUB75. Điện tiêu thụ thực tế và sai số giờ trong 24 giờ cần đo trên mạch; panel LED thường là phần tiêu thụ chính.

## Phần cứng và build

Đã giữ nguyên chân panel trong `main/config/app_config.h` theo cấu hình ESP32-S3 đang có trên máy:

| HUB75 | R1 | G1 | B1 | R2 | G2 | B2 | A | B | C | D | E | LAT | OE | CLK |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| GPIO | 10 | 11 | 12 | 16 | 17 | 18 | 35 | 36 | 37 | 38 | -1 | 5 | 6 | 4 |

Panel 64×32 scan 1/16, driver FM6126A. Dùng nguồn 5V phù hợp và nối chung GND.
ESP-IDF **5.5.4**, target **esp32s3**, flash **2MB**.

```sh
git clone --recursive -b feature/p5-clock https://github.com/Hoangminhfcb/esp32-p5-clock.git
cd esp32-p5-clock
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

Không cần sửa `secrets.h`: firmware đồng hồ dùng cấu hình Wi-Fi qua web.
Thư viện HUB75 được khóa bằng submodule; chạy `git submodule update --init --recursive` nếu clone thiếu.

## Kiểm tra trên máy (GCC C++17)

```sh
g++ -std=c++17 -Wall -Wextra -Werror -I main tools/test_lunar.cpp main/app/lunar.cpp -o build/test_lunar.exe
./build/test_lunar.exe
g++ -std=c++17 -Wall -Wextra -Werror -I main tools/test_clock_layout.cpp main/gfx/clock_face.cpp main/gfx/color.cpp -o build/test_clock_layout.exe
./build/test_clock_layout.exe
```

Các mốc kiểm tra gồm Tết 2024–2027, tháng 2 nhuận 2023, chuyển năm; kiểm tra miền giá trị và tính liên tiếp của 36.525 ngày trong 2000–2099 và giới hạn pixel cho mọi giờ/phút và ngày/tháng. Đây không phải đối chiếu toàn bộ lịch thiên văn trong 100 năm.

Mã ứng dụng bảng chữ/ghép màn hình cũ vẫn được giữ làm tham khảo nhưng không được biên dịch trong nhánh đồng hồ. Tài liệu cũ trong `docs/` mô tả ứng dụng bảng chữ.

## Font đồng hồ

Giờ lấy chính mẫu số 8 người dùng cung cấp trong `tools/gen_fonts/font_src/pixil-digit-8.png`, tách thành bảy đoạn để sinh đủ 0–9; mỗi số 12×21. Số 8 được kiểm tra khớp từng pixel với ảnh mẫu. Ô giờ bắt đầu (0,0), dùng cột 0–62 và chừa cột 63. Lịch Spleen nằm ở hàng 24–31, sát đáy. Bitmap đã sinh được commit nên build ESP-IDF không cần Pillow.

Sinh lại bằng `python tools/gen_clock_font.py` (cần Pillow). Giấy phép chữ lịch: `tools/gen_fonts/font_src/LICENSE-Spleen.txt`.

API cấu hình: `GET /scan?refresh=1` yêu cầu quét; `GET /scan` trả `scanning` và danh sách `{ssid,rssi,secured}`. Quét thực hiện trong tác vụ mạng; màn hình vẫn cập nhật độc lập. Chặn quét khi đang thử kết nối để tránh xung đột driver.

Kiểm tra luồng chọn Wi-Fi: `node tools/test_clock_portal.cjs` (Node.js, không cần cài dependency).

## Phối màu tùy chọn

Giữ BOOT 2 giây, vào Wi-Fi cấu hình và mở **Phối màu đồng hồ và lịch**. Mỗi bộ có 4 màu gốc tùy chọn. Bấm **Lưu bảng màu** để lưu riêng vào NVS (không cần nhập lại mật khẩu Wi-Fi). Giờ nội suy 24 màu cho 24 giờ; lịch nội suy 28 màu và đổi theo ngày dân sự Việt Nam. Bảng màu được giữ sau khi mất điện. Dấu `/` vẫn trắng; thanh giây luôn rainbow.

API bảng màu: `GET /palette` và `POST /palette` với `{"time":["#RRGGBB",...],"date":["#RRGGBB",...]}`; mỗi mảng đúng 4 màu.
