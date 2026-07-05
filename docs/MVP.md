# Aura Clip Trigger for OBS  
## 第一版产品与交互方案

## 1. 产品定位

Aura Clip Trigger 是一个面向 OBS 主播的轻量插件。

它解决一个非常具体的问题：

> 主播把多个本地视频放进一个素材池，绑定一个快捷键；每次触发时，OBS 自动随机播放其中一个视频，播放结束后自动恢复直播画面。

第一版不做完整直播控制台，不做聊天室互动、不做手机控制、不做云同步。

第一版只解决：

```text
一个视频素材池
+ 一个 OBS 快捷键
+ 随机播放一个视频
+ 自动结束与恢复
```

产品一句话描述：

> Turn a folder of clips into a one-key live-stream moment.

---

# 2. 目标用户

## 核心用户

使用 OBS 进行 Twitch、YouTube、TikTok Live 或其他直播的主播。

典型特征：

- 有 meme、reaction、胜利动画、失败动画、节目效果视频等本地素材；
- 希望直播中随时按一个按钮播放随机片段；
- 不想手动维护大量 Scene；
- 不想为每一个视频分别设置热键；
- 不想每次播放后手动隐藏视频或切回主画面。

## 典型场景

### 场景 A：随机 Meme

主播有一个 `Memes` 文件夹，里面有 30 条短视频。

直播中按下：

```text
Windows: Ctrl + Alt + M
macOS: Control + Option + M
```

系统随机播放一条 meme 视频，结束后自动消失。

### 场景 B：随机 Reaction

主播把搞笑反应、惊讶、鼓掌、失败等短视频放在同一个目录。

按下快捷键后随机播放，不连续重复同一个视频。

### 场景 C：直播节目效果

主播想在获胜、打赏、挑战失败、观众互动时随机播放一个节目效果。

第一版先不负责判断“什么时候触发”，只负责：

```text
收到 Hotkey
→ 播放随机视频
```

---

# 3. 第一版目标

## 用户目标

用户能够在 3 分钟内完成：

```text
安装插件
→ 创建一个视频素材池
→ 选择 Scene placement
→ 点击 Test 验证播放
→ 打开 OBS Hotkeys 并设置 Hotkey
→ 成功播放随机视频
```

## 产品目标

验证以下核心问题：

1. 主播是否愿意安装 Aura 的 OBS 插件；
2. 用户是否能独立完成配置；
3. 用户是否真的会高频使用随机视频触发；
4. 用户接下来最想要的是多素材池、Stream Deck、Chat Trigger、手机控制，还是更多随机规则；
5. Aura 是否能够成为“直播互动触发工具”的品牌入口。

---

# 4. 非目标

第一版明确不支持：

```text
多个素材池
多个快捷键
Stream Deck 原生集成
手机遥控
Twitch / YouTube Chat Trigger
TikTok Gift Trigger
云同步
账号登录
远程视频 URL
在线素材库
素材缩略图墙
复杂拖拽排序
AI 自动触发
Browser Source Overlay
自定义转场
自动更新
Linux
移动端独立 App
```

第一版仅支持：

```text
Windows 10 / 11
macOS 12.0+
OBS Studio 31+
本地视频文件
一个素材池
一个自动管理的 Aura 视频源
一个 Hotkey
```

平台支持原则：

```text
Windows 和 macOS 是第一版验收范围
Linux 不进入第一版
平台差异只允许出现在安装包、路径展示和系统权限提示中
核心播放流程必须一致
```

---

# 5. 核心用户流程

```text
安装 Aura Clip Trigger
        ↓
打开 OBS
        ↓
Tools → Aura Clip Trigger
        ↓
选择视频文件夹
        ↓
配置播放行为
        ↓
保存
        ↓
点击 Test random clip
        ↓
按 Scene placement 创建 / 复用 Aura Random Clip Source
        ↓
OBS Settings → Hotkeys
        ↓
绑定 Aura Random Clip Hotkey
        ↓
按下快捷键
        ↓
随机视频播放
        ↓
播放结束
        ↓
自动隐藏 Aura Source / 返回原状态
```

---

# 6. 使用前置条件

用户不需要先在 OBS 中准备 Media Source。

推荐插件在首次配置时明确提示：

```text
Before you start

Aura Clip Trigger can play fullscreen on top
or use an Aura source you place in OBS.

Before testing:

1. Choose a folder of clips.
2. Choose Scene placement.
3. Click “Test random clip”.
```

用户不需要手动指定具体视频文件。

插件默认创建并管理一个名为 `Aura Random Clip` 的 Media Source。

默认 `Always on top` 模式会在当前 Program / live scene 中自动全屏置顶播放。

如果用户希望自己控制位置、大小和层级，可以切换为 `Custom placement`，并在需要的场景中创建 Aura Source。

---

# 7. 产品信息架构

```text
OBS
└── Tools
    └── Aura Clip Trigger
        ├── Setup
        ├── Playback behavior
        ├── Test trigger
        ├── Status
        ├── Help
        └── Privacy & diagnostics
```

第一版不需要复杂 Dock。

建议先使用一个标准 Qt Dialog：

```text
Tools → Aura Clip Trigger
```

原因：

- 用户不需要持续盯着它；
- 配置频率低；
- 减少 Dock 生命周期和布局兼容问题；
- 第一版更容易控制；
- 后续素材池、播放记录、状态面板变复杂时再升级为 Dock。

---

# 8. 平台与安装边界

第一版需要同时交付 Windows 与 macOS 安装包。

## 8.1 Windows

支持范围：

```text
Windows 10 / 11
OBS Studio 31+
x64
```

安装目标：

```text
安装后 OBS 能自动加载 Aura Clip Trigger
用户不需要手动复制插件文件
```

## 8.2 macOS

支持范围：

```text
macOS 12.0+
OBS Studio 31+
Intel / Apple Silicon
```

安装目标：

```text
提供 macOS 安装包
分别支持 x86_64 和 arm64，或提供可靠的 universal 构建
安装后 OBS 能自动加载 Aura Clip Trigger
```

macOS 发布要求：

```text
公开测试版前需要完成 codesign
面向普通用户分发前需要完成 notarization
不要让用户通过右键打开、终端命令或手动复制文件完成安装
```

设计理由：

第一版的用户目标是 3 分钟内完成安装与配置。

如果 macOS 用户需要绕过 Gatekeeper、手动复制插件目录或阅读复杂安装说明，产品验证会被安装摩擦污染。

---

# 9. 主界面交互方案

## 9.1 页面结构

```text
┌─────────────────────────────────────────────┐
│ Aura Clip Trigger                            │
│ Turn a folder of clips into one hotkey.      │
├─────────────────────────────────────────────┤
│ Clip folder                                  │
│ [ /Users/alex/Movies/Memes              ] [Browse] │
│ 24 supported video files found                │
│                                               │
│ Scene placement                              │
│ [ Always on top                         ▼ ]  │
│ Fullscreen above the current live scene.      │
│                                               │
│ Video scaling                                 │
│ [ Cover                                  ▼ ]  │
│ Fill the output canvas. Edges may be cropped. │
│                                               │
│ Random behavior                               │
│ [✓] Avoid recent repeats                       │
│ Avoid the last [ 3 ▼ ] clips                  │
│                                               │
│ After playback                                │
│ (•) Hide the Aura source                      │
│ ( ) Keep the Aura source visible              │
│                                               │
│ Playback                                      │
│ [✓] Restart from the beginning on every trigger│
│                                               │
│ ──────────────────────────────────────────── │
│ Status                                        │
│ Ready                                         │
│ Last clip: none                               │
│                                               │
│ [ Test random clip ]           [ Save settings ] │
├─────────────────────────────────────────────┤
│ Hotkey                                        │
│ Not configured                               │
│                                [ Open OBS Hotkeys ] │
└─────────────────────────────────────────────┘
```

---

## 9.2 Clip Folder

### 字段

```text
Clip folder
[ path input ] [ Browse ]
```

### 行为

- 点击 Browse 打开文件夹选择器；
- 用户选择文件夹后，插件扫描支持的视频文件；
- 显示：

```text
24 supported video files found
```

- 无有效文件时显示错误：

```text
No supported video files found in this folder.

Supported formats:
Recommended: .mp4, .mov
Also scanned: .webm, .mkv
```

说明：

```text
扩展名只用于筛选候选文件
最终能否播放取决于 OBS / FFmpeg 对该文件编码的支持
```

如果文件夹不可读取，显示：

```text
Aura cannot read this folder.

Choose another folder or allow OBS to access it.
```

### 第一版规则

- 只扫描当前文件夹；
- 不递归扫描子文件夹；
- 不支持远程 URL；
- 不上传任何文件路径或文件名。
- Windows 和 macOS 都使用系统原生文件夹选择器；
- 路径展示只用于本地配置，不进入匿名诊断数据。

### 路径示例

```text
Windows: D:\Stream\Memes
macOS: /Users/alex/Movies/Memes
```

### 设计理由

递归扫描、分类、标签等能力留给后续版本。

第一版必须让用户明确知道：

> “这个文件夹里的视频，就是这个随机素材池。”

---

## 9.3 Scene Placement

### 字段

```text
Scene placement
[ Always on top ▼ ]
```

下拉选项：

```text
Always on top
Custom placement
```

默认：

```text
Always on top
```

插件不要求用户手动创建或选择 Media Source。

### Always on top

选择 `Always on top` 时显示说明：

```text
Aura plays clips fullscreen above the current live scene.
```

规则：

```text
Test random clip 或 Hotkey 触发
→ 获取当前 Program / live scene
→ 查找 Aura 管理的 Media Source
→ 找不到则自动创建 “Aura Random Clip”
→ 添加到当前 Program / live scene
→ 设置为全屏
→ 按 Video scaling 设置填充方式
→ 移到最上层
→ 写入随机视频路径
→ 显示并播放
```

每次触发都可以重新置顶和恢复全屏。

设计理由：

```text
用户不需要理解 OBS Source / Scene Item 复用模型
用户切换场景后仍然可以直接触发随机视频
默认行为符合“按一下，全屏节目效果出现”的预期
```

## 9.4 Video Scaling

### 字段

```text
Video scaling
[ Cover ▼ ]
```

下拉选项：

```text
Cover
Contain
```

默认：

```text
Cover
```

选项说明：

```text
Cover
Fill the output canvas. Edges may be cropped.

Contain
Show the entire video. Empty space may appear.
```

行为规则：

```text
Always on top:
→ 插件将 Aura Source 的 bounds 设置为当前输出画布尺寸
→ Cover 使用 OBS_BOUNDS_SCALE_OUTER
→ Contain 使用 OBS_BOUNDS_SCALE_INNER
→ bounds alignment 使用居中

Custom placement:
→ 创建 Aura Source 时使用当前 Video scaling 作为初始 transform
→ 播放时不再覆盖用户在 OBS 中手动调整的位置、大小、裁剪、层级
→ 如果用户之后切换 Video scaling，只影响下一次由插件自动创建或重置的 Aura Source
```

设计理由：

```text
用户选择 AUTO / Always on top 时，输出画布可能是 16:9，源视频可能是 4:3、9:16 或其他比例。
第一版默认 Cover，符合“节目效果视频铺满画面”的直觉。
Contain 提供给不希望裁剪字幕、人物或完整构图的用户。
```

实现备注：

```text
OBS 支持通过 Scene Item bounds type 表达该行为。
Contain 对应 OBS_BOUNDS_SCALE_INNER。
Cover 对应 OBS_BOUNDS_SCALE_OUTER。
该设置属于 Scene Item transform，不是 Media Source 的文件播放属性。
```

### Custom placement

选择 `Custom placement` 时显示新的设置项：

```text
Custom placement

Create an Aura source in this scene, then move or resize it in OBS.

[ Create Aura source in this scene ]

[ ] Use Always on top when the current scene has no Aura source
```

按钮行为：

```text
[ Create Aura source in this scene ]
→ 获取当前 Program / live scene
→ 创建 / 复用 “Aura Random Clip”
→ 默认全屏、按 Video scaling 设置填充方式、置顶一次
→ 之后不再自动改位置、大小、裁剪、层级
```

Custom placement 播放规则：

```text
已创建 Aura Source 的场景：
→ 尊重用户在 OBS 中调整的位置、大小、裁剪、层级
→ 触发时只更新视频路径、显示、播放、隐藏

没有 Aura Source 的场景：
→ 如果 checkbox 关闭，不播放并提示创建 Aura Source
→ 如果 checkbox 开启，临时使用 Always on top
```

默认 checkbox 状态：

```text
[ ] Use Always on top when the current scene has no Aura source
```

设计理由：

```text
选择 Custom placement 的用户通常关心位置和层级
因此默认不应该在未配置场景里突然全屏置顶
但保留 fallback 选项给希望所有场景都能触发的用户
```

### 第一版不做

```text
Media Source 下拉选择器
跨 Scene 选择 Source
把同一个 Source 自动插入多个 Scene
自动创建新 Scene
自动调整 Source 尺寸和位置的复杂布局面板
```

### Program / live scene 规则

触发和创建 Source 都使用当前 Program / live scene。

不要使用 Studio Mode 的 Preview scene。

原因：

```text
主播按下 Hotkey 时，期望视频出现在当前正在直播/录制输出的画面上
如果写入 Preview scene，用户可能看不到效果，或者影响下一个待切换场景
```

---

## 9.5 Random Behavior

### 第一版配置

```text
[✓] Avoid recent repeats
Avoid the last [ 3 ▼ ] clips
```

默认：

```text
Avoid recent repeats = enabled
Recent history = 3
```

下拉选项：

```text
1
2
3
5
10
```

### 异常处理

如果素材总数小于或等于最近不重复数量：

```text
You have 3 clips, so Aura will avoid repeats when possible.
```

系统自动降级：

```text
可选素材不足
→ 从全部素材中随机
→ 不阻塞播放
```

---

## 9.6 After Playback

第一版只提供两个选项：

```text
(•) Hide the Aura source
( ) Keep the Aura source visible
```

默认：

```text
Hide the Aura source
```

原因：

用户的默认预期是：

```text
按一下
→ 视频出现
→ 播完自动消失
```

第一版不做：

```text
切换回前一个 Scene
切换到指定 Scene
播放结束执行复杂动作
触发转场
```

这些属于后续高级自动化能力。

---

## 9.7 Test Random Clip

### 按钮

```text
[ Test random clip ]
```

### 行为

点击后：

```text
读取当前配置
→ 获取当前 Program / live scene
→ 按 Scene placement 解析 Aura Source
→ 随机选择一个视频
→ 写入 Aura Source
→ 显示 Aura Source
→ 从头播放
```

### 按钮状态

正常：

```text
[ Test random clip ]
```

播放中：

```text
[ Playing… ]
```

播放结束：

```text
[ Test random clip ]
```

### 测试提示

播放时在界面显示：

```text
Playing:
wow-cat.mp4
```

播放结束后显示：

```text
Playback completed successfully.
```

这一步非常重要。

用户在配置阶段就能确认：

```text
文件夹正常
→ Aura Source 正常
→ 视频正常
→ 自动隐藏正常
```

不要让用户必须先去设置 Hotkey 才知道是否成功。

---

# 10. Hotkey 交互

## 10.1 第一版不做面板内快捷键录制

第一版不在 Aura 面板内录制快捷键。

Aura 只注册 OBS 原生 Hotkey action，并在面板中显示 Hotkey 状态。

原因：

- OBS 已经处理跨平台按键差异；
- 避免插件自己与 OBS 快捷键冲突；
- 支持 OBS 现有热键行为；
- Stream Deck、键盘宏等可继续通过按键模拟触发；
- 减少自定义快捷键系统的维护成本；
- 避免第一版把交互风险放在快捷键录制与保存格式上。

插件注册一个动作：

```text
Aura Clip Trigger: Play random clip
```

用户在：

```text
OBS → Settings → Hotkeys
```

中绑定。

快捷键示例只用于说明，不作为默认值：

```text
Windows: Ctrl + Alt + M
macOS: Control + Option + M
```

不同平台仍然完全交给 OBS Hotkeys 处理。

后续如果验证 OBS hotkey 配置写入链路稳定，可以增加 Aura 面板内录制 UI；但底层仍必须复用 OBS Hotkeys，不做独立全局快捷键系统。

---

## 10.2 主界面提示

配置页底部固定显示：

```text
Hotkey

Status: Not configured

To assign a shortcut:
OBS Settings → Hotkeys
→ Search “Aura Clip Trigger”
→ Bind “Play random clip”
```

按钮：

```text
[ Open OBS Hotkeys ]
```

点击后直接打开 OBS Settings，并定位或尽量聚焦到 Hotkeys。

如果 OBS API 无法直接定位到具体条目，也至少打开 Hotkeys 页面。

---

## 10.3 未配置 Hotkey 状态

当用户未绑定快捷键时，主界面显示：

```text
Hotkey not configured

You can still use “Test random clip”.
Set a hotkey in OBS Settings → Hotkeys
to trigger clips while streaming.
```

不要阻止用户保存。

用户可以先完成素材配置，并通过 “Test random clip” 验证 Scene placement 与播放行为。

---

# 11. 播放生命周期

## 11.1 正常触发流程

```text
Hotkey pressed
        ↓
验证配置
        ↓
获取当前 Program / live scene
        ↓
按 Scene placement 解析 Aura Source
        ↓
扫描 / 获取素材列表
        ↓
按随机规则选择视频
        ↓
更新 Aura Source 文件路径
        ↓
显示 Aura Source
        ↓
从头开始播放
        ↓
监听播放状态
        ↓
播放结束
        ↓
按配置隐藏 Aura Source
        ↓
记录最近播放历史
```

---

## 11.2 播放中再次触发

第一版建议采用：

```text
Ignore while playing
```

交互反馈：

```text
A clip is already playing.
The new trigger was ignored.
```

原因：

- 避免频繁切换视频导致视觉混乱；
- 避免用户误触造成媒体状态异常；
- 避免第一版引入排队、抢占、取消等复杂状态机；
- 保证行为可预测。

后续可以增加：

```text
Restart with another random clip
Queue next clip
Ignore trigger
```

但第一版只保留一种行为。

---

## 11.3 视频播放失败

例如：

```text
文件被删除
文件被占用
编码格式不兼容
Media Source 无法加载
```

插件处理：

```text
跳过当前文件
→ 尝试下一个随机文件
→ 最多尝试 3 次
→ 仍失败则提示错误
```

错误信息：

```text
Could not play a clip from this folder.

Check that:
• the files still exist
• OBS can play the selected format
• the current scene is available
```

不要在错误信息里暴露完整本地路径。

---

## 11.4 Aura Source 被删除

如果用户在 OBS 中删除了 Aura Source：

```text
Always on top:
Aura source will be recreated automatically.

Custom placement:
Create an Aura source in this scene before triggering clips.
```

触发快捷键时：

```text
Always on top
→ 自动在当前 Program / live scene 重新创建 Aura Source
→ 继续播放

Custom placement
→ 如果当前场景没有 Aura Source，按 fallback checkbox 决定：
   - 开启：临时 Always on top
   - 关闭：不播放并提示创建 Aura Source
```

不要在 Custom placement 下擅自重建用户已经删除的自定义 Source。

如果自动创建失败，同类错误在 30 秒内最多提示一次。

---

# 12. 状态反馈设计

第一版状态区域只需要四种状态。

| 状态 | 文案 | 视觉建议 |
|---|---|---|
| Ready | Ready | 正常 |
| Playing | Playing: filename.mp4 | 轻量进行中状态 |
| Warning | Hotkey not configured | 黄色提示 |
| Warning | Create Aura source in this scene | 黄色提示 |
| Error | Cannot create Aura source | 红色错误提示 |

示例：

```text
Status

● Ready
Last clip: applause-03.mp4
```

播放中：

```text
Status

● Playing
Current clip: wow-cat.mp4
```

错误：

```text
Status

● Cannot play clips
Cannot create Aura source in the current scene.
[ Test again ]
```

第一版不需要复杂日志面板。

只需要：

```text
Last clip
Last error
Current state
```

---

# 13. 首次使用引导

首次打开插件时显示一个轻量三步引导。

```text
Welcome to Aura Clip Trigger

1. Choose a folder of clips
2. Pick a scene placement mode
3. Test once, then bind one hotkey

[ Get started ]
```

点击后进入配置页。

顶部保留一个可关闭提示：

```text
New here?

Aura can play fullscreen on top, or use a source you place in OBS.
[ Show setup guide ]
```

不要做全屏 onboarding。

直播工具用户通常不喜欢被复杂的新手教程打断。

---

# 14. 错误与恢复策略

## 错误类型

```text
NO_FOLDER_SELECTED
NO_VIDEO_FILES_FOUND
FOLDER_NOT_READABLE
NO_ACTIVE_SCENE
AURA_SOURCE_CREATE_FAILED
CUSTOM_SCENE_SOURCE_MISSING
HOTKEY_NOT_CONFIGURED
VIDEO_FILE_UNAVAILABLE
MEDIA_PLAYBACK_FAILED
PLAYBACK_TIMEOUT
UNSUPPORTED_PLATFORM
```

## 用户可理解的错误文案

| 错误码 | 用户文案 |
|---|---|
| `NO_FOLDER_SELECTED` | Choose a folder of clips first. |
| `NO_VIDEO_FILES_FOUND` | No supported video files were found in this folder. |
| `FOLDER_NOT_READABLE` | Aura cannot read this folder. Choose another folder or allow OBS to access it. |
| `NO_ACTIVE_SCENE` | Open the OBS scene where clips should appear, then try again. |
| `AURA_SOURCE_CREATE_FAILED` | Aura could not create a video source in the current scene. Try again or restart OBS. |
| `CUSTOM_SCENE_SOURCE_MISSING` | Create an Aura source in this scene, or enable Always on top fallback. |
| `HOTKEY_NOT_CONFIGURED` | Set a hotkey in OBS Settings → Hotkeys. |
| `MEDIA_PLAYBACK_FAILED` | OBS could not play this clip. Try another supported video file. |
| `PLAYBACK_TIMEOUT` | Playback did not start as expected. Check your current scene and clip files. |
| `UNSUPPORTED_PLATFORM` | This version supports Windows and macOS only. |

原则：

```text
告诉用户发生了什么
+ 告诉用户下一步怎么修
```

不要显示：

```text
OBS_SOURCE_INVALID_STATE
Failed with error code -2147024894
```

---

# 15. 设置保存与数据原则

插件保存：

```text
视频文件夹路径
Aura Source 名称 / ID
Scene placement 模式
Video scaling 模式
Custom placement fallback 开关
随机规则
最近播放记录
播放结束行为
插件 schemaVersion
匿名 installationId
系统平台 / CPU 架构
OBS 版本 / 插件版本
统计开关
```

插件不保存：

```text
视频内容副本
视频缩略图缓存
用户 OBS Scene 内容
直播平台账号
聊天内容
直播标题
本地用户名
```

最近播放记录建议仅保存文件名 hash 或相对路径 hash，避免直接在诊断数据中泄漏素材信息。

---

# 16. 第一版隐私与诊断

首次配置完成后，显示简短选择：

```text
Help improve Aura Clip Trigger

Share anonymous reliability data, such as:
• plugin loaded successfully
• setup completed
• clip triggered
• playback errors

We never collect:
• video names
• folder paths
• OBS scene names
• streaming accounts
• personal information

[ Share anonymous diagnostics ] [ Keep diagnostics off ]
```

第一版可记录的事件：

```text
plugin_loaded
install_completed
setup_completed
clip_triggered
playback_completed
plugin_error
```

核心目的：

```text
判断安装是否成功
判断用户是否完成配置
判断核心功能是否被真实使用
判断失败集中在哪里
```

---

# 17. 空状态设计

## 未选择文件夹

```text
No clip folder selected.

Choose a folder with local video files
to create your random clip pool.

[ Choose folder ]
```

## 没有活动 Scene

```text
No active OBS scene.

Open the scene where clips should appear,
then click “Test random clip”.

[ Test again ]
```

## 无法播放

```text
Your setup needs attention.

Aura could not create or play through the current scene source.

[ Test again ]
```

## Custom placement 缺少当前场景 Source

```text
Create an Aura source in this scene.

Custom placement only plays in scenes
where an Aura source already exists.

[ Create Aura source in this scene ]
```

---

# 18. 安装后的第一个成功时刻

用户完成设置并点击 Test 后，应该得到明确成功反馈：

```text
Your random clip trigger is ready.

Next step:
Open OBS Settings → Hotkeys
and bind “Aura Clip Trigger: Play random clip”.
```

随后用户设置 Hotkey 并按下第一次快捷键。

播放成功后显示：

```text
Nice — Aura played a random clip.

You are ready for your next stream.
```

这是产品最重要的“aha moment”。

用户此时会理解：

```text
我以后不需要为十条视频分别建 Scene
也不需要每次手动隐藏视频
```

---

# 19. 第一版成功标准

## 产品成功标准

```text
用户首次配置完成率 ≥ 50%
首次 Trigger 成功率 ≥ 70%
配置完成后的 Test 成功率 ≥ 80%
首次 Trigger 用户中，7 天内再次 Trigger 的比例 ≥ 30%
```

平台拆分标准：

```text
Windows 首次 Trigger 成功率 ≥ 70%
macOS 首次 Trigger 成功率 ≥ 70%
Windows 配置完成后的 Test 成功率 ≥ 80%
macOS 配置完成后的 Test 成功率 ≥ 80%
```

安装成功标准：

```text
Windows 安装后 OBS 可自动加载插件
macOS Intel 安装后 OBS 可自动加载插件
macOS Apple Silicon 安装后 OBS 可自动加载插件
普通用户不需要手动复制插件文件或执行终端命令
```

## 体验成功标准

用户不需要：

```text
打开代码
修改配置文件
复制文件路径到脚本
手动创建 10 个 Scene
为每一个视频设置 Hotkey
播放结束后手动隐藏 Aura Source
```

用户只需要：

```text
一个文件夹
一个自动管理的 Aura Source
一个 Hotkey
```

---

# 20. 后续版本自然扩展方向

第一版结束后，根据用户反馈扩展。

优先级建议：

```text
v0.2
- 多素材池
- 每个素材池独立 Hotkey
- 最近播放记录
- 更明确的状态反馈

v0.3
- Stream Deck Trigger
- 权重随机
- 多种播放中再次触发策略
- 播放结束切回指定 Scene

v0.4
- 手机控制页
- Local Webhook
- Twitch / YouTube Chat Trigger

v1.0
- Aura Streamer Desktop Companion
- 全局快捷键
- 多设备触发
- 更完整素材管理
- Browser Source Overlay
```

---

# 21. 产品边界总结

Aura Clip Trigger 第一版不是“直播平台”。

它是一个极窄、可立即理解、可高频使用的 OBS 小工具：

```text
Folder of clips
→ One OBS hotkey
→ One random clip
→ Auto cleanup
```

它的价值不在于功能复杂，而在于：

```text
让主播少管理一堆 Scene
少设置一堆 Hotkey
少做一次次手动恢复
```

Aura 的品牌感来自：

> 每次主播想给直播加一个随机效果时，都会想到 Aura。
