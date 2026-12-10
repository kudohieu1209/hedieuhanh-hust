# Báo cáo Kiểm thử Hồi quy & Kịch bản Demo (Đề tài 27)

Tài liệu này ghi nhận kết quả kiểm thử thực tế cho dự án **TTY Layer & Job Control trên xv6-riscv** (Issue #9), xác nhận các tính năng mới hoạt động ổn định và không gây lỗi hồi quy cho hệ thống xv6 gốc.

---

## 1. Môi trường kiểm thử

- **Hệ điều hành:** Ubuntu 24.04 LTS (`x86_64`)
- **Trình biên dịch RISC-V:** `riscv64-unknown-elf-gcc`
- **Giả lập phần cứng:** `qemu-system-riscv64`
- **Kiểm thử tự động:** Python 3 + `pexpect 4.9.0`
- **Kiểm tra định dạng mã nguồn:** `clang-format 20.1.2`

---

## 2. Kết quả kiểm thử hồi quy tổng thể

| Hạng mục | Lệnh thực thi | Kết quả thực tế | Trạng thái |
| :--- | :--- | :--- | :-: |
| **Biên dịch sạch** | `make clean && make kernel/kernel fs.img` | Biên dịch thành công, không có lỗi hay cảnh báo (`-Werror`) | **PASS** |
| **Định dạng mã nguồn** | `make fmt && git diff --exit-code` | Không có sai lệch định dạng theo `.clang-format` | **PASS** |
| **Hồi quy xv6 gốc** | `./test-xv6.py usertests` | `ALL TESTS PASSED` (6 phút 59 giây) | **PASS** |
| **Phục hồi File System** | `./test-xv6.py crash` | `OK` cả 3 ca (`Test recovery of log`, `Test recovery of an orphaned file` x2) | **PASS** |
| **Tự động TTY & Job Control (baseline)** | `python3 test-jobctl.py` (trên `main` / PR #10) | `12/12 tests passed` (1 phút 17 giây) | **PASS** |
| **Tự động TTY & Job Control (mở rộng - Issue #8)** | `python3 test-jobctl.py` (trên nhánh `test/jobctl-coverage`) | `18/18 tests passed` (2 phút 38 giây); chạy lặp lại 6 test mới `6/6 passed` | **PASS** |

---

## 3. Chi tiết các nhóm chức năng đã xác minh

1. **Chức năng gốc của xv6-riscv (`usertests` & `crash`):**
   - Toàn bộ các nhóm test hệ thống tệp (`bigdir`, `manywrites`, `bigfile`, `truncate*`, `unlink*`), bộ nhớ ảo (`sbrk*`, `lazy_*`, `kernmem`, `MAXVAplus`), tiến trình & pipe (`forktest`, `pipe1`, `killstatus`, `preempt`, `reparent`) đều vượt qua (`ALL TESTS PASSED`).
2. **TTY Layer (`kernel/console.c`, `kernel/termios.h`):**
   - 3 chế độ `TTY_COOKED`, `TTY_NOECHO`, `TTY_RAW` qua `ioctl(TCGETS/TCSETS)`.
   - Chỉnh sửa dòng trong cooked mode (`Backspace`, `^U`, `^W`) và bảo vệ đọc nền (`SIGTTIN`).
   - 2 Virtual Terminals (`console` và `tty1`), chuyển đổi qua `Ctrl-T`, lưu và hiển thị lại `obuf`.
3. **Process Groups & Signals (`kernel/proc.c`, `kernel/signal.h`, `kernel/wait.h`):**
   - `setpgid`/`getpgid`, trạng thái `STOPPED` qua `stopcheck()`.
   - `SIGINT` (`Ctrl-C`), `SIGTSTP` (`Ctrl-Z`), `SIGCONT`, `SIGKILL`, `SIGTTIN`, và xử lý tiến trình mồ côi bị dừng (`SIGHUP` + `SIGCONT` trong `reparent()`).
   - `waitpid()` hỗ trợ `WNOHANG`, `WUNTRACED` và giải mã `status` chuẩn POSIX.
4. **Shell Job Control, Line Editor & History (`user/sh.c`):**
   - Bảng job (`MAXJOBS=16`), built-in `jobs`, `fg`, `bg`, `kill %n`, `history`, `exit`, `cd`.
   - Cập nhật `curjob` khi job kết thúc (`updatecurjob()`), kiểm tra chặt Job ID trong `jobarg()`, từ chối lệnh chỉ có `&`.
   - Lưu và khôi phục `termios` (`j->tmodes` và `shell_tmodes`) khi dừng/tiếp tục job.

---

## 4. Hạn chế đã biết (không phải lỗi hồi quy)

Theo thiết kế thu gọn trong [`DESIGN.md`](DESIGN.md):
- Chưa hỗ trợ user-level signal handler (`sigaction`, `sigreturn`); Shell dùng `waitpid(..., WNOHANG | WUNTRACED)` trước mỗi prompt thay cho `SIGCHLD`.
- Chưa hỗ trợ `session` (`setsid`) và `SIGTTOU` (tiến trình nền vẫn ghi được ra terminal; `tcsetpgrp()` chưa chặn tiến trình nền).
- Lệnh built-in `kill %n` chỉ gửi `SIGKILL`; muốn gửi tín hiệu khác cho cả nhóm cần gọi `/kill -SIG -<pgid>`.
- Line Editor (`readline()` ở `TTY_RAW`) chưa hỗ trợ phím `Ctrl-W` (tính năng này chỉ có ở `TTY_COOKED` trong kernel).

---

## 5. Kịch bản Demo bảo vệ đồ án (~5 phút)

Khởi động hệ thống bằng `make clean && make qemu`, sau đó thực hiện lần lượt 8 mục trong [`README.md`](README.md#L82-L177):

1. **Vòng đời Job Control (`Ctrl-Z` → `bg` → `fg` → `Ctrl-C`):** `counter` → `Ctrl-Z` → `jobs` → `Ctrl-P` (xem trạng thái `stop` và `pgid`) → `bg` → `fg` → `Ctrl-C`.
2. **Pipeline là một Job:** `counter | cat` → `Ctrl-Z` → `Ctrl-P` (chứng minh `sh`, `counter`, `cat` cùng một `pgid`) → `fg` → `Ctrl-C`.
3. **Tiến trình CPU-bound dừng qua ngắt timer:** `spin` → `Ctrl-Z` → `kill %1` → `jobs`.
4. **Tiến trình nền đọc terminal (`SIGTTIN`):** `cat &` → `jobs` (`Stopped (tty input)`) → `fg` → nhập chuỗi → `Ctrl-D`.
5. **3 chế độ terminal qua `ioctl`:** `ttydemo noecho` → `ttydemo raw` (`Ctrl-C` in mã `3`, `q` thoát) → `ttydemo cooked`.
6. **Ctrl-C tại dấu nhắc lệnh:** gõ dở `half a line` → `Ctrl-C` → kiểm tra Shell vẫn sống bằng `echo fresh-line`.
7. **Thoát Shell khi còn job dừng (`SIGHUP + SIGCONT`):** `counter` → `Ctrl-Z` → `exit` → `init` mở lại `sh` → `Ctrl-P` xác nhận `counter` không bị kẹt mồ côi.
8. **Stretch Goal:** dùng mũi tên `↑`/`←` sửa lệnh, gõ `history`; nhấn `Ctrl-T` chuyển sang `[tty1]`, chạy `counter`, nhấn `Ctrl-T` về `[tty0]` kiểm tra cách ly output và quay lại `[tty1]` kiểm tra phần output được giữ trong `obuf`. *(Thoát QEMU bằng `Ctrl-A` rồi `x`.)*
