#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <opencv2/opencv.hpp>
#include <QImage>
#include <QPixmap>
#include <QString>

// Lớp tĩnh chứa các hàm xử lý ảnh bằng OpenCV
class ImageProcessor {
public:
    ImageProcessor();

    // Tải ảnh từ đường dẫn, hỗ trợ ký tự Unicode trong đường dẫn
    static cv::Mat loadImageFromPath(const QString &imagePath);

    // Các hàm chuyển đổi giữa định dạng cv::Mat và QImage/QPixmap
    static QImage cvMatToQImage(const cv::Mat &inMat);
    static QPixmap cvMatToQPixmap(const cv::Mat &inMat);
    static cv::Mat qImageToCvMat(const QImage &inImage);

    // Hàm cắt ảnh
    static cv::Mat crop(const cv::Mat &source, const cv::Rect &roi);
};

#endif // IMAGEPROCESSOR_H
