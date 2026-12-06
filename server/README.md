# Web lời chúc P5 trên Debian

Web: https://led.zanis.id.vn — MQTT ESP: `wss://mqtt.zanis.id.vn/mqtt`.

Mỗi ngày tối đa 4 lời chúc, 8 ngày trong lịch. Mỗi phút hiện một lời chúc toàn màn hình, luân phiên theo thứ tự; thời lượng mặc định 10 giây (5–30 giây). Ngày tính theo UTC+7, không lặp hàng năm. Mỗi lời tối đa 191 byte UTF-8; giao diện đếm dung lượng. Chữ dài chạy ngang. Lịch lưu SQLite trên server và NVS trên ESP, hết ngày tự dừng. MQTT retained giữ toàn bộ lịch; xóa hết ngày và lưu để xóa lịch trên ESP.

## Triển khai

```sh
cd ~/p5-clock
python3 bootstrap.py
docker network create p5-tunnel  # chỉ lần đầu
docker compose -p p5-clock up -d --build
docker network connect p5-tunnel cloudflared  # container tunnel hiện có
```

`bootstrap.py` tạo mật khẩu ngẫu nhiên trong `.env` và `secrets/access.txt`, chỉ chủ file đọc được. Không ghi đè bí mật đã có. Đăng nhập web bằng tài khoản trong `secrets/access.txt`. Không đưa các file này hoặc header `main/config/remote_seed.h` vào Git.

Tunnel thêm hai Public Hostname, loại HTTP:

| Hostname | Service |
|---|---|
| led.zanis.id.vn | http://p5-clock-web:8000 |
| mqtt.zanis.id.vn | http://p5-clock-broker:9001 |

Web dùng đăng nhập và CSRF. MQTT dùng username/password riêng, TLS bên ngoài qua Cloudflare. Không đặt trang đăng nhập Cloudflare Access trước hostname MQTT: ESP không thực hiện đăng nhập trình duyệt. Không mở cổng MQTT 1883 ra Internet. Hai cổng kiểm tra 18080/19001 chỉ bind loopback server.

`docker network connect` tồn tại qua restart, nhưng mất khi tạo lại container cloudflared. Trong compose quản lý cloudflared, thêm network external `p5-tunnel` vào danh sách mạng hiện có của dịch vụ và khai báo `networks: {p5-tunnel: {external: true}}` để duy trì khi recreate. Giữ nguyên các mạng cũ. Không cần restart tunnel khi chỉ thêm route trên dashboard.

## Cấu hình ESP

Giữ BOOT 2 giây, nối AP P5-CLOCK-xxxx và mở http://192.168.4.1. Mục MQTT: bật, URI `wss://mqtt.zanis.id.vn/mqtt`, device/user `clock-c878`, mật khẩu thiết bị trong file riêng. Mật khẩu đã lưu không trả về trình duyệt. Khi bật MQTT Wi-Fi được giữ để nhận tin; tắt MQTT trở về chế độ chỉ bật Wi-Fi lấy giờ mỗi ngày. TLS chỉ khởi tạo sau khi lấy được thời gian hợp lệ. Bản nạp ban đầu có thể dùng header seed riêng, chỉ áp dụng nếu chưa có cấu hình MQTT trong NVS.

Topic `p5/clock-c878/schedule`, QoS 1, retained:

```json
{"version":1,"events":[{"date":"2026-12-25","messages":["Chúc mừng Giáng sinh!","Bình an và hạnh phúc!"],"duration_s":10}]}
```

Payload tối đa 8192 byte. Chỉ publisher được ghi topic; thiết bị chỉ được đọc. Web ghi SQLite trước rồi tự gửi lại cho broker nếu bị mất kết nối; trạng thái web chỉ xác nhận kết nối broker, chưa phải xác nhận ESP đã nhận. Chỉnh sửa cùng lúc được chặn bằng revision để tránh ghi đè âm thầm.

## Vận hành và sao lưu

```sh
docker compose -p p5-clock ps
docker compose -p p5-clock logs --tail=50 web broker
curl -fsS http://127.0.0.1:18080/healthz
```

Sao lưu `.env`, `secrets/access.txt` và volume `p5-clock_web-data` chứa SQLite. Dừng web trong lúc sao chép volume hoặc dùng SQLite backup API để có bản sao nhất quán; lưu bản sao ở nơi riêng. Volume `p5-clock_mqtt-data` giữ retained message, có thể dựng lại từ SQLite. Không chạy `down -v` nếu muốn giữ dữ liệu. Đổi mật khẩu cần cập nhật `.env`, tạo lại broker-init/broker/web và cấu hình lại ESP khi đổi mật khẩu thiết bị.

Kiểm thử: `python -m unittest discover -s server/tests -v` (cài requirements trước). Firmware parser và lịch luân phiên có test độc lập tại `tools/test_greetings.cpp`.
