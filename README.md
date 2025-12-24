# 图片水印工具 (WaterMark)

一个强大的C++命令行图片水印工具，支持批量处理，能够保留**原始EXIF/IPTC/XMP元数据**，并提供丰富的自定义选项。

![App Icon](icon.png)

## ✨主要功能

- **批量处理** - 支持文件夹批量水印，自动跳过已处理文件
- **智能定位** - 支持像素距 (`20`) 或百分比边距 (`1.3%`)
- **自动适配** - 图片水印支持按原图宽度比例自动缩放 (`--width-ratio`)
- **透明度完美支持** - 完美保留原图Alpha通道，支持在透明图片上叠加水印
- **便捷调用** - 支持“右键菜单”和“打开方式”快速处理
- **EXIF保留** - 处理后完整保留拍摄参数、GPS等元数据
- **智能默认** - 自动检测目录下 `mark.png`，自动生成输出文件名

## 🛠️ 安装与编译

### 1. 安装依赖 (vcpkg)
```bash
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
vcpkg install opencv4 exiv2
```

### 2. 编译项目
```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg路径]/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

## 🚀 系统集成 (Windows)

运行项目根目录下的脚本即可集成到 Windows 右键菜单：
- **安装**：以管理员身份运行 `register_context_menu.bat`
- **卸载**：以管理员身份运行 `unregister_context_menu.bat`

集成后，您可以：
- 右键单张图片 -> **添加水印**
- 右键文件夹 -> **批量添加水印**

## 📖 使用方法

### 基础用法

可以省略 `-i` 和 `-o`，直接拖入图片：
```bash
# 单张图片 (自动生成 marked 版本)
watermark photo.jpg

# 批量处理整个文件夹
watermark C:\Photos\
```

### 常用选项

```bash
# 指定文字水印
watermark photo.jpg -t "© 2024 My Studio"

# 指定图片水印 (支持透明PNG)
watermark photo.jpg -w logo.png

# 调整位置 (右下角，距离边缘 2% 宽度)
watermark photo.jpg -w logo.png --position bottom-right --margin-x 2% --margin-y 2%

# 调整透明度和大小
watermark photo.jpg -w logo.png --opacity 0.8 --width-ratio 0.15
```

### 批量处理高级用法

```bash
# 输出到指定文件夹，自定义文件名
# {name}=原文件名, {ext}=扩展名, {dir}=父目录名
watermark C:\Photos\ -o C:\Output\ --output-pattern "{name}_marked{ext}"
```

## ⚙️ 参数列表

| 简写 | 全称 | 说明 | 默认值 |
|------|------|------|--------|
| `-i` | `--input` | 输入文件或目录 (也可作为第一个位置参数) | (必需) |
| `-o` | `--output` | 输出文件或目录 | 自动生成 |
| `-t` | `--text` | 文字水印内容 | - |
| `-w` | `--watermark`| 图片水印路径 (默认检测 mark.png) | - |
| `-p` | `--position` | 位置: top-left, top-right, bottom-left, bottom-right, center | bottom-right |
| | `--output-pattern` | 批量输出文件名模板 (支持 `{name}`, `{ext}`, `{dir}`) | `{name}.marked{ext}` |
| | `--opacity` | 透明度 (0.0-1.0) | 0.5 |
| | `--margin-x` | 横向边距 (像素 20 或 百分比 1.3%) | 1.3% |
| | `--margin-y` | 纵向边距 (像素 20 或 百分比 1.0%) | 1.0% |
| | `--width-ratio`| 图片水印宽度占原图宽度的比例 | 0.2 (20%) |
| | `--scale` | 图片水印手动缩放 (0禁用，优先使用 width-ratio) | 0.0 |
| | `--font-size` | 文字大小 | 1.0 |
| | `--font-color` | 文字颜色 (R,G,B) | 255,255,255 |
| | `--no-shadow` | 禁用文字阴影 | - |
| | `--quality` | JPEG保存质量 (0-100) | 95 |

## 📦 项目结构

```
.
├── src/                # 源代码
│   ├── main.cpp        # CLI入口与逻辑
│   ├── watermark.cpp   # 水印核心算法
│   └── exif_handler.cpp# EXIF处理
├── icon.png            # 应用程序图标
├── register_context_menu.bat # Windows注册脚本
└── CMakeLists.txt      # 构建配置
```

## License

MIT License
