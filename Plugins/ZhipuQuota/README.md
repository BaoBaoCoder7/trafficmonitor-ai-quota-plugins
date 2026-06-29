# Zhipu Quota for TrafficMonitor

Zhipu Quota 是一个用于 [TrafficMonitor](https://github.com/zhongyang219/TrafficMonitor) 的智谱 AI 额度监控插件。

插件会查询智谱开放平台的 Token Plan 额度接口，并在 TrafficMonitor 中显示剩余额度百分比。鼠标悬停时可以查看 5 小时额度和每周额度的详细信息。

## 功能

- 监控智谱 / BigModel Token Plan 额度。
- 支持显示 5 小时额度或每周额度。
- 鼠标提示中同时展示 5 小时额度和每周额度。
- 支持在插件命令菜单中手动刷新。
- 支持配置 API Key、刷新间隔和主显示项。
- 插件本身不依赖 MFC，使用 Win32 DLL 实现。

当前版本不会显示 MCP 每月次数。

## 运行环境

- Windows
- 支持插件系统的 TrafficMonitor
- 智谱开放平台 API Key

## 构建环境

- Visual Studio 2022 或更新版本
- C++ 桌面开发工具
- Windows SDK

TrafficMonitorPlugins 原工程默认使用 `v143` 平台工具集。如果使用 Visual Studio 2026 构建，可以指定 `v145` 平台工具集。

## 构建方法

用 Visual Studio 打开 `TrafficMonitorPlugins.sln`，构建 `ZhipuQuota` 项目即可。

也可以使用命令行构建。

Visual Studio 2022：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:ZhipuQuota /p:Configuration=Release /p:Platform=x64
```

Visual Studio 2026：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:ZhipuQuota /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```

Release 构建产物路径：

```text
bin\x64\Release\ZhipuQuota.dll
```

Debug 构建产物路径：

```text
bin\x64\Debug\ZhipuQuota.dll
```

## 安装方法

1. 构建 `ZhipuQuota.dll`。
2. 将 `ZhipuQuota.dll` 复制到 `TrafficMonitor.exe` 同级目录下的 `plugins` 文件夹中。
3. 重启 TrafficMonitor。
4. 在 TrafficMonitor 的显示设置中启用 `Zhipu Quota` 显示项。
5. 打开插件设置，填写智谱 API Key。

## 配置说明

可以在 TrafficMonitor 中打开插件设置窗口，配置以下内容：

- `API Key`：智谱开放平台 API Key
- `Refresh`：刷新间隔，单位为分钟
- `Display`：主界面显示 5 小时额度或每周额度

配置文件会保存到：

```text
plugins\ZhipuQuota\ZhipuQuota.ini
```

配置文件示例：

```ini
[config]
api_key=your_api_key_here
refresh_interval_minutes=10
display_plan_index=0
```

`display_plan_index` 的含义：

- `0`：显示 5 小时额度
- `1`：显示每周额度

## 接口说明

插件请求以下智谱接口：

```http
GET https://open.bigmodel.cn/api/monitor/usage/quota/limit
Authorization: <apiKey>
Content-Type: application/json
```

插件会读取响应中的 `data.limits`，筛选：

```json
{
  "type": "TOKENS_LIMIT"
}
```

随后按 `nextResetTime` 从小到大排序：

- 第 1 个 `TOKENS_LIMIT`：5 小时额度
- 第 2 个 `TOKENS_LIMIT`：每周额度

剩余额度计算方式：

```text
100 - percentage
```

例如接口返回某个额度的 `percentage` 为 `23`，则插件显示剩余额度为 `77%`。

## 显示效果

主显示项默认显示 5 小时剩余额度，例如：

```text
ZAI 77%
```

鼠标提示中会显示类似信息：

```text
Zhipu Quota [pro]
5h: remaining 77%, used 23%, reset 2026-06-26 18:00
Week: remaining 62%, used 38%, reset 2026-06-30 00:00
Updated: 2026-06-26 16:30:00
```

## 安全提醒

当前版本会将 API Key 明文保存到 `ZhipuQuota.ini`。

请不要把自己的配置文件或 API Key 提交到 GitHub。

如果发布二进制文件，请不要附带包含个人 API Key 的 `ZhipuQuota.ini`。

## 注意事项

本项目不是智谱 AI 或 BigModel 官方项目。

智谱接口可能会调整。如果接口返回结构发生变化，插件解析逻辑也需要同步更新。

## 许可证

请根据你的仓库开源计划选择合适的许可证。
