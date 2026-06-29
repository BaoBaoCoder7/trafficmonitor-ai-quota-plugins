# Xiaomi Quota for TrafficMonitor

Xiaomi Quota 是一个用于 [TrafficMonitor](https://github.com/zhongyang219/TrafficMonitor) 的小米 MiMo Token Plan 额度监控插件。

插件会通过 Cookie 请求小米 MiMo 平台的 token plan usage 接口，并在 TrafficMonitor 中显示“套餐积分”或“补偿积分”的剩余百分比。

## 功能

- 监控小米 MiMo Token Plan 使用量
- 支持显示“套餐积分”或“补偿积分”
- 鼠标提示中展示剩余、已用、总量、剩余百分比和已用百分比
- 支持插件命令菜单手动刷新
- 支持配置 Cookie、刷新间隔和主显示项
- 插件本身不依赖 MFC，使用 Win32 DLL 实现

## 运行环境

- Windows
- 支持插件系统的 TrafficMonitor
- 能访问小米 MiMo 平台的账号 Cookie

## 构建环境

- Visual Studio 2022 或更新版
- C++ 桌面开发工具
- Windows SDK

TrafficMonitorPlugins 原工程默认使用 `v143` 平台工具集。如果使用 Visual Studio 2026 构建，可以指定 `v145` 平台工具集。

## 构建方法

用 Visual Studio 打开 `TrafficMonitorPlugins.sln`，构建 `XiaomiQuota` 项目即可。

也可以使用命令行构建：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:XiaomiQuota /p:Configuration=Release /p:Platform=x64
```

Visual Studio 2026：

```powershell
MSBuild.exe TrafficMonitorPlugins.sln /t:XiaomiQuota /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```

Release 构建产物路径：

```text
bin\x64\Release\XiaomiQuota.dll
```

Debug 构建产物路径：

```text
bin\x64\Debug\XiaomiQuota.dll
```

## 安装方法

1. 构建 `XiaomiQuota.dll`。
2. 将 `XiaomiQuota.dll` 复制到 `TrafficMonitor.exe` 同级目录下的 `plugins` 文件夹中。
3. 重启 TrafficMonitor。
4. 在 TrafficMonitor 的显示设置中启用 `Xiaomi Quota` 显示项。
5. 打开插件设置，填写 Cookie。

## 配置说明

可以在 TrafficMonitor 中打开插件设置窗口，配置以下内容：

- `Cookie`：小米 MiMo 平台接口请求所需 Cookie
- `Refresh`：刷新间隔，单位为分钟
- `Display`：主界面显示“套餐积分”或“补偿积分”

配置文件会保存到：

```text
plugins\XiaomiQuota\XiaomiQuota.ini
```

配置文件示例：

```ini
[config]
cookie=your_cookie_here
refresh_interval_minutes=10
display_plan_index=0
```

`display_plan_index` 的含义：

- `0`：显示套餐积分
- `1`：显示补偿积分

## 接口说明

插件请求以下接口：

```http
GET https://platform.xiaomimimo.com/api/v1/tokenPlan/usage
Cookie: <your_cookie_here>
Accept: application/json
User-Agent: cc-switch/1.0
```

插件读取响应中的：

```text
data.usage.items
```

并匹配两个项目：

- `plan_total_token`：套餐积分
- `compensation_total_token`：补偿积分

每个项目会读取：

- `used`：已使用量
- `limit`：总量
- `percent`：接口提供的已用比例兜底值

剩余量计算方式：

```text
remaining = max(limit - used, 0)
```

显示值计算方式：

```text
display_value = value / 1000000 / 100
unit = 百M
```

## 显示效果

主显示项示例：

```text
MiMo 91%
```

鼠标提示示例：

```text
Xiaomi Quota
套餐积分: remaining 12.3百M, used 1.2百M, total 13.5百M, remaining 91%, used 9%
补偿积分: remaining 0.5百M, used 0百M, total 0.5百M, remaining 100%, used 0%
Updated: 2026-06-27 16:30:00
```

## Cookie 怎么填

打开插件设置，在 `Cookie` 输入框中粘贴完整 Cookie 字符串即可。也可以直接编辑配置文件：

```ini
[config]
cookie=your_cookie_here
```

不要带 `Cookie:` 这个请求头名称，只填后面的值。

Cookie 可能会过期。插件出现查询失败、返回未登录或额度不更新时，需要重新从浏览器获取新的 Cookie，并在插件设置或 `XiaomiQuota.ini` 中更新。

## 安全提醒

当前版本会将 Cookie 明文保存到 `XiaomiQuota.ini`。

请不要把自己的配置文件或 Cookie 提交到 GitHub。如果发布二进制文件，也不要附带包含个人 Cookie 的 `XiaomiQuota.ini`。

## 注意事项

本项目不是小米 MiMo 官方项目。平台接口、Cookie 有效期或返回结构发生变化时，插件解析逻辑可能需要同步更新。

## 许可证

请根据你的仓库开源计划选择合适的许可证。
