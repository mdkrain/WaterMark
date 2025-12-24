#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "exif_handler.h"
#include "watermark.h"

namespace fs = std::filesystem;

/**
 * @brief 显示帮助信息
 */
void showHelp(const char *programName) {
  std::cout
      << R"(
图片水印工具 - 添加水印并保留EXIF信息

用法:
  )" << programName
      << R"( <输入图片> -o <输出图片> [选项]
  )" << programName
      << R"( -i <输入图片> -o <输出图片> [选项]

选项:
  <输入图片>            输入图片路径（第一个参数，或用-i指定）
  -o, --output <路径>    输出图片路径（默认: 输入文件名.marked.扩展名）
  -t, --text <文字>        添加文字水印
  -w, --watermark <路径>   添加图片水印
  -p, --position <位置>    水印位置（默认: bottom-right）
                           可选: top-left, top-right, bottom-left, bottom-right, center
  --opacity <值>           透明度 0.0-1.0（默认: 0.5）
  --margin-x <值>          横向边距，像素或百分比（默认: 1.3%）
  --margin-y <值>          纵向边距，像素或百分比（默认: 1%）
                           例: 20 表示20像素，1.3% 表示图片宽/高的1.3%
  --output-pattern <模板>  批量输出文件名模板（默认: {name}.marked{ext}）
                           支持: {name}文件名, {ext}扩展名, {dir}目录
  --scale <比例>           图片水印缩放比例（默认禁用，使用width-ratio）
  --width-ratio <比例>     图片水印宽度占原图比例（默认: 0.2,20%）
  --font-size <大小>       文字大小（默认: 1.0）
  --font-color <R,G,B>     文字颜色（默认: 255,255,255）
  --no-shadow              禁用文字阴影
  --quality <值>           JPEG输出质量 0-100（默认: 95）
  -h, --help               显示帮助信息

示例:
  # 添加文字水印
  )" << programName
      << R"( photo.jpg -o output.jpg -t "© 2024" -p bottom-right

  # 添加图片水印
  )" << programName
      << R"( photo.jpg -o output.jpg -w logo.png --opacity 0.7

  # 自定义样式
  )" << programName
      << R"( -i photo.jpg -o output.jpg -t "My Watermark" --font-size 2.0 --font-color 255,200,0
)";
}

/**
 * @brief 解析RGB颜色字符串
 */
cv::Scalar parseColor(const std::string &colorStr) {
  int r = 255, g = 255, b = 255;
  if (sscanf(colorStr.c_str(), "%d,%d,%d", &r, &g, &b) == 3) {
    return cv::Scalar(b, g, r); // OpenCV使用BGR格式
  }
  return cv::Scalar(255, 255, 255);
}

/**
 * @brief 命令行参数解析
 */
struct Arguments {
  std::string inputPath;
  std::string outputPath;
  std::string textWatermark;
  std::string imageWatermarkPath;
  std::string position = "bottom-right";
  double opacity = 0.5;
  // 边距：像素模式用 >= 0 的值，比例模式用 -1
  int marginX = -1;            // -1表示使用比例
  int marginY = -1;            // -1表示使用比例
  double marginXRatio = 0.013; // 默认1.3%
  double marginYRatio = 0.01;  // 默认1%
  double scale = 0.0;          // 默认禁用
  double widthRatio = 0.2;     // 默认20%
  double fontSize = 1.0;
  cv::Scalar fontColor = cv::Scalar(255, 255, 255);
  bool enableShadow = true;
  int quality = 95;
  std::string outputPattern = "{name}.marked{ext}"; // 批量输出模板
  bool valid = true;
  std::string errorMessage;
};

Arguments parseArguments(int argc, char *argv[]) {
  Arguments args;

  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];

    if (arg == "-h" || arg == "--help") {
      showHelp(argv[0]);
      args.valid = false;
      return args;
    } else if ((arg == "-i" || arg == "--input") && i + 1 < argc) {
      args.inputPath = argv[++i];
    } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
      args.outputPath = argv[++i];
    } else if ((arg == "-t" || arg == "--text") && i + 1 < argc) {
      args.textWatermark = argv[++i];
    } else if ((arg == "-w" || arg == "--watermark") && i + 1 < argc) {
      args.imageWatermarkPath = argv[++i];
    } else if ((arg == "-p" || arg == "--position") && i + 1 < argc) {
      args.position = argv[++i];
    } else if (arg == "--opacity" && i + 1 < argc) {
      args.opacity = std::stod(argv[++i]);
      args.opacity = std::clamp(args.opacity, 0.0, 1.0);
    } else if (arg == "--margin-x" && i + 1 < argc) {
      std::string val = argv[++i];
      if (val.back() == '%') {
        // 百分比模式
        args.marginXRatio = std::stod(val.substr(0, val.size() - 1)) / 100.0;
        args.marginXRatio = std::clamp(args.marginXRatio, 0.0, 1.0);
        args.marginX = -1; // 使用比例
      } else {
        // 像素模式
        args.marginX = std::stoi(val);
        args.marginXRatio = 0.0;
      }
    } else if (arg == "--margin-y" && i + 1 < argc) {
      std::string val = argv[++i];
      if (val.back() == '%') {
        // 百分比模式
        args.marginYRatio = std::stod(val.substr(0, val.size() - 1)) / 100.0;
        args.marginYRatio = std::clamp(args.marginYRatio, 0.0, 1.0);
        args.marginY = -1; // 使用比例
      } else {
        // 像素模式
        args.marginY = std::stoi(val);
        args.marginYRatio = 0.0;
      }
    } else if (arg == "--scale" && i + 1 < argc) {
      args.scale = std::stod(argv[++i]);
    } else if (arg == "--width-ratio" && i + 1 < argc) {
      args.widthRatio = std::stod(argv[++i]);
      args.widthRatio = std::clamp(args.widthRatio, 0.0, 1.0);
    } else if (arg == "--font-size" && i + 1 < argc) {
      args.fontSize = std::stod(argv[++i]);
    } else if (arg == "--font-color" && i + 1 < argc) {
      args.fontColor = parseColor(argv[++i]);
    } else if (arg == "--no-shadow") {
      args.enableShadow = false;
    } else if (arg == "--quality" && i + 1 < argc) {
      args.quality = std::stoi(argv[++i]);
      args.quality = std::clamp(args.quality, 0, 100);
    } else if (arg == "--output-pattern" && i + 1 < argc) {
      args.outputPattern = argv[++i];
    } else if (arg[0] != '-' && args.inputPath.empty()) {
      // 位置参数：第一个非选项参数作为输入文件
      args.inputPath = arg;
    } else {
      args.errorMessage = "未知参数: " + arg;
      args.valid = false;
      return args;
    }
  }

  // 验证必需参数
  if (args.inputPath.empty()) {
    args.errorMessage = "缺少输入文件路径";
    args.valid = false;
  } else {
    // 生成默认输出路径：xxx.png -> xxx.marked.png
    if (args.outputPath.empty()) {
      fs::path inputPath(args.inputPath);
      fs::path stem = inputPath.stem();
      fs::path ext = inputPath.extension();
      fs::path parent = inputPath.parent_path();
      args.outputPath =
          (parent / (stem.string() + ".marked" + ext.string())).string();
    }

    // 自动检测程序同目录下的mark.png作为默认水印
    if (args.textWatermark.empty() && args.imageWatermarkPath.empty()) {
      fs::path exePath(argv[0]);
      fs::path defaultWatermark = exePath.parent_path() / "mark.png";
      if (fs::exists(defaultWatermark)) {
        args.imageWatermarkPath = defaultWatermark.string();
        std::cout << "[信息] 自动使用水印: " << defaultWatermark << std::endl;
      }
    }

    if (args.textWatermark.empty() && args.imageWatermarkPath.empty()) {
      args.errorMessage = "需要指定文字水印 (-t) 或图片水印 (-w)";
      args.valid = false;
    } else if (!fs::exists(args.inputPath)) {
      args.errorMessage = "输入文件不存在: " + args.inputPath;
      args.valid = false;
    } else if (!args.imageWatermarkPath.empty() &&
               !fs::exists(args.imageWatermarkPath)) {
      args.errorMessage = "水印图片不存在: " + args.imageWatermarkPath;
      args.valid = false;
    }
  }

  return args;
}

// 支持的图片扩展名
bool isImageFile(const fs::path &path) {
  std::string ext = path.extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
  // 跳过已经水印过的文件
  std::string stem = path.stem().string();
  if (stem.size() > 7 && stem.substr(stem.size() - 7) == ".marked") {
    return false;
  }
  return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".webp" ||
         ext == ".bmp" || ext == ".tiff" || ext == ".tif";
}

// 生成输出路径（支持模板）
std::string generateOutputPath(const std::string &inputPath,
                               const std::string &outputDir,
                               const std::string &pattern) {
  fs::path input(inputPath);
  std::string name = input.stem().string();
  std::string ext = input.extension().string();
  fs::path parent =
      outputDir.empty() ? input.parent_path() : fs::path(outputDir);

  // 替换模板占位符
  std::string filename = pattern;
  size_t pos;
  while ((pos = filename.find("{name}")) != std::string::npos) {
    filename.replace(pos, 6, name);
  }
  while ((pos = filename.find("{ext}")) != std::string::npos) {
    filename.replace(pos, 5, ext);
  }
  while ((pos = filename.find("{dir}")) != std::string::npos) {
    filename.replace(pos, 5, input.parent_path().filename().string());
  }

  return (parent / filename).string();
}

// 处理单张图片
bool processImage(const std::string &inputPath, const std::string &outputPath,
                  const Arguments &args, const cv::Mat &watermarkImg) {
  std::cout << "\n[处理] " << inputPath << std::endl;

  // 提取EXIF数据
  ExifHandler exifHandler;
  bool hasExif = exifHandler.extractExif(inputPath);

  // 加载图片
  cv::Mat image = Watermark::loadImage(inputPath);
  if (image.empty()) {
    std::cerr << "[错误] 无法加载图片: " << inputPath << std::endl;
    return false;
  }

  // 配置水印选项
  Watermark watermark;
  WatermarkOptions options;
  options.position = Watermark::parsePosition(args.position);
  options.opacity = args.opacity;
  options.marginX = args.marginX;
  options.marginY = args.marginY;
  options.marginXRatio = args.marginXRatio;
  options.marginYRatio = args.marginYRatio;
  options.scale = args.scale;
  options.widthRatio = args.widthRatio;
  options.fontSize = args.fontSize;
  options.fontColor = args.fontColor;
  options.enableShadow = args.enableShadow;

  // 添加水印
  cv::Mat result;
  if (!args.textWatermark.empty()) {
    result = watermark.addTextWatermark(image, args.textWatermark, options);
  } else {
    result = watermark.addImageWatermark(image, watermarkImg, options);
  }

  // 确保输出目录存在
  fs::path outputDir = fs::path(outputPath).parent_path();
  if (!outputDir.empty() && !fs::exists(outputDir)) {
    fs::create_directories(outputDir);
  }

  // 保存图片
  if (!Watermark::saveImage(result, outputPath, args.quality)) {
    std::cerr << "[错误] 保存图片失败: " << outputPath << std::endl;
    return false;
  }

  // 恢复EXIF数据
  if (hasExif) {
    exifHandler.applyExif(outputPath);
  }

  std::cout << "[完成] -> " << outputPath << std::endl;
  return true;
}

int main(int argc, char *argv[]) {
// 设置控制台编码（Windows）
#ifdef _WIN32
  system("chcp 65001 > nul");
#endif

  if (argc < 2) {
    showHelp(argv[0]);
    return 1;
  }

  // 解析参数
  Arguments args = parseArguments(argc, argv);
  if (!args.valid) {
    if (!args.errorMessage.empty()) {
      std::cerr << "[错误] " << args.errorMessage << std::endl;
      std::cerr << "使用 -h 或 --help 查看帮助信息" << std::endl;
      return 1;
    }
    return 0; // 显示帮助后正常退出
  }

  std::cout << "========================================" << std::endl;
  std::cout << "       图片水印工具 v1.0.0" << std::endl;
  std::cout << "========================================" << std::endl;

  // 预加载水印图片（如果使用图片水印）
  cv::Mat watermarkImg;
  if (!args.imageWatermarkPath.empty()) {
    watermarkImg = Watermark::loadImage(args.imageWatermarkPath);
    if (watermarkImg.empty()) {
      std::cerr << "[错误] 无法加载水印图片: " << args.imageWatermarkPath
                << std::endl;
      return 1;
    }
  }

  // 检查输入是文件还是目录
  if (fs::is_directory(args.inputPath)) {
    // 批量处理目录中的图片
    std::cout << "\n[批量模式] 处理目录: " << args.inputPath << std::endl;

    std::vector<fs::path> imageFiles;
    for (const auto &entry : fs::directory_iterator(args.inputPath)) {
      if (entry.is_regular_file() && isImageFile(entry.path())) {
        imageFiles.push_back(entry.path());
      }
    }

    if (imageFiles.empty()) {
      std::cerr << "[错误] 目录中没有找到图片文件" << std::endl;
      return 1;
    }

    std::cout << "[信息] 找到 " << imageFiles.size() << " 个图片文件"
              << std::endl;

    // 确定输出目录（-o 参数作为输出目录）
    std::string outputDir = args.outputPath;
    if (!outputDir.empty()) {
      // 如果指定了输出路径，确保目录存在
      if (!fs::exists(outputDir)) {
        fs::create_directories(outputDir);
      }
      if (!fs::is_directory(outputDir)) {
        std::cerr << "[警告] -o 不是有效目录: " << outputDir << "，使用原目录"
                  << std::endl;
        outputDir = "";
      }
    }

    int success = 0, failed = 0;
    for (const auto &imagePath : imageFiles) {
      std::string outPath =
          generateOutputPath(imagePath.string(), outputDir, args.outputPattern);
      if (processImage(imagePath.string(), outPath, args, watermarkImg)) {
        success++;
      } else {
        failed++;
      }
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "  批量处理完成: 成功 " << success << ", 失败 " << failed
              << std::endl;
    std::cout << "========================================" << std::endl;

  } else {
    // 单文件处理
    if (!processImage(args.inputPath, args.outputPath, args, watermarkImg)) {
      return 1;
    }

    std::cout << "\n========================================" << std::endl;
    std::cout << "           处理完成!" << std::endl;
    std::cout << "========================================" << std::endl;
  }

  return 0;
}
