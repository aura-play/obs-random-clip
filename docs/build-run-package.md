# 编译、运行与打包插件

本文说明如何在本地编译、运行和打包 Aura Clip Trigger OBS 插件。

当前插件目标：

```text
macOS 12.0+
Windows 10 / 11 x64
OBS Studio 31+
```

Linux 构建模板仍保留在仓库中，但 Linux 不属于第一版产品验收范围。

---

## 1. 项目构建方式

本项目基于 OBS plugin template，核心入口是：

```text
CMakePresets.json
CMakeLists.txt
buildspec.json
```

`buildspec.json` 定义插件名、版本、OBS/Qt 依赖版本：

```text
name: aura-clip-trigger
displayName: Aura Clip Trigger
obs-studio: 31.1.1
qt6: 2025-07-11
```

`CMakePresets.json` 中已经打开：

```text
ENABLE_FRONTEND_API=true
ENABLE_QT=true
```

因此构建时会链接：

```text
libobs
obs-frontend-api
Qt6 Widgets
```

插件加载后会出现在：

```text
OBS -> Tools -> Aura Clip Trigger
```

---

## 2. macOS

### 2.1 安装依赖

推荐使用 Homebrew 安装本地工具：

```bash
brew install cmake jq
xcode-select --install
```

确认版本：

```bash
cmake --version
xcodebuild -version
```

要求：

```text
CMake 3.28+
Xcode 16+
OBS Studio 31+
```

如果 `cmake` 不存在，先安装 CMake。此前本机检查结果就是 shell 中没有 `cmake`，所以无法直接完成完整构建。

### 2.2 编译

在仓库根目录运行：

```bash
cd /Users/ronktsang/projects/aura-play/aura-obs-random-clip

cmake -S . --preset macos
cmake --build --preset macos
```

构建产物会进入：

```text
build_macos/rundir/RelWithDebInfo/aura-clip-trigger.plugin
```

这个 `.plugin` bundle 是 OBS 可以加载的 macOS 插件包。

### 2.3 本地运行

运行本地脚本：

```bash
scripts/run-macos-local
```

它会执行：

```text
检查 build_macos/RelWithDebInfo/aura-clip-trigger.plugin 是否存在
复制插件到 ~/Library/Application Support/obs-studio/plugins
退出并重新启动 OBS
```

如果希望一个命令完成编译、安装并启动 OBS：

```bash
scripts/run-macos-local --build
```

验证：

```text
OBS -> Tools -> Aura Clip Trigger
```

打开面板后：

1. 选择一个包含 `.mp4`、`.mov`、`.webm` 或 `.mkv` 的文件夹。
2. 保持 `Scene placement = Always on top`。
3. 点击 `Test random clip`。
4. 当前 live scene 中应自动出现或复用 `Aura Random Clip` Media Source。
5. 视频播放结束后，默认会隐藏 Aura source。

### 2.4 本地打包

生成安装输出：

```bash
cmake --install build_macos \
  --config RelWithDebInfo \
  --prefix "$PWD/release/RelWithDebInfo"
```

安装后的主要产物：

```text
release/RelWithDebInfo/aura-clip-trigger.plugin
release/RelWithDebInfo/aura-clip-trigger.pkg
```

其中：

- `.plugin`：可手动复制到 OBS 用户插件目录，适合开发调试。
- `.pkg`：macOS 安装包，适合给测试用户安装。

公开测试前需要 codesign；面向普通用户分发前需要 notarization。未签名 `.pkg` 可能被 Gatekeeper 拦截。

---

## 3. Windows

### 3.1 安装依赖

需要：

```text
Windows 10 / 11 x64
Visual Studio 2022
CMake 3.28+
PowerShell 7+
OBS Studio 31+
```

Visual Studio 需要安装 C++ desktop workload。

### 3.2 编译

在仓库根目录运行：

```powershell
cd C:\path\to\aura-obs-random-clip

cmake -S . --preset windows-x64
cmake --build --preset windows-x64
```

构建产物会进入：

```text
build_x64\rundir\RelWithDebInfo\aura-clip-trigger.dll
build_x64\rundir\RelWithDebInfo\aura-clip-trigger
```

Windows OBS 插件最终需要形成标准目录结构：

```text
aura-clip-trigger\
  bin\
    64bit\
      aura-clip-trigger.dll
  data\
    locale\
      en-US.ini
```

### 3.3 本地运行

先执行 install，把目录整理成 OBS 插件结构：

```powershell
cmake --install build_x64 `
  --config RelWithDebInfo `
  --prefix "$PWD\release\RelWithDebInfo"
```

然后复制到 OBS 用户插件目录：

```powershell
$obsPlugins = "$env:APPDATA\obs-studio\plugins"

New-Item -ItemType Directory -Force $obsPlugins

Remove-Item -Recurse -Force "$obsPlugins\aura-clip-trigger" -ErrorAction SilentlyContinue

Copy-Item -Recurse ".\release\RelWithDebInfo\aura-clip-trigger" $obsPlugins
```

重启 OBS 后验证：

```text
OBS -> Tools -> Aura Clip Trigger
```

### 3.4 本地打包

先 install：

```powershell
cmake --install build_x64 `
  --config RelWithDebInfo `
  --prefix "$PWD\release\RelWithDebInfo"
```

再压缩安装目录：

```powershell
Compress-Archive `
  -Path ".\release\RelWithDebInfo\aura-clip-trigger" `
  -DestinationPath ".\release\aura-clip-trigger-1.0.0-windows-x64.zip" `
  -Force
```

这个 zip 可以给测试用户手动解压到：

```text
%APPDATA%\obs-studio\plugins
```

---

## 4. GitHub Actions 打包

仓库保留 OBS plugin template 的 CI workflow：

```text
.github/workflows/build-project.yaml
.github/actions/build-plugin/action.yaml
.github/actions/package-plugin/action.yaml
.github/scripts/build-macos
.github/scripts/package-macos
.github/scripts/Build-Windows.ps1
.github/scripts/Package-Windows.ps1
```

这些脚本主要给 GitHub Actions 使用。它们会检查 `CI` 环境变量，本地直接运行通常会失败。

CI 构建流程大致是：

```text
checkout
读取 buildspec.json
下载 OBS / Qt 依赖
cmake configure
cmake build
cmake install
package artifact
upload artifact
```

发布 tag 时，workflow 会尝试生成平台安装产物。macOS 的正式分发还需要配置 signing 和 notarization secrets。

---

## 5. 运行时验证清单

每次本地编译安装后，至少检查：

```text
OBS 能正常启动
OBS 日志没有 aura-clip-trigger 加载错误
Tools 菜单中出现 Aura Clip Trigger
Dialog 可以打开和关闭
选择视频文件夹后能显示 supported video count
点击 Test random clip 后当前 live scene 创建 Aura Random Clip
视频能播放
播放结束后 source 自动隐藏
```

如果菜单没有出现，优先检查：

```text
插件是否复制到正确目录
OBS 是否完全重启
平台架构是否匹配
OBS 日志中的 aura-clip-trigger 错误
Qt / OBS 依赖是否与当前 OBS 版本兼容
```

查看 macOS 最新 OBS 日志：

```bash
latest_log="$(ls -t "$HOME/Library/Application Support/obs-studio/logs"/*.txt | head -1)"
echo "$latest_log"
grep -n "aura-clip-trigger\\|Aura Clip Trigger\\|not loaded\\|Symbol not found" "$latest_log"
```

---

## 6. 常见问题

### cmake: command not found

安装 CMake：

```bash
brew install cmake
```

Windows 上请安装 CMake 并确保 `cmake.exe` 在 PATH 中。

### configure 阶段找不到 Qt 或 OBS

确认网络可以访问 GitHub release 和 OBS 依赖下载地址。依赖版本与 hash 来自 `buildspec.json`。

### OBS 没有加载插件

检查目录：

macOS：

```text
~/Library/Application Support/obs-studio/plugins/aura-clip-trigger.plugin
```

Windows：

```text
%APPDATA%\obs-studio\plugins\aura-clip-trigger\bin\64bit\aura-clip-trigger.dll
```

然后重启 OBS，并查看 OBS 日志。

### macOS 提示无法打开安装包

未签名或未 notarize 的 `.pkg` 可能被 Gatekeeper 阻止。开发阶段可以用 `.plugin` 手动复制测试；对外测试需要 codesign；普通用户分发需要 notarization。
