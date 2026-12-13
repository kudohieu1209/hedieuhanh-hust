# xv6-riscv: TTY Layer & Job Control

> **Môn học:** Hệ điều hành (ET4291) — HUST — Học kỳ 2026.1  
> **Giảng viên hướng dẫn:** TS. Phạm Văn Tiến  
> **Đề tài 27:** TTY Layer & Job Control trên xv6-riscv  
> **Mã nguồn gốc:** `mit-pdos/xv6-riscv` (commit `06aad25`)

### 👥 Thành viên nhóm thực hiện

| STT | Họ và tên | MSSV | GitHub | Nhiệm vụ chính |
|:---:|:---|:---:|:---:|:---|
| 1 | Mai Duy Hiếu | 20223967 | [@kudohieu1209](https://github.com/kudohieu1209) | TTY Layer |
| 2 | Nguyễn Huy Hoàng | 20227610 | [@nguyenhuyhoang1810](https://github.com/nguyenhuyhoang1810) | Process & Signal |
| 3 | Vũ Tuấn Anh | 20223864 | [@tuananhvu1006](https://github.com/tuananhvu1006) | Shell & Testing |

---

## 📌 Tổng quan đề tài

Dự án hiện thực hóa lớp điều khiển thiết bị đầu cuối (**TTY Layer**) và cơ chế quản lý công việc (**Job Control**) trên hệ điều hành giáo trình **xv6-riscv**, mô phỏng các tính năng cốt lõi của các hệ điều hành họ Unix/Linux theo định hướng POSIX (dạng thu gọn: chưa có session, chưa có signal handler tự định nghĩa, `tcsetpgrp()` chưa kiểm tra `SIGTTOU`).

### Các tính năng chính đã hoàn thành:

1. **Lớp thiết bị đầu cuối (TTY Layer):**
   - Hỗ trợ 3 chế độ nhập xuất qua `ioctl` (`TCGETS`, `TCSETS`):
     - **Cooked (Canonical):** Kernel đệm dòng, hỗ trợ sửa dòng (Backspace, `^U`, `^W`), chỉ đánh thức khi gặp ký tự xuống dòng (`\n`).
     - **No-Echo:** Tương tự Cooked nhưng ẩn ký tự gõ vào (phục vụ nhập mật khẩu).
     - **Raw:** Trả về ngay lập tức từng byte gõ phím mà không qua xử lý đệm, không echo.
   - Nhóm tiến trình tiền cảnh (**Foreground Process Group**) qua `TIOCGPGRP` / `TIOCSPGRP`.
   - Ngăn chặn đọc ngầm: Tiến trình nền gọi `read()` từ TTY sẽ nhận tín hiệu `SIGTTIN` và tự động dừng.

2. **Cơ chế Tín hiệu & Quản lý Tiến trình (Signals & Process Groups):**
   - Bổ sung trường `pgid` (Process Group ID), hỗ trợ `setpgid()`, `getpgid()`.
   - Bổ sung trạng thái tiến trình `STOPPED` trong `enum procstate`.
   - Cơ chế phát và chuyển giao tín hiệu thu nhỏ: `SIGINT` (Ctrl-C), `SIGTSTP` (Ctrl-Z), `SIGCONT` (tiếp tục), `SIGHUP` (ngắt kết nối), `SIGTTIN` (tiến trình nền đọc terminal).
   - Mở rộng lệnh hệ thống `waitpid()` hỗ trợ cờ `WNOHANG`, `WUNTRACED` và trả về trạng thái chi tiết theo định dạng POSIX (`WIFEXITED`, `WIFSIGNALED`, `WIFSTOPPED`).
   - Xử lý tiến trình mồ côi bị dừng (Orphaned Stopped Process) kích hoạt `SIGHUP` + `SIGCONT` khi reparent về `init`.

3. **Shell tương tác (Job Control Shell):**
   - Quản lý bảng job: Thực thi đa tiến trình tiền cảnh và hậu cảnh (hỗ trợ toán tử `&`, pipeline `|`).
   - Các lệnh nội dựng (built-in commands): `jobs`, `fg`, `bg`, `kill %n`, `history`, `exit`.
   - Tự động lưu và khôi phục chế độ TTY của từng job khi chuyển đổi giữa tiền cảnh và nền.

4. **Tính năng mở rộng (Stretch Goals):**
   - **Line Editor & History:** Soạn thảo dòng lệnh nâng cao trong chế độ Raw (di chuyển con trỏ qua phím mũi tên Trái/Phải, Home, End, `^A`, `^E`, xóa dòng `^U`, xem lại lịch sử lệnh qua mũi tên Lên/Xuống).
   - **Virtual Terminals (Multi-TTY):** Khởi tạo nhiều shell độc lập trên 2 terminal ảo (`console` và `tty1`), chuyển đổi linh hoạt qua phím nóng `Ctrl-T`.

---

## 📂 Cấu trúc tài liệu dự án

* [`DESIGN.md`](DESIGN.md): Tài liệu thiết kế kiến trúc kỹ thuật chi tiết (cấu trúc `proc`, các syscall mới, máy trạng thái, cơ chế ngắt và TTY buffer).
* [`test-jobctl.py`](test-jobctl.py): Kịch bản Python tự động mô phỏng phím gõ từ máy host qua thư viện `pexpect` để kiểm thử toàn diện 12 ca kiểm thử.

Mã nguồn kernel được chia theo phân hệ; tên file giữ nguyên như xv6 gốc:

| Thư mục | Nội dung |
|---|---|
| `kernel/` (gốc) | dùng chung cho cả kernel: `types.h`, `param.h`, `defs.h` |
| `kernel/arch/` | phần cứng RISC-V: `riscv.h`, `memlayout.h` |
| `kernel/boot/` | khởi động: `entry.S`, `start.c`, `main.c`, `kernel.ld` |
| `kernel/trap/` | bẫy, ngắt, syscall: `trap.c`, `kernelvec.S`, `trampoline.S`, `syscall.c/h` |
| `kernel/proc/` | tiến trình, tín hiệu: `proc.c/h`, `swtch.S`, `sysproc.c`, `exec.c`, `elf.h`, `signal.h`, `wait.h` |
| `kernel/mm/` | bộ nhớ: `vm.c/h`, `kalloc.c` |
| `kernel/lock/` | khoá: `spinlock.c/h`, `sleeplock.c/h` |
| `kernel/fs/` | hệ thống file: `bio.c`, `buf.h`, `log.c`, `fs.c/h`, `file.c/h`, `pipe.c`, `sysfile.c`, `stat.h`, `fcntl.h` |
| `kernel/tty/` | lớp TTY: `console.c`, `termios.h` |
| `kernel/drivers/` | driver phần cứng: `uart.c`, `plic.c`, `virtio_disk.c`, `virtio.h` |
| `kernel/lib/` | tiện ích: `string.c`, `printk.c` |

Makefile đưa mọi thư mục trên vào đường dẫn include, nên trong kernel vẫn viết `#include "spinlock.h"` như cũ. Chương trình trong `user/` và `mkfs/` ghi đủ đường dẫn, ví dụ `#include "kernel/fs/stat.h"`.

---

## 🚀 Hướng dẫn cài đặt & Chạy thử nghiệm

### Yêu cầu môi trường
* Hệ điều hành: Ubuntu 22.04 / 24.04 / 26.04 LTS (x86_64)
* Toolchain RISC-V: `gcc-riscv64-linux-gnu`
* Bộ giả lập phần cứng: `qemu-system-riscv64`
* Python 3 & thư viện: `python3-pexpect` (cho test tự động)

```bash
# Cài đặt gói phụ thuộc trên Ubuntu/Debian
sudo apt update
sudo apt install -y build-essential gcc-riscv64-linux-gnu qemu-system-misc python3 python3-pexpect
```

### Biên dịch & Khởi động xv6
```bash
# Xóa build cũ và biên dịch lại
make clean
make qemu
```

> **Cách thoát QEMU:** Nhấn tổ hợp phím `Ctrl-A` rồi bấm phím `x`.

---

## 🎬 Kịch bản demo (khoảng 5 phút)

Chạy `make clean && make qemu` trước, rồi gõ lần lượt các mục dưới đây.

### 1. Yêu cầu chính của đề: Ctrl-Z → bg → fg → Ctrl-C

```
$ counter                 ← in số mỗi giây
counter[4]: 1
counter[4]: 2
^Z                        ← Ctrl-Z
[1]+ Stopped	counter
$ jobs
[1]+ Stopped	counter
  (nhấn Ctrl-P: dòng "4 4 stop   counter" — kernel thấy trạng thái STOPPED, pgid 4)
$ bg
[1]+ Running	counter &
counter[4]: 3             ← vẫn chạy, nhưng shell đã nhận lệnh khác
$ fg
counter
counter[4]: 5
^C                        ← Ctrl-C
$
```

### 2. Pipeline là một job

```
$ counter | cat
^Z
[1]+ Stopped	counter | cat
  (Ctrl-P: sh, counter, cat cùng một pgid, đều "stop")
$ fg
^C
```

### 3. Chương trình chiếm CPU (dừng nhờ ngắt timer)

```
$ spin
.....^Z
[1]+ Stopped	spin
$ kill %1
$ jobs
[1]+ Killed	spin
```

### 4. Tiến trình nền đọc bàn phím → SIGTTIN

```
$ cat &
[1] 7
$ jobs
[1]+ Stopped (tty input)	cat
$ fg
cat
hello                     ← gõ
hello                     ← cat in lại
(Ctrl-D)
```

### 5. 3 chế độ terminal qua ioctl

```
$ ttydemo noecho          ← gõ mật khẩu, không hiện chữ
$ ttydemo raw             ← mỗi phím hiện mã ngay; Ctrl-C chỉ là "key ^C = 3"; q để thoát
$ ttydemo cooked          ← thử Backspace, Ctrl-U, Ctrl-W
```

### 6. Ctrl-C ở dấu nhắc lệnh

```
$ half a line^C           ← gõ dở rồi Ctrl-C: bỏ cả dòng, shell không chết
$ echo fresh-line
fresh-line
```

### 7. Thoát shell khi còn job đang dừng → SIGHUP + SIGCONT

```
$ counter
counter[4]: 1
^Z
[1]+ Stopped	counter
$ exit
init: starting sh on console   ← init khởi động shell mới
$
  (Ctrl-P: không còn counter. Job mồ côi được kernel gửi SIGHUP rồi SIGCONT
   nên kết thúc, không bị kẹt ở trạng thái stop mãi)
```

### 8. Stretch goal

- **Lịch sử lệnh:** ↑/↓ để duyệt, ←/→ để sửa giữa dòng, gõ `history` để xem danh sách.
- **Terminal thứ hai:** Ctrl-T → `[tty1]`, chạy `counter` ở đó, Ctrl-T quay về `[tty0]` (output của tty1 không lẫn vào), Ctrl-T lần nữa sẽ thấy phần output đã được giữ lại.

---

## 🧪 Kiểm thử (Testing)

### 1. Kiểm thử tự động tính năng TTY & Job Control
Kịch bản test tự động khởi động QEMU và tự động giả lập bấm phím (Ctrl-C, Ctrl-Z, bg, fg, Ctrl-T, mũi tên, pipe, signals). 12 test này chính là các mục 1–8 của kịch bản demo ở trên, chỉ khác là script tự gõ phím (khoảng 2 phút):
```bash
python3 test-jobctl.py
```
*(Kết quả mong đợi: `12/12 tests passed`)*

### 2. Kiểm thử tương thích toàn bộ hệ thống gốc xv6
Đảm bảo các thay đổi không phá vỡ bất kỳ tính năng tiêu chuẩn nào của xv6:
```bash
$ usertests
```
*(Kết quả mong đợi: `ALL TESTS PASSED`)*
