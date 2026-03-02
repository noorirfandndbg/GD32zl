# Build 脚本说明

## 文件列表
| 脚本 | 用途 |
|------|------|
| `build.bat` | 增量编译 / 全量重编 |
| `download.bat` | 编译 + 烧录 |
| `clean.bat` | 清理中间文件 |

## 使用方法

```bat
cd Build

# 增量编译
build.bat

# 全量重编
build.bat rebuild

# 编译并下载
download.bat

# 清理
clean.bat
```

## 前置条件
- Keil MDK 安装路径: `C:\APP\Keil_v5\UV4\UV4.exe`
- 工程文件: `Project/LowSensor.uvprojx` (Target: `LowSoner`)
- J-Link 驱动已安装 (用于 download)

## 返回值
| 代码 | 含义 |
|------|------|
| 0 | 成功 |
| 1 | 有警告 |
| 2+ | 编译/下载失败 |
