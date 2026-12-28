# DD HID 驱动版本说明

本目录原先附带的是旧版 ddhid60400。它的驱动初始化在部分较新的 Windows 11 环境中可能失败。

## 当前支持的 DLL / 服务配对

程序按以下顺序识别已安装并正在运行的 DD HID 驱动：

| HID DLL（放在本目录根部） | Windows 驱动服务 |
| --- | --- |
| hid.72000.dll | ddhid72000 |
| ddhid.63340.dll | ddhid63340 |
| ddhid60400.dll | ddhid60400（旧版） |

新版 DD 包的 DLL 与 SYS/INF/CAT 必须使用同一个版本。公开的 7xxxx HID 包采用 hid.72000.dll，并与 hid.drv 目录中的 ddhid72000 驱动配套。不要把新版 DLL 与旧版 60400 SYS/INF/CAT 混用。

## 使用新版 7xxxx HID 包

1. 从 DD 作者的官方仓库下载 hid.7xxxx.7z：
   https://github.com/ddxoft/master/blob/master/hid.7xxxx.7z
2. 用 7-Zip 解压，并只选择 HID 版本，不要混用 Simple 版本。
3. 按新版压缩包自带的安装说明/安装程序安装其配套 HID 驱动。不要用本目录的旧版安装驱动 BAT 安装 60400。
4. 将新版包里的 hid.72000.dll 原样复制到 AdventureAssistant.exe 同级的 hid_driver 文件夹根目录。
5. 确认 Windows 服务 ddhid72000 处于 RUNNING 后，再启动新版编译的 AdventureAssistant。

旧版 BAT 仍保留用于 60400 回退；当本目录检测到 hid.72000.dll 时，它会拒绝误装旧版驱动。

## 重要说明

- 不要重命名或编辑 .sys、.inf、.cat 文件；这些文件必须保持官方配套关系和签名。
- 不要关闭 Windows 内存完整性、驱动签名强制或安全启动来强行加载驱动。
- 本项目只适配 DLL/服务识别，不修改或重新签名 DD 的内核驱动二进制文件。
- DD 免费版加载时需要联网验证，具体使用限制以 DD 作者的官方说明为准。
