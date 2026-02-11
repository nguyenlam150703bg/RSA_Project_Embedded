set CFLAGS "-DHLS_ENABLE_PRAGMAS=1 -DFPGA_SIM"
set hls_prj "rsa.prj"

# 1. SỬA LỖI: Bỏ "-reset" để tránh lỗi Unknown option
open_project ${hls_prj}

# Thiết lập hàm main (Top function)
set_top dut

# Thêm file mã nguồn và file testbench
add_files fpga_rsa.cc -cflags $CFLAGS
add_files -tb rsa.cc -cflags $CFLAGS

# Tạo solution
open_solution "solution1" -flow_target vivado

# 2. LƯU Ý QUAN TRỌNG: Kiểm tra mã chip (Part Number)
# Mã trong file cũ là {xc7z020clg484-1} -> Dành cho ZedBoard
# Nếu bạn dùng PYNQ-Z2, hãy đổi thành {xc7z020clg400-1}
set_part {xc7z020clg400-1}

create_clock -period 8.5

# 3. QUY TRÌNH CHẠY
# Kiểm tra code C (Chạy mô phỏng trên CPU)
csim_design

# Tổng hợp phần cứng (Synthesis)
csynth_design

# Kiểm tra code RTL (Mô phỏng phần cứng - bước này tốn thời gian, có thể comment lại nếu vội)
# cosim_design

# 4. BỔ SUNG QUAN TRỌNG: Xuất ra IP Core
# Lệnh này bắt buộc phải có để tạo được bitstream ở bước sau
export_design -format ip_catalog

exit