# Horizon

## [⬇ 安卓手机下载 Horizon.apk](https://github.com/luffyzfy/open_horizon/releases/download/v1.3.2/Horizon.apk)

**1.3.2 氮气更新 · 992 MB · ARM64 · Android 9 及以上**

点击上面的链接直接下载安装包。下载完成后在手机的「下载」文件夹打开 `Horizon.apk`。请确认安装界面显示 **1.3.2**。地图和音乐已内置，无需另装数据包或证书。

**已装 1.3.1 可以直接覆盖更新，无需卸载。** 1.2、1.3 的调试版仍可独立保留，存档分开。手机如果提示无法识别备案信息，请参阅[安装说明与证书核验](Android/游玩与实测.md#安装与证书)。

[下载完整 UE 工程（ZIP，约 1.27 GB）](https://github.com/luffyzfy/open_horizon/releases/download/v1.3.2/Horizon-1.3.2-UE.zip) · [SHA-256 校验清单](https://github.com/luffyzfy/open_horizon/releases/download/v1.3.2/SHA256SUMS.txt) · [版本说明](https://github.com/luffyzfy/open_horizon/releases/tag/v1.3.2)

## 氮气怎么蓄

按住**油门**，前进到 8 km/h 就开始充能。沿路平稳行驶 2 秒后有加成，漂移更快。两辆车从南门直行约 6 秒就能蓄满。停车、刹车和碰撞不会扣掉已经蓄到的氮气。

- **加速**时按住「氮气」，松手停止消耗。耗尽后如果还按着，车辆继续充能，松开再按即可重新加速。
- **飞行**仅限 Roadster。看到绿色的 100% 后点「飞行」，一次消耗整槽。

[查看实测记录](Android/游玩与实测.md#实测记录)

## 驾驶与操控

在中山大学南校园开车。车库可选宝马 M4 GT4 EVO 或 Roadster，进入校园后可以自由驾驶，也能从地图选择八条路线。车库右下角的「南草坪 / V45」可查看铜像和双旗，再直接驶入附近的林荫道。

![南草坪旁的林荫道](Android/Horizon实测/05-林荫道.png)

左手沿方向盘外圈转动，或按住轮心左右平推。右手控制油门和刹车。默认高清，暂停菜单可以切换画质。遇到触点偏移时，车库左下角提供四点校准。

[游玩与模拟器实测](Android/游玩与实测.md) · [方向盘布局](Android/Horizon实测/06-触控.png) · [南草坪全景](Android/Horizon实测/02-南草坪.png) · [雨天比赛](Android/Horizon实测/07-雨中比赛.png)

## 打开完整 UE 工程

下载 [Horizon-1.3.2-UE.zip](https://github.com/luffyzfy/open_horizon/releases/download/v1.3.2/Horizon-1.3.2-UE.zip) 并解压。进入 `Horizon` 目录，使用 UE 5.9 打开 `South.uproject`。按提示编译 C++ 模块后点击播放。项目从引擎 Entry 关卡启动，校园和车辆在运行时装载。完整包已经包含 130 个资源文件，无需重新导出地图或车辆。

发布版应用标识为 `cn.southcircuit.horizon`。若使用 Git 克隆，仓库里包含源码、配置、材质、测试和资源清单。大型几何与音频在同版本的完整工程包内。安装 Python 3.11 以上版本，在仓库根目录运行下列命令即可补齐资源。使用 `--download` 时需先登录有仓库访问权限的 GitHub CLI。

```powershell
python Tools/project_content.py --download
```

已有完整工程包时，可以指定本地文件。无参数执行只校验，不下载。

```powershell
python Tools/project_content.py --archive ..\Horizon-1.3.2-UE.zip
python Tools/project_content.py
```

### 编译 Android

准备 UE 5.9 的 Android 平台组件、Visual Studio 2022 C++ 工具链、Android SDK 36、NDK r27c 和 JDK 21，按本机安装位置设置 UE 的 Android SDK 路径。在工程根目录用 PowerShell 执行，将第一行替换为本机引擎的安装目录。

```powershell
$UE = 'H:\UE\UE_5.9'
& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$PWD\South.uproject" -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -compressed -skipiostore -package -archive "-archivedirectory=$PWD\Saved\Mobile" -unattended -nop4 -utf8output
```

上述命令生成调试包 `Binaries/Android/South-arm64.apk`，包名为 `cn.southcircuit.campus`。模拟器使用 x64 版本。发布包使用独立证书和 Shipping 配置，详见[构建签名版](Android/UE安卓环境.md#构建签名版)。仓库仅保存[公开证书](Android/Horizon-release.cer)，私钥留在发布机。

### 工程内容

| 位置 | 内容 |
| --- | --- |
| `Source/South` | 驾驶、赛事、地图加载、天气、触控、HUD 和自动化检查 |
| `Config`、`Build/Android/res` | 平台配置、图标和启动页 |
| `Content/Art` | UE 材质、环境与纹理 |
| `Content/Drive`、`Content/Pocket` | 完整包中的道路、车辆、植被、雕刻、音频、字形和移动端资源 |
| `Tools` | 构建、导出、校验和模拟器测试脚本 |
| `QA` | 发布时的校验记录和安卓双指输入测试源码 |

校园的原始版本为 `sysu-south-v0.45.0-preview`，提交 `930ad4a9f6a3547b90649f636bbcbf909ff6835b`。[几何记录](QA/geometry45.json)包含源文件标识和各层数据量。项目使用导入后的游戏资源。独立的 Blender 地图、车辆设计源工程、引擎和 SDK 不随游戏发布。只有重新生成资源才需要相应的上游源文件。

[原开发机工具链与重新导出步骤](Android/UE安卓环境.md)记录了本地路径。部分 `Tools/*.cmd` 和测试脚本也使用这些路径，在其他机器上使用前需调整。
