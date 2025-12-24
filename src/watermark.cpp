#include "watermark.h"
#include <algorithm>
#include <iostream>

Watermark::Watermark() = default;
Watermark::~Watermark() = default;

cv::Mat Watermark::loadImage(const std::string &path) {
  cv::Mat image = cv::imread(path, cv::IMREAD_UNCHANGED);
  if (image.empty()) {
    std::cerr << "[错误] 无法加载图片: " << path << std::endl;
  }
  return image;
}

bool Watermark::saveImage(const cv::Mat &image, const std::string &path,
                          int quality) {
  std::vector<int> params;

  // 根据文件扩展名设置压缩参数
  std::string ext = path.substr(path.find_last_of('.') + 1);
  std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

  if (ext == "jpg" || ext == "jpeg") {
    params.push_back(cv::IMWRITE_JPEG_QUALITY);
    params.push_back(quality);
  } else if (ext == "png") {
    params.push_back(cv::IMWRITE_PNG_COMPRESSION);
    params.push_back(3); // 0-9, 3是个好的平衡点
  } else if (ext == "webp") {
    params.push_back(cv::IMWRITE_WEBP_QUALITY);
    params.push_back(quality);
  }

  bool success = cv::imwrite(path, image, params);
  if (!success) {
    std::cerr << "[错误] 无法保存图片: " << path << std::endl;
  }
  return success;
}

WatermarkPosition Watermark::parsePosition(const std::string &posStr) {
  std::string pos = posStr;
  std::transform(pos.begin(), pos.end(), pos.begin(), ::tolower);

  // 替换连字符为空
  pos.erase(std::remove(pos.begin(), pos.end(), '-'), pos.end());
  pos.erase(std::remove(pos.begin(), pos.end(), '_'), pos.end());

  if (pos == "topleft" || pos == "tl")
    return WatermarkPosition::TopLeft;
  if (pos == "topright" || pos == "tr")
    return WatermarkPosition::TopRight;
  if (pos == "bottomleft" || pos == "bl")
    return WatermarkPosition::BottomLeft;
  if (pos == "bottomright" || pos == "br")
    return WatermarkPosition::BottomRight;
  if (pos == "center" || pos == "c")
    return WatermarkPosition::Center;

  // 默认右下角
  return WatermarkPosition::BottomRight;
}

cv::Point Watermark::calculatePosition(const cv::Size &imageSize,
                                       const cv::Size &watermarkSize,
                                       const WatermarkOptions &options) {
  int x = 0, y = 0;

  // 计算边距（像素优先，否则使用比例）
  int marginX = (options.marginX >= 0)
                    ? options.marginX
                    : static_cast<int>(imageSize.width * options.marginXRatio);
  int marginY = (options.marginY >= 0)
                    ? options.marginY
                    : static_cast<int>(imageSize.height * options.marginYRatio);

  switch (options.position) {
  case WatermarkPosition::TopLeft:
    x = marginX;
    y = marginY;
    break;
  case WatermarkPosition::TopRight:
    x = imageSize.width - watermarkSize.width - marginX;
    y = marginY;
    break;
  case WatermarkPosition::BottomLeft:
    x = marginX;
    y = imageSize.height - watermarkSize.height - marginY;
    break;
  case WatermarkPosition::BottomRight:
    x = imageSize.width - watermarkSize.width - marginX;
    y = imageSize.height - watermarkSize.height - marginY;
    break;
  case WatermarkPosition::Center:
    x = (imageSize.width - watermarkSize.width) / 2;
    y = (imageSize.height - watermarkSize.height) / 2;
    break;
  }

  return cv::Point(x, y);
}

cv::Mat Watermark::addTextWatermark(const cv::Mat &image,
                                    const std::string &text,
                                    const WatermarkOptions &options) {
  if (image.empty() || text.empty()) {
    return image.clone();
  }

  cv::Mat result = image.clone();

  // 确保是8位深度
  if (result.depth() != CV_8U) {
    result.convertTo(result, CV_8U, 255.0 / 65535.0);
  }

  // 如果是单通道，转换为3通道
  if (result.channels() == 1) {
    cv::cvtColor(result, result, cv::COLOR_GRAY2BGR);
  }

  // 获取文字大小
  int baseline = 0;
  int fontFace = cv::FONT_HERSHEY_SIMPLEX;
  cv::Size textSize = cv::getTextSize(text, fontFace, options.fontSize,
                                      options.fontThickness, &baseline);

  // 计算位置
  cv::Point pos = calculatePosition(result.size(), textSize, options);
  pos.y += textSize.height; // OpenCV文字是从基线开始画的

  // 创建overlay用于透明混合
  cv::Mat overlay = result.clone();

  // 准备颜色（处理4通道情况）
  cv::Scalar shadowColor = cv::Scalar(0, 0, 0);
  cv::Scalar textColor = options.fontColor;

  if (result.channels() == 4) {
    shadowColor = cv::Scalar(0, 0, 0, 255);
    // 确保字体颜色也有alpha通道
    textColor = cv::Scalar(options.fontColor[0], options.fontColor[1],
                           options.fontColor[2], 255);
  }

  // 画阴影（如果启用）
  if (options.enableShadow) {
    cv::Point shadowPos(pos.x + 2, pos.y + 2);
    cv::putText(overlay, text, shadowPos, fontFace, options.fontSize,
                shadowColor, options.fontThickness + 1, cv::LINE_AA);
  }

  // 画文字
  cv::putText(overlay, text, pos, fontFace, options.fontSize, textColor,
              options.fontThickness, cv::LINE_AA);

  // 混合透明度
  cv::addWeighted(overlay, options.opacity, result, 1.0 - options.opacity, 0,
                  result);

  std::cout << "[水印] 已添加文字水印: \"" << text << "\"" << std::endl;

  return result;
}

cv::Mat Watermark::addImageWatermark(const cv::Mat &image,
                                     const cv::Mat &watermarkImage,
                                     const WatermarkOptions &options) {
  if (image.empty() || watermarkImage.empty()) {
    return image.clone();
  }

  cv::Mat result = image.clone();

  // 确保是8位深度（处理16位PNG等）
  if (result.depth() != CV_8U) {
    result.convertTo(result, CV_8U, 255.0 / 65535.0);
  }

  // 如果是单通道，转换为3通道(BGR)
  // 如果是4通道(BGRA)，保持原样
  if (result.channels() == 1) {
    cv::cvtColor(result, result, cv::COLOR_GRAY2BGR);
  }

  // 处理水印图片
  cv::Mat watermark = watermarkImage.clone();

  // 自适应宽度比例缩放（优先于手动scale）
  if (options.widthRatio > 0.0 && options.widthRatio <= 1.0) {
    double targetWidth = result.cols * options.widthRatio;
    double autoScale = targetWidth / watermark.cols;
    cv::resize(watermark, watermark, cv::Size(), autoScale, autoScale,
               cv::INTER_AREA);
    std::cout << "[水印] 自适应缩放: "
              << static_cast<int>(options.widthRatio * 100) << "% 原图宽度"
              << std::endl;
  }
  // 手动缩放（仅当 scale > 0 时启用）
  else if (options.scale > 0.001) {
    cv::resize(watermark, watermark, cv::Size(), options.scale, options.scale,
               cv::INTER_AREA);
  }

  // 确保水印不超过原图大小
  if (watermark.cols > result.cols || watermark.rows > result.rows) {
    int effMarginX = (options.marginX >= 0)
                         ? options.marginX
                         : static_cast<int>(result.cols * options.marginXRatio);
    int effMarginY = (options.marginY >= 0)
                         ? options.marginY
                         : static_cast<int>(result.rows * options.marginYRatio);
    double scaleX =
        static_cast<double>(result.cols - 2 * effMarginX) / watermark.cols;
    double scaleY =
        static_cast<double>(result.rows - 2 * effMarginY) / watermark.rows;
    double scale = std::min(scaleX, scaleY);
    cv::resize(watermark, watermark, cv::Size(), scale, scale, cv::INTER_AREA);
  }

  // 计算位置
  cv::Point pos = calculatePosition(result.size(), watermark.size(), options);

  // 确保位置有效
  pos.x = std::max(0, std::min(pos.x, result.cols - watermark.cols));
  pos.y = std::max(0, std::min(pos.y, result.rows - watermark.rows));

  // 获取ROI区域
  cv::Rect roi(pos.x, pos.y, watermark.cols, watermark.rows);
  cv::Mat roiImage = result(roi);

  // 检查水印是否有alpha通道
  if (watermark.channels() == 4) {
    // 确保水印是8位深度
    cv::Mat watermark8;
    if (watermark.depth() != CV_8U) {
      watermark.convertTo(watermark8, CV_8UC4, 255.0 / 65535.0);
    } else {
      watermark8 = watermark;
    }

    // 分离alpha通道
    std::vector<cv::Mat> channels;
    cv::split(watermark8, channels);
    cv::Mat alpha = channels[3];

    // 准备水印RGB部分
    cv::Mat watermarkRGB;
    cv::merge(std::vector<cv::Mat>{channels[0], channels[1], channels[2]},
              watermarkRGB);

    // 混合
    // 如果原图是4通道，需要正确处理Alpha混合
    bool isDestAlpha = (roiImage.channels() == 4);

    for (int y = 0; y < watermark8.rows; y++) {
      for (int x = 0; x < watermark8.cols; x++) {
        // 水印透明度 = alpha * global_opacity
        double srcA = alpha.at<uchar>(y, x) / 255.0 * options.opacity;

        if (srcA <= 0.001)
          continue; // 完全透明跳过

        if (isDestAlpha) {
          // Source-Over Compositing
          // outA = srcA + dstA * (1 - srcA)
          // outC = (srcC * srcA + dstC * dstA * (1 - srcA)) / outA

          cv::Vec4b &dstPixel = roiImage.at<cv::Vec4b>(y, x);
          double dstA = dstPixel[3] / 255.0;

          double outA = srcA + dstA * (1.0 - srcA);
          if (outA > 0.001) {
            for (int c = 0; c < 3; c++) {
              double srcC = watermarkRGB.at<cv::Vec3b>(y, x)[c];
              double dstC = dstPixel[c];
              double outC = (srcC * srcA + dstC * dstA * (1.0 - srcA)) / outA;
              dstPixel[c] = cv::saturate_cast<uchar>(outC);
            }
            dstPixel[3] = cv::saturate_cast<uchar>(outA * 255.0);
          }
        } else {
          // 原图无Alpha (BGR)，简单混合
          cv::Vec3b &dstPixel = roiImage.at<cv::Vec3b>(y, x);
          for (int c = 0; c < 3; c++) {
            double srcC = watermarkRGB.at<cv::Vec3b>(y, x)[c];
            double dstC = dstPixel[c];
            dstPixel[c] =
                cv::saturate_cast<uchar>(dstC * (1.0 - srcA) + srcC * srcA);
          }
        }
      }
    }
  } else {
    // 水印无Alpha通道，直接混合
    // 如果原图是4通道，需要把水印也看作不透明
    cv::Mat watermarkBGR;
    if (watermark.channels() == 1) {
      cv::cvtColor(watermark, watermarkBGR, cv::COLOR_GRAY2BGR);
    } else {
      watermarkBGR = watermark;
    }

    if (roiImage.channels() == 4) {
      // 将不透明水印贴到4通道图上，Alpha设为不透明? 或者保持原Alpha?
      // 通常水印应该是不透明的，所以Blend后区域变得更不透明
      // outA = opacity + dstA * (1 - opacity)
      for (int y = 0; y < watermarkBGR.rows; y++) {
        for (int x = 0; x < watermarkBGR.cols; x++) {
          cv::Vec4b &dstPixel = roiImage.at<cv::Vec4b>(y, x);
          cv::Vec3b srcPixel = watermarkBGR.at<cv::Vec3b>(y, x);
          for (int c = 0; c < 3; c++) {
            dstPixel[c] =
                cv::saturate_cast<uchar>(dstPixel[c] * (1.0 - options.opacity) +
                                         srcPixel[c] * options.opacity);
          }
          // Alpha通道处理：混合后的透明度？
          // 如果水印是不透明的，覆盖上去后，该像素应该变得更不透明
          // outA = opacity + dstA * (1 - opacity)
          double dstA = dstPixel[3] / 255.0;
          double outA = options.opacity + dstA * (1.0 - options.opacity);
          dstPixel[3] = cv::saturate_cast<uchar>(outA * 255.0);
        }
      }
    } else {
      // Both 3 channels
      cv::addWeighted(watermarkBGR, options.opacity, roiImage,
                      1.0 - options.opacity, 0, roiImage);
    }
  }

  std::cout << "[水印] 已添加图片水印" << std::endl;

  return result;
}
