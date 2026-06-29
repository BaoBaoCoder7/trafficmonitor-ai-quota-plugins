# TrafficMonitor AI Quota Plugins

这是一个用于 [TrafficMonitor](https://github.com/zhongyang219/TrafficMonitor) 的 AI 订阅/额度监控插件集合。

本仓库基于原 `TrafficMonitorPlugins` 工程开发，保留了原工程结构和原有插件源码，并新增 AI 额度监控插件。原 `TrafficMonitorPlugins` 使用 MIT License，本仓库继续保留原许可证和版权声明。

当前包含两个插件：

| 插件 | 功能 | 配置方式 |
| --- | --- | --- |
| `ZhipuQuota` | 监控智谱 / BigModel Token Plan 剩余额度 | API Key |
| `XiaomiQuota` | 监控小米 MiMo Token Plan 剩余积分 | Cookie |

插件会在 TrafficMonitor 的任务栏显示区域中展示当前剩余额度，并在鼠标悬停提示中显示更详细的使用情况。

## 功能

### 智谱额度监控

- 请求智谱开放平台额度接口
- 显示 5 小时额度或每周额度
- 鼠标提示中同时展示 5 小时额度和每周额度
- 不显示 MCP 每月次数
- 支持手动刷新
- 支持配置 API Key、刷新间隔和主显示项

### 小米 MiMo 额度监控

- 请求小米 MiMo token plan usage 接口
- 使用 Cookie 认证
- 支持显示“套餐积分”或“补偿积分”
- 主界面显示剩余百分比，例如 `MiMo 99%`
- 鼠标提示中显示剩余量、已用量、总量、剩余百分比和已用百分比
- 支持手动刷新
- 支持配置 Cookie、刷新间隔和主显示项

## 下载

可以在 GitHub Release 页面下载已经编译好的 DLL：

<https://github.com/BaoBaoCoder7/trafficmonitor-ai-quota-plugins/releases>

当前 Release 包含：

```text
ZhipuQuota.dll
XiaomiQuota.dll
```

## 安装

1. 下载对应插件 DLL。
2. 将 DLL 放到 `TrafficMonitor.exe` 同级目录下的 `plugins` 文件夹中。
3. 重启 TrafficMonitor。
4. 在 TrafficMonitor 的插件管理/显示设置中启用对应显示项。
5. 打开插件设置，填写 API Key 或 Cookie。

示例目录：

```text
TrafficMonitor.exe
plugins\
  ZhipuQuota.dll
  XiaomiQuota.dll
```

## 配置

### ZhipuQuota

配置项：

- `API Key`：智谱开放平台 API Key
- `Refresh`：刷新间隔，单位为分钟
- `Display`：主显示项，可选择 5 小时额度或每周额度

配置文件示例：

```ini
[config]
api_key=your_api_key_here
refresh_interval_minutes=10
display_plan_index=0
```

### XiaomiQuota

配置项：

- `Cookie`：小米 MiMo 平台请求所需 Cookie
- `Refresh`：刷新间隔，单位为分钟
- `Display`：主显示项，可选择套餐积分或补偿积分

配置文件示例：

```ini
[config]
cookie=your_cookie_here
refresh_interval_minutes=10
display_plan_index=0
```

Cookie 只填写值，不要带 `Cookie:` 请求头名称。

注意：小米 MiMo 的 Cookie 可能会过期。插件出现查询失败、返回未登录或额度不更新时，需要重新从浏览器获取新的 Cookie，并在插件设置或 `XiaomiQuota.ini` 中更新。

## 构建

构建环境：

- Windows
- Visual Studio 2022 或更新版本
- C++ 桌面开发工具
- Windows SDK

Visual Studio 2026 可以使用 `v145` 工具集构建。

构建智谱插件：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:ZhipuQuota /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```

构建小米插件：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:XiaomiQuota /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```

Release 输出路径：

```text
bin\x64\Release\ZhipuQuota.dll
bin\x64\Release\XiaomiQuota.dll
```

## 安全提醒

插件配置文件会明文保存 API Key 或 Cookie。不要将以下内容提交到 GitHub：

- `ZhipuQuota.ini`
- `XiaomiQuota.ini`
- 任何包含真实 API Key、Cookie、Token 的文件

本仓库的 `.gitignore` 已忽略 `*.ini`、`*.env` 和 `*.local`。

## 项目说明

本项目基于 `TrafficMonitorPlugins` 开发，原项目使用 MIT License。

本项目不是智谱、小米或 TrafficMonitor 官方项目。平台接口、认证方式或返回结构变化时，插件解析逻辑可能需要同步调整。

## 许可证

本项目沿用 MIT License。
