cmake_minimum_required(VERSION 3.16)
project(SimpleCropApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tự động xử lý moc, uic, rcc của Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Tìm kiếm gói Qt6
# Hướng dẫn:
# 1. Cài đặt Qt6 (ví dụ: vào C:\Qt)
# 2. Thiết lập biến môi trường hệ thống:
#    - Tên biến: QT_DIR
#    - Giá trị: C:\Qt\6.x.x\msvcxxxx_64 (thay bằng phiên bản Qt của bạn)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Concurrent)

# --- TÌM KIẾM GÓI OPENCV ---
# Hướng dẫn:
# 1. Tải và giải nén OpenCV (ví dụ: vào C:\opencv)
# 2. Bỏ dấu '#' ở dòng dưới và điền đúng đường dẫn đến thư mục build của OpenCV.
# Ví dụ: set(OpenCV_DIR "C:/opencv/build")

set(OpenCV_DIR "C:/opencv/build")

# Nếu không muốn sửa file này, bạn có thể thiết lập biến môi trường hệ thống:
# - Tên biến: OpenCV_DIR
# - Giá trị: C:\opencv\build (đường dẫn đến thư mục build của OpenCV)

find_package(OpenCV REQUIRED)
# -----------------------------

# Thêm các file mã nguồn để tạo file thực thi
add_executable(SimpleCropApp
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ImageProcessor.h
    src/ImageProcessor.cpp
    src/PhotoEditorView.h
    src/PhotoEditorView.cpp
    src/IconFactory.h
)

# Liên kết với các thư viện cần thiết
target_link_libraries(SimpleCropApp PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Concurrent
    ${OpenCV_LIBS}
)

# Cấu hình cho Windows để không hiện cửa sổ console
if(WIN32)
    set_target_properties(SimpleCropApp PROPERTIES WIN32_EXECUTABLE ON)
endif()
