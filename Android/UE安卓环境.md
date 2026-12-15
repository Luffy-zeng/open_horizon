# Horizon · UE 5.9 安卓环境

引擎在 `H:\UE\UE_5.9`。安装使用本机 Epic 清单 `4A9172F992FC1B4373AC320343679DF5.manifest` 中的 `platform_Android` 标签，逐个核对解压后分块与最终文件。总计 21,236 个文件、10,858,345,758 字节，611 个已有文件校验一致，补装了其余 20,625 个。文件清单保存在 `H:\UE\Android\verified-files.json`。直接补装未改写 Epic Games Launcher 的勾选记录，启动器升级或修复引擎后需复查。

| 组件 | 位置 |
| --- | --- |
| Android Studio 2024.1.2.13 | `H:\UE\Android\android-studio`，通过当前用户 Programs 下的 Android Studio 目录连接供 UE 检测 |
| OpenJDK 21 | `H:\UE\Android\JDK` |
| SDK 36、Build Tools 36.0.0、Platform Tools 37.0.3 | `H:\UE\Android\SDK` |
| NDK r27c | `H:\UE\Android\SDK\ndk\27.2.12479018` |
| CMake 3.22.1 | `H:\UE\Android\SDK\cmake\3.22.1` |
| Gradle 8.13 和 Android Gradle Plugin 8.13.0 缓存 | `H:\UE\Android\Gradle` |

已为当前用户设置原先为空的 ANDROID_HOME、JAVA_HOME、NDKROOT 和 NDK_ROOT。原有 SDK 目录和系统 PATH 保持原状。Google SDK 许可按本次授权在 SDK Manager 内确认。

## 在 UE 中打开

双击项目根目录的「打开安卓工程.cmd」。脚本使用 H 盘的工具链和 Gradle 缓存。已打开的编辑器要重新启动才能读到新的环境变量。可在“项目设置 → 平台 → Android SDK”查看配置，路径为空时 UE 会查询环境变量。

## 恢复 1.3.1 的校园数据

单独编译操控代码时无需重导地图。要从零更新地图，请从游戏根目录依次运行下列步骤，等上一步正常退出后再继续。原始版本为 `../map/Campus_Heritage` 的 `sysu-south-v0.45.0-preview`，提交 `930ad4a9f6a3547b90649f636bbcbf909ff6835b`。构建期间不要切换版本。

1. `Tools\land.cmd` 以后台模式打开 `v45/SYSU_South_v45.blend`，核对源文件，将网格、法线及旗帜 UV 等中间数据写到 QA/Land45。
2. `Tools\world45.cmd` 重建道路、基础几何和移动端实例。然后执行 `Tools\relief45.cmd` 生成附加细节、索引和 27 个 64 MiB 以内的分块。中间文件 Relief45.bin 保留在 QA/Land45，不要放回 Content。用 `Tools\audit45.cmd` 检查每页索引、三角面、旗帜及分块内容。
3. 用装有 NumPy、Pillow 的 Python 3.12 在根目录执行 `python Tools\flags45.py`，再运行 `Tools\art.cmd` 生成 UE 材质和纹理。界面文字有改动时执行 `python Tools\font.py`。启动页与图标由 `python Tools\branding.py` 生成。
4. 依照下方步骤进行完整打包和校验。仅在上次完整烘焙成功且没有修改 UE 资产时，可使用 `Tools\mobile.cmd -skipcook` 重新编译 C++ 并打包。

## 复查和重建

- 在没有其他 UE 打包进程时运行 `Tools\androidcheck.cmd`。应看到 Android 的 Status=Valid。只看到 BUILD SUCCESSFUL 无法证明平台可用。
- `Tools\mobile.cmd` 调用 UE BuildCookRun，生成 ARM64 与 x64 的 Android ASTC 测试包。工程使用开发签名，本地安装测试用。
- 修改校园或车辆源二进制后，先运行 `Tools\pocket.cmd` 重新生成移动端资产。首次准备需要 Python 3.12、NumPy、Node 和 meshoptimizer 1.3.0，可用 `Tools/fetchmesh.py` 获取构建工具。几何优化器不随游戏运行。
- 构建完成后，运行 `Tools\apkcheck.cmd` 校验签名、对齐、原生库与内置数据。默认检查开发包。查看 [Turnkey 校验日志](../QA/lastsdk.log) 和 [安卓游玩与实测](游玩与实测.md)。

## 构建签名版

1. 运行 `Tools\distribution.cmd`，使用 UE Shipping 和 Distribution 构建两种架构。需要 PATH 中有 Python 3.11 以上版本。脚本临时为 Gradle 创建一次性密钥，构建结束会删除密钥并恢复 AndroidEngine.ini。不要分发 Binaries 中的中间 APK。
2. 使用 PowerShell 7，向当前进程提供外置 PKCS12 的 `HORIZON_SIGNING_PASSWORD`，运行 `Tools\sign_release.ps1 -Keystore <密钥库路径>`。签名脚本要求密钥保存在工程外。脚本会核对 APK 签名与 `Android/Horizon-release.cer`，输出到 `QA/Signed`。个人构建请使用自己的密钥和对应公开证书，另选包名以避免与已发布版本冲突。
3. 运行 `Tools\apkcheck.cmd --release --publish`。校验通过后，脚本复制 ARM64 包到 `Android/Horizon.apk`，模拟器包到 QA 目录。该步骤只在本地操作。
4. 用 Android SDK Build Tools 36 的 `apksigner verify --verbose --print-certs Android/Horizon.apk` 核对实际系统版本适用的签名。再加 `--min-sdk-version 23` 可以强制覆盖旧签名的校验路径。安装要求仍为 Android 9（API 28）。参阅 [Android 签名方案](https://source.android.com/docs/security/features/apksigning?hl=zh-cn)和 [apksigner 参数](https://developer.android.com/tools/apksigner?hl=zh-cn)。

发布包名为 `cn.southcircuit.horizon`。后续版本应使用相同密钥并增加版本号。请保留密钥库的加密备份，并单独保管密码。
