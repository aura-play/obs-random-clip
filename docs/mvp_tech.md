# Aura Clip Trigger MVP 技术方案

本文是 `docs/MVP.md` 的工程落地方案。目标不是一次性设计完整直播平台，而是把第一版能力拆成低耦合、可验证、可继续扩展的 OBS 插件模块。

## 1. 技术结论

第一版建议采用：

```text
OBS native plugin
+ obs-frontend-api
+ Qt Widgets dialog
+ OBS built-in Media Source
+ local JSON/config persistence
```

核心原则：

- UI 只读写配置、发出用户意图，不直接操作 OBS scene/source。
- 播放状态机只依赖抽象接口，不直接持有 Qt 控件。
- OBS API 调用集中在 `obs/` adapter 层，避免业务逻辑散落引用 `obs_source_t`、`obs_scene_t`、`obs_sceneitem_t`。
- 只支持一个素材池、一个 Hotkey、一个 Aura 管理源，先把触发成功率做高。
- Windows 和 macOS 共享同一套核心播放流程；平台差异只放在路径选择、权限提示、安装包与签名。

当前仓库仍是 OBS 插件模板骨架：

```text
src/plugin-main.c
src/plugin-support.c.in
src/plugin-support.h
CMakeLists.txt
buildspec.json
data/locale/en-US.ini
```

`CMakeLists.txt` 已预留 `ENABLE_FRONTEND_API` 和 `ENABLE_QT`，第一版需要打开这两个能力，并把插件主入口从纯 C 模板推进到 C++/Qt 实现。

## 2. MVP 范围映射

| MVP 需求 | 技术落点 |
|---|---|
| Tools -> Aura Clip Trigger | `ui/AuraDialog` + `obs_frontend_add_tools_menu_item` |
| Clip folder | Qt 文件夹选择器 + `core/ClipScanner` |
| Scene placement | `core/PlacementPolicy` + `obs/SceneSourceAdapter` |
| Always on top | 当前 Program scene 中创建/复用 Aura scene item，设置全屏 bounds 并置顶 |
| Custom placement | 只在用户显式创建过 Aura source 的当前 scene 播放，不覆盖用户 transform |
| Cover / Contain | scene item bounds type：`OBS_BOUNDS_SCALE_OUTER` / `OBS_BOUNDS_SCALE_INNER` |
| Avoid recent repeats | `core/RandomSelector`，本地保存最近播放 hash |
| Test random clip | UI 调用 `PlaybackController::trigger(Test)` |
| OBS Hotkey | `obs_hotkey_register_frontend` 注册一个动作 |
| 播放结束隐藏 | 监听 media ended / stopped，按配置隐藏 scene item |
| 匿名诊断 | `diagnostics/DiagnosticsReporter`，第一版只保留接口、本地日志和 no-op 实现 |

## 3. 推荐工程结构

建议下一步把 `src/` 拆成以下结构：

```text
src/
  plugin-main.cpp
  aura_app.hpp
  aura_app.cpp

  core/
    aura_config.hpp
    aura_config.cpp
    aura_error.hpp
    clip_scanner.hpp
    clip_scanner.cpp
    random_selector.hpp
    random_selector.cpp
    playback_controller.hpp
    playback_controller.cpp
    playback_state.hpp

  obs/
    obs_frontend_adapter.hpp
    obs_frontend_adapter.cpp
    obs_scene_adapter.hpp
    obs_scene_adapter.cpp
    obs_media_source_adapter.hpp
    obs_media_source_adapter.cpp
    obs_hotkey_adapter.hpp
    obs_hotkey_adapter.cpp

  storage/
    config_store.hpp
    config_store.cpp
    recent_history_store.hpp
    recent_history_store.cpp

  ui/
    aura_dialog.hpp
    aura_dialog.cpp
    status_presenter.hpp
    status_presenter.cpp

  diagnostics/
    diagnostics_reporter.hpp
    diagnostics_reporter.cpp
```

模块依赖方向：

```text
plugin-main
  -> aura_app
      -> ui
      -> core
      -> storage
      -> diagnostics
      -> obs adapters

ui
  -> core value objects

core
  -> abstract ports only

obs adapters
  -> OBS / obs-frontend-api

storage
  -> OBS config path / local JSON
```

禁止依赖：

```text
ui -> obs_source_t / obs_scene_t / obs_sceneitem_t
core -> Qt widgets
core -> OBS native pointer types
obs adapters -> UI widgets
```

这样后续加多素材池、Stream Deck 或 Chat Trigger 时，只需要增加新的 trigger/input 模块，不需要重写播放链路。

## 4. 核心数据模型

### 4.1 AuraConfig

```text
schemaVersion: int
clipFolder: string
scenePlacement: AlwaysOnTop | CustomPlacement
videoScaling: Cover | Contain
customPlacementFallback: bool
avoidRecentRepeats: bool
recentLimit: 1 | 2 | 3 | 5 | 10
afterPlayback: HideAuraSource | KeepAuraSourceVisible
restartOnTrigger: bool
diagnosticsEnabled: bool
installationId: string
```

配置只表达产品选项，不保存 OBS 指针。Aura Source 的识别不要依赖易变指针，应该使用固定 source name 加插件私有标记。

### 4.2 ClipCandidate

```text
absolutePath: string
displayName: string
identityHash: string
extension: string
lastSeenAt: timestamp
```

`absolutePath` 只留在本机内存和本地配置流程中。诊断事件不能上传路径、文件名或 scene name。最近播放记录保存 `identityHash`，不要保存原始文件名。

### 4.3 PlaybackState

```text
Idle
ValidatingConfig
ResolvingScene
ResolvingSource
SelectingClip
StartingPlayback
Playing
Completed
Warning
Error
```

第一版播放中再次触发统一 `Ignore while playing`。因此 `PlaybackController` 只需要单实例状态机，不做队列、不做抢占、不做取消。

### 4.4 AuraError

错误码沿用 MVP：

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

`AuraError` 同时包含：

```text
code
userMessage
debugMessage
retryable
```

UI 只展示 `userMessage`。日志可写 `debugMessage`，但不能包含完整素材路径，除非用户显式打开详细日志导出。

## 5. OBS Source 方案

第一版不自研视频解码 source，直接使用 OBS 内置 Media Source。原因：

- 解码、音频、同步、seek、FFmpeg 兼容性由 OBS 维护。
- MVP 的关键风险是配置与触发体验，不是媒体引擎。
- 后续如需更强控制，再考虑自定义 source。

封装在 `ObsMediaSourceAdapter`：

```text
createOrReuseAuraMediaSource()
setLocalFile(source, absolutePath)
restart(source)
stop(source)
getMediaState(source)
connectMediaSignals(source, callbacks)
disconnectMediaSignals(source)
```

OBS Media Source 的具体 input id、settings key 只允许出现在 `ObsMediaSourceAdapter` 内部。这样即使 OBS 31/32 的内部字段有差异，影响范围也只在一个模块。

Aura Source 识别策略：

```text
display name: Aura Random Clip
private marker: aura.clip_trigger.managed = true
```

标记优先写入 OBS source 或 scene item 的 private settings。OBS private settings 会随对象保存/加载，适合存放前端插件自己的识别信息。

如果用户重命名 source：

- MVP 阶段可以继续按私有 marker 查找；
- 如果 marker 不可可靠保存，则降级按 display name 查找；
- 不在 UI 暴露 source 下拉选择器。

## 6. Scene Placement 落地

### 6.1 Program / live scene

触发和创建 source 都使用当前 Program/live scene。不要写入 Studio Mode 的 Preview scene。

`ObsFrontendAdapter` 提供：

```text
getCurrentProgramScene()
openToolsDialog()
openHotkeySettingsBestEffort()
registerSaveCallback()
```

当前 scene 获取失败时返回 `NO_ACTIVE_SCENE`。

### 6.2 Always on top

流程：

```text
get current Program scene
find Aura scene item in current scene
if missing:
  find or create Aura Media Source
  add it to current scene
apply fullscreen transform
move item to top
set visible true
update media file
restart media
```

fullscreen transform：

```text
position: 0, 0
bounds: output canvas width/height
bounds alignment: center
bounds type:
  Cover   -> OBS_BOUNDS_SCALE_OUTER
  Contain -> OBS_BOUNDS_SCALE_INNER
```

Always on top 每次触发都可以重新全屏、重新置顶，因为这是该模式的产品承诺。

### 6.3 Custom placement

创建按钮流程：

```text
get current Program scene
find or create Aura Media Source
add/find Aura scene item in current scene
apply initial fullscreen transform once
move item to top once
mark this scene as configured for Aura source
```

触发流程：

```text
get current Program scene
find Aura scene item in current scene
if found:
  do not change transform
  do not move layer
  update media file
  set visible true
  restart media
if missing and fallback enabled:
  run Always on top path
if missing and fallback disabled:
  return CUSTOM_SCENE_SOURCE_MISSING
```

关键边界：Custom placement 下，用户删除 Aura Source 就视为用户取消该 scene 配置。插件不要擅自重建，除非用户点 `Create Aura source in this scene` 或开启 fallback。

## 7. 播放状态机

`PlaybackController` 是唯一的播放入口：

```text
trigger(TriggerSource source)
```

`TriggerSource`：

```text
TestButton
ObsHotkey
```

正常路径：

```text
if state == Playing:
  publish warning "A clip is already playing."
  return

load config
validate folder
scan clips
resolve scene placement
select random clip
prepare Aura scene item
start playback
state = Playing
```

播放结束：

```text
onMediaEnded:
  if afterPlayback == HideAuraSource:
    hide current Aura scene item
  append clip identityHash to recent history
  state = Completed
  publish status
```

失败重试：

```text
maxAttempts = 3
on selected clip unavailable or media error:
  mark failed candidate for this trigger
  select next candidate
  retry
after 3 failures:
  state = Error(MEDIA_PLAYBACK_FAILED)
```

超时保护：

```text
after restart media:
  start playback-start timeout
if media_started/media_play not received within threshold:
  inspect media state
  retry or return PLAYBACK_TIMEOUT
```

MVP 可从 3 秒开始，后续根据真实日志调整。

## 8. 随机选择与扫描

`ClipScanner`：

```text
input: folder path
output: ClipScanResult
```

规则：

- 只扫描当前文件夹。
- 不递归。
- 扩展名筛选：`.mp4`, `.mov`, `.webm`, `.mkv`。
- 文件夹不可读返回 `FOLDER_NOT_READABLE`。
- 无候选返回 `NO_VIDEO_FILES_FOUND`。
- 不在错误文案中展示完整路径。

`RandomSelector`：

```text
input:
  candidates
  recentIdentityHashes
  avoidRecentRepeats
  recentLimit

output:
  selected ClipCandidate
```

规则：

- 优先排除最近 N 个 hash。
- 如果排除后为空，从全部候选中随机。
- 本次 trigger 内失败过的候选临时排除。
- 记录最近播放时只保存 hash。

## 9. UI 方案

第一版使用标准 Qt Dialog，不做 Dock。

`AuraDialog` 职责：

- 展示配置表单。
- 调用文件夹选择器。
- 展示 scan count、状态、错误、Hotkey 状态。
- 发出 `saveSettings`、`testRandomClip`、`createAuraSourceInScene`、`openObsHotkeys` 等意图。

`AuraDialog` 不做：

- 不直接创建 OBS source。
- 不直接修改 scene item transform。
- 不保存 OBS 指针。
- 不实现随机选择。

`StatusPresenter` 负责把 `PlaybackState` / `AuraError` 转成 UI 文案：

```text
Ready
Playing: filename.mp4
Hotkey not configured
Create Aura source in this scene
Cannot create Aura source
```

Hotkey 状态：

- 插件注册 OBS 原生 Hotkey action。
- UI 只展示是否检测到绑定。
- `Open OBS Hotkeys` 尽量打开 OBS settings/hotkeys；如果 OBS API 无法定位具体条目，则至少打开设置页或给出明确路径提示。

## 10. 持久化

建议使用 OBS 用户配置目录下的插件私有 JSON：

```text
AuraClipTrigger/config.json
AuraClipTrigger/recent-history.json
```

`ConfigStore`：

```text
load()
save(AuraConfig)
migrateIfNeeded()
```

`RecentHistoryStore`：

```text
loadRecentHashes()
appendPlayedHash(hash)
trim(limit)
```

保存策略：

- 用户点 `Save settings` 时写入。
- Test 成功后可写入最近播放历史。
- OBS scene collection 保存/加载时不要把 Aura 私有配置混进用户 scene 数据，除非只是利用 frontend save callback 做 flush。

隐私边界：

- 本地配置可以保存 clip folder path，因为功能需要。
- 诊断事件不能包含 path、filename、scene name。
- 最近播放历史保存 hash，不保存原始名称。

## 11. 诊断与日志

第一版事件：

```text
plugin_loaded
setup_completed
clip_triggered
playback_completed
plugin_error
```

事件字段：

```text
eventName
pluginVersion
obsVersion
platform
arch
scenePlacement
videoScaling
triggerSource
errorCode
diagnosticsSchemaVersion
```

不允许字段：

```text
clipFolder
clipFilename
absolutePath
sceneName
sourceName
streamingAccount
```

落地策略：

- MVP 开发期先实现 `DiagnosticsReporter` 接口与本地日志。
- 第一版不接远端上报，不依赖后端服务完成 MVP 验证。
- 保留事件 schema、隐私白名单和开关位，方便后续公开测试前再接服务端。
- 如果后续启用远端上报，UI 中 diagnostics opt-in 必须先于任何网络发送。

## 12. 初始化与卸载

`obs_module_load`：

```text
create AuraApp
load config
register Tools menu item
register hotkey
register frontend save/load callback if needed
log plugin_loaded
```

`obs_module_unload`：

```text
disconnect media signals
unregister hotkey
close dialog if open
flush config/history
destroy AuraApp
```

注意：

- 所有 OBS reference-counted 对象必须在 adapter 内成对 release。
- 不要让 UI 持有 OBS 对象生命周期。
- 播放中的 source signal 连接必须在 source 变化、插件卸载时断开。

## 13. CMake 与构建调整

需要调整：

```text
ENABLE_FRONTEND_API=ON
ENABLE_QT=ON
src/plugin-main.c -> src/plugin-main.cpp
target_sources 添加 core/obs/storage/ui/diagnostics 文件
target_compile_features 使用 cxx_std_17 或更高
```

`buildspec.json` 需要从模板信息改为 Aura 信息：

```text
name: aura-clip-trigger
displayName: Aura Clip Trigger
bundleId: app.aura.clip-trigger.obs
```

平台：

- Windows: 继续使用模板已有 packaging workflow，确认 x64 installer 能被 OBS 自动加载。
- macOS: 产出 x86_64/arm64 或 universal 包；公开测试前 codesign，普通用户分发前 notarization。
- Linux: 保留构建模板可存在，但不纳入 MVP 验收与文案承诺。

## 14. OBS 版本目标

产品文案保持简单：

```text
OBS Studio 31+
```

工程目标拆成三层：

| 类型 | 版本 | 用途 |
|---|---|---|
| 最低支持版本 | OBS Studio 31.0+ | 对外支持窗口，避免支持过旧插件 ABI 和打包结构 |
| 开发/构建基线 | OBS Studio 31.1.1 | 与当前 `buildspec.json` 对齐，用于 SDK/API 实现和日常验证 |
| 发布兼容验证 | OBS Studio 31.1.1 + 当前最新稳定版 | 覆盖首版基线与大多数新下载用户 |

截至 2026-07-05，OBS 官方下载页显示当前稳定版为 32.1.2。发布前需要重新确认最新稳定版，并在 Windows 与 macOS 上各测：

```text
OBS 31.1.1
当前最新稳定版
```

验收矩阵：

| 平台 | OBS 31.1.1 | 当前最新稳定版 |
|---|---|---|
| Windows 10 / 11 x64 | 必测 | 必测 |
| macOS 12+ Intel | 必测 | 必测 |
| macOS 12+ Apple Silicon | 必测 | 必测 |

不把 OBS 30 或更早版本纳入第一版支持范围。原因：

- MVP 目标是验证随机播放体验，不是扩大旧版本兼容面。
- Native 插件受 OBS API/ABI、打包结构和 Qt 版本影响，旧版本支持成本高。
- OBS 官网下载入口会把新用户导向当前稳定版，31+ 已经覆盖第一版合理目标用户。

## 15. 实现顺序

### Phase 1: 工程基础

```text
打开 Qt/frontend API
迁移 plugin-main 到 C++
引入 AuraApp 生命周期
Tools 菜单打开空 Dialog
本地 config load/save
```

验收：

```text
OBS 启动后能加载插件
Tools 中出现 Aura Clip Trigger
Dialog 可打开/关闭
配置可保存并重启恢复
```

### Phase 2: 素材池与随机

```text
ClipScanner
RandomSelector
RecentHistoryStore
UI 显示 supported video count
```

验收：

```text
选择文件夹后能显示候选数量
无文件/不可读路径有明确错误
recent repeat 降级逻辑正确
```

### Phase 3: Aura Source 与 Test

```text
ObsFrontendAdapter
ObsSceneAdapter
ObsMediaSourceAdapter
PlaybackController
Test random clip
```

验收：

```text
Always on top 可在当前 Program scene 自动创建并全屏置顶播放
Cover/Contain transform 正确
播放结束按配置隐藏或保留
播放中再次点击 Test 被忽略并提示
```

### Phase 4: Custom placement

```text
Create Aura source in this scene
Custom placement 播放不改 transform/layer
fallback checkbox
CUSTOM_SCENE_SOURCE_MISSING
```

验收：

```text
用户移动/缩放 Aura source 后，触发不覆盖其位置
当前 scene 缺少 Aura source 且 fallback 关闭时不播放
fallback 开启时临时使用 Always on top
```

### Phase 5: Hotkey 与状态

```text
注册 OBS Hotkey action
Hotkey 触发 PlaybackController
UI 展示 Hotkey configured/not configured
Open OBS Hotkeys best effort
```

验收：

```text
OBS Settings -> Hotkeys 中能看到 Aura Clip Trigger: Play random clip
绑定后按键可触发随机播放
未绑定不阻止 Test 和保存
```

### Phase 6: 安装包与发布验收

```text
Windows installer
macOS package
codesign/notarization 准备
诊断接口与本地日志
基础错误节流
```

验收：

```text
Windows 10/11 安装后 OBS 自动加载
macOS Intel/Apple Silicon 安装后 OBS 自动加载
普通用户不需要手动复制插件文件或运行终端命令
```

## 16. 关键风险与处理

| 风险 | 处理 |
|---|---|
| OBS Media Source settings key 版本差异 | 封装在 `ObsMediaSourceAdapter`，实现前用 OBS 31.1.1 SDK/源码确认 |
| macOS 文件夹权限导致不可读 | `ClipScanner` 明确返回 `FOLDER_NOT_READABLE`，UI 给系统权限提示 |
| Studio Mode 下误写 Preview scene | 只通过 `getCurrentProgramScene()` 获取当前 live scene |
| Custom placement 被 Always on top 逻辑覆盖 | `PlacementPolicy` 明确区分 `applyManagedTransformEveryTrigger` 与 `applyInitialTransformOnly` |
| 播放状态不回调 ended | 增加 timeout + `obs_source_media_get_state()` 兜底 |
| 用户删除/重命名 Aura source | Always on top 可重建；Custom placement 默认不重建，只提示 |
| UI 与 OBS 对象生命周期纠缠 | UI 不持有 OBS 指针，adapter 返回业务结果对象 |
| 诊断泄漏本地信息 | 事件 schema 白名单，禁止路径/文件名/scene name |
| OBS 32.x 兼容性回归 | 发布前必须在当前最新稳定版重复核心播放验收 |

## 17. 需要当前确认的实现细节

进入代码实现前需要用 OBS 31.1.1 SDK/源码确认：

```text
Media Source input id
local file settings key
restart/clear-on-end 相关 settings key
打开 OBS Hotkeys 页面的可用 frontend API 或 fallback 方案
检测 Hotkey 是否已绑定的可靠方式
macOS package bundle id 与签名证书配置
```

这些都是 adapter 或 packaging 层细节，不应影响 core 状态机和 UI 表单结构。

## 18. 参考

- `docs/MVP.md`
- OBS Frontend API: https://docs.obsproject.com/reference-frontend-api
- OBS Source API: https://docs.obsproject.com/reference-sources
- OBS Scene API: https://docs.obsproject.com/reference-scenes
- OBS Plugin settings model: https://docs.obsproject.com/plugins
- OBS Download: https://obsproject.com/download
- OBS System Requirements: https://obsproject.com/kb/system-requirements
