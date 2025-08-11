#include "ImageProcessor.h"
#include <QFile>
#include <QByteArray>
#include <vector>

ImageProcessor::ImageProcessor() {}

// Tải ảnh từ đường dẫn bằng cách đọc file vào QByteArray trước
// để xử lý các đường dẫn có ký tự đặc biệt hoặc Unicode một cách an toàn.
cv::Mat ImageProcessor::loadImageFromPath(const QString &imagePath) {
    QFile file(imagePath);
    if (!file.open(QIODevice::ReadOnly)) {
        // Trả về ma trận rỗng nếu không mở được file
        return cv::Mat();
    }
    QByteArray byteArray = file.readAll();
    file.close();
    
    // Chuyển QByteArray sang vector<char> để cv::imdecode có thể đọc
    std::vector<char> data(byteArray.data(), byteArray.data() + byteArray.size());
    cv::Mat img = cv::imdecode(cv::Mat(data), cv::IMREAD_UNCHANGED); // Đọc cả kênh alpha (trong suốt)

    // Nếu ảnh là 3 kênh (BGR), chuyển sang 4 kênh (BGRA) để xử lý đồng nhất
    if (img.channels() == 3) {
        cv::cvtColor(img, img, cv::COLOR_BGR2BGRA);
    }
    return img;
}

// Chuyển đổi cv::Mat sang QImage
QImage ImageProcessor::cvMatToQImage(const cv::Mat &inMat) {
    switch (inMat.type()) {
        // 4 kênh (BGRA) -> QImage::Format_ARGB32
        case CV_8UC4: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_ARGB32);
            return image.copy(); // Trả về bản sao để đảm bảo an toàn dữ liệu
        }
        // 3 kênh (BGR) -> QImage::Format_RGB888 và tráo đổi kênh R và B
        case CV_8UC3: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_RGB888);
            return image.rgbSwapped();
        }
        // 1 kênh (ảnh xám) -> QImage::Format_Grayscale8
        case CV_8UC1: {
            QImage image(inMat.data, inMat.cols, inMat.rows, static_cast<int>(inMat.step), QImage::Format_Grayscale8);
            return image.copy();
        }
        // Các định dạng khác không được hỗ trợ
        default: break;
    }
    return QImage();
}

// Chuyển đổi cv::Mat sang QPixmap (thông qua QImage)
QPixmap ImageProcessor::cvMatToQPixmap(const cv::Mat &inMat) {
    return QPixmap::fromImage(cvMatToQImage(inMat));
}

// Chuyển đổi QImage sang cv::Mat
cv::Mat ImageProcessor::qImageToCvMat(const QImage &inImage) {
    cv::Mat mat;
    QImage::Format format = inImage.format();
    
    // Xử lý các định dạng phổ biến của QImage
    if (format == QImage::Format_ARGB32 || format == QImage::Format_ARGB32_Premultiplied) {
        mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC4, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine()).clone();
    } else if (format == QImage::Format_RGB888) {
        mat = cv::Mat(inImage.height(), inImage.width(), CV_8UC3, const_cast<uchar*>(inImage.bits()), inImage.bytesPerLine());
        cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR); // Chuyển từ RGB sang BGR
        mat = mat.clone();
    } else {
        // Nếu là định dạng khác, chuyển tạm sang ARGB32 để xử lý
        QImage temp = inImage.convertToFormat(QImage::Format_ARGB32);
        mat = cv::Mat(temp.height(), temp.width(), CV_8UC4, const_cast<uchar*>(temp.bits()), temp.bytesPerLine()).clone();
    }
    return mat;
}

// Cắt ảnh dựa trên một hình chữ nhật (ROI - Region of Interest)
cv::Mat ImageProcessor::crop(const cv::Mat &source, const cv::Rect &roi) {
    // Đảm bảo vùng cắt (roi) nằm hoàn toàn trong ảnh gốc
    cv::Rect valid_roi = roi & cv::Rect(0, 0, source.cols, source.rows);
    if (valid_roi.width > 0 && valid_roi.height > 0) {
        // Trả về một ma trận mới là vùng đã cắt
        return source(valid_roi);
    }
    // Trả về ma trận rỗng nếu vùng cắt không hợp lệ
    return cv::Mat();
}
