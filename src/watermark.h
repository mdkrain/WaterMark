#ifndef WATERMARK_H
#define WATERMARK_H

#include <opencv2/opencv.hpp>
#include <string>

/**
 * @brief 水印位置枚举
 */
enum class WatermarkPosition {
  TopLeft,
  TopRight,
  BottomLeft,
  BottomRight,
  Center
};

/**
 * @brief 水印配置选项
 */
struct WatermarkOptions {
  WatermarkPosition position = WatermarkPosition::BottomRight;
  double opacity = 0.5;        // 透明度 0.0-1.0
  int marginX = -1;            // 横向边距（像素），-1表示使用比例计算
  int marginY = -1;            // 纵向边距（像素），-1表示使用比例计算
  double marginXRatio = 0.013; // 横向边距比例，当marginX=-1时使用
  double marginYRatio = 0.01;  // 纵向边距比例，当marginY=-1时使用
  double scale = 0.0;          // 缩放比例（图片水印），0表示禁用
  double widthRatio = 0.2;     // 自适应宽度比例 (0.0-1.0)，默认20%

  // 文字水印专用
  std::string fontPath;                             // 字体路径（可选）
  double fontSize = 1.0;                            // 字体大小
  cv::Scalar fontColor = cv::Scalar(255, 255, 255); // 字体颜色 (BGR)
  int fontThickness = 2;                            // 字体粗细
  bool enableShadow = true;                         // 启用阴影效果
};

/**
 * @brief 水印处理类
 */
class Watermark {
public:
  Watermark();
  ~Watermark();

  /**
   * @brief 添加文字水印
   * @param image 源图片
   * @param text 水印文字
   * @param options 水印选项
   * @return 添加水印后的图片
   */
  cv::Mat addTextWatermark(const cv::Mat &image, const std::string &text,
                           const WatermarkOptions &options);

  /**
   * @brief 添加图片水印
   * @param image 源图片
   * @param watermarkImage 水印图片
   * @param options 水印选项
   * @return 添加水印后的图片
   */
  cv::Mat addImageWatermark(const cv::Mat &image, const cv::Mat &watermarkImage,
                            const WatermarkOptions &options);

  /**
   * @brief 加载图片
   * @param path 图片路径
   * @return 加载的图片
   */
  static cv::Mat loadImage(const std::string &path);

  /**
   * @brief 保存图片
   * @param image 图片
   * @param path 保存路径
   * @param quality JPEG质量 (0-100)
   * @return 是否成功保存
   */
  static bool saveImage(const cv::Mat &image, const std::string &path,
                        int quality = 95);

  /**
   * @brief 从字符串解析位置
   * @param posStr 位置字符串
   * @return 水印位置枚举
   */
  static WatermarkPosition parsePosition(const std::string &posStr);

private:
  /**
   * @brief 计算水印放置位置
   */
  cv::Point calculatePosition(const cv::Size &imageSize,
                              const cv::Size &watermarkSize,
                              const WatermarkOptions &options);
};

#endif // WATERMARK_H
