#ifndef EXIF_HANDLER_H
#define EXIF_HANDLER_H

#include <memory>
#include <string>


/**
 * @brief EXIF元数据处理类
 * 用于从图片中提取EXIF信息并应用到其他图片
 */
class ExifHandler {
public:
  ExifHandler();
  ~ExifHandler();

  /**
   * @brief 从源图片提取EXIF数据
   * @param imagePath 源图片路径
   * @return 是否成功提取
   */
  bool extractExif(const std::string &imagePath);

  /**
   * @brief 将提取的EXIF数据应用到目标图片
   * @param imagePath 目标图片路径
   * @return 是否成功应用
   */
  bool applyExif(const std::string &imagePath);

  /**
   * @brief 检查是否已加载EXIF数据
   * @return 是否已加载
   */
  bool hasExifData() const;

  /**
   * @brief 获取最后一次错误信息
   * @return 错误信息字符串
   */
  std::string getLastError() const;

private:
  class Impl;
  std::unique_ptr<Impl> m_impl;
};

#endif // EXIF_HANDLER_H
