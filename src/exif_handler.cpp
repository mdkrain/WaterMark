#include "exif_handler.h"
#include <exiv2/exiv2.hpp>
#include <iostream>

class ExifHandler::Impl {
public:
  Exiv2::ExifData exifData;
  Exiv2::IptcData iptcData;
  Exiv2::XmpData xmpData;
  std::string lastError;
  bool dataLoaded = false;
};

ExifHandler::ExifHandler() : m_impl(std::make_unique<Impl>()) {}

ExifHandler::~ExifHandler() = default;

bool ExifHandler::extractExif(const std::string &imagePath) {
  try {
    // 初始化Exiv2（如果需要）
    Exiv2::XmpParser::initialize();

    // 打开源图片
    auto image = Exiv2::ImageFactory::open(imagePath);
    if (!image) {
      m_impl->lastError = "无法打开图片: " + imagePath;
      return false;
    }

    // 读取元数据
    image->readMetadata();

    // 复制所有元数据
    m_impl->exifData = image->exifData();
    m_impl->iptcData = image->iptcData();
    m_impl->xmpData = image->xmpData();
    m_impl->dataLoaded = true;

    std::cout << "[EXIF] 成功提取元数据，EXIF条目: " << m_impl->exifData.count()
              << ", IPTC条目: " << m_impl->iptcData.count()
              << ", XMP条目: " << m_impl->xmpData.count() << std::endl;

    return true;
  } catch (const Exiv2::Error &e) {
    m_impl->lastError = std::string("Exiv2错误: ") + e.what();
    return false;
  } catch (const std::exception &e) {
    m_impl->lastError = std::string("标准错误: ") + e.what();
    return false;
  }
}

bool ExifHandler::applyExif(const std::string &imagePath) {
  if (!m_impl->dataLoaded) {
    m_impl->lastError = "没有可用的EXIF数据";
    return false;
  }

  try {
    // 打开目标图片
    auto image = Exiv2::ImageFactory::open(imagePath);
    if (!image) {
      m_impl->lastError = "无法打开目标图片: " + imagePath;
      return false;
    }

    // 读取现有元数据（如果有）
    image->readMetadata();

    // 应用保存的元数据
    image->setExifData(m_impl->exifData);
    image->setIptcData(m_impl->iptcData);
    image->setXmpData(m_impl->xmpData);

    // 写入元数据
    image->writeMetadata();

    std::cout << "[EXIF] 成功将元数据写入: " << imagePath << std::endl;

    return true;
  } catch (const Exiv2::Error &e) {
    m_impl->lastError = std::string("Exiv2错误: ") + e.what();
    return false;
  } catch (const std::exception &e) {
    m_impl->lastError = std::string("标准错误: ") + e.what();
    return false;
  }
}

bool ExifHandler::hasExifData() const { return m_impl->dataLoaded; }

std::string ExifHandler::getLastError() const { return m_impl->lastError; }
