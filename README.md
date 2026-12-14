# ncmdump

使用本程序可将下载的网易云音乐缓存文件（ncm）转换为 mp3 或 flac 格式

**[v2.0.0 更新日志](docs/releases/v2.0.0.md)** · 新增跨平台桌面版，使用 C++20 重构转换核心，保留命令行参数和 Windows DLL 接口。

## 简介

该版本为最早的 C++ 版本，也是作者开发的市面上第一个支持 ncm 转换的程序

源码复刻自 anonymous5l/ncmdump (2021年10月6日，原作者已经删库)

感谢前辈的付出！此版本做了全操作系统下的的跨平台编译移植，修复了一些内存溢出的问题。

1.3.0 版本更新说明：因为之前有较多 Issue 反馈无法解密带有特殊字符的文件名，例如中文、日文、韩文或者是表情符号等，在1.3.0以及之后的版本彻底修复了这个问题，所有的 UTF-8 字符都可以正常解密。并且还自带了 dll 的构建，可以供其他应用程序（C#、Python、Java等）调用。

## 使用

注意：网易云音乐 3.0 之后的某些版本，下载的 ncm 文件会出现不内置歌曲专辑的封面图片的情况，所需的封面图数据需要从网络获取，介于在一个小工具中嵌入庞大网络库的非必要性，可以移步我的另一个仓库 [ncmdump-go](https://git.taurusxin.com/taurusxin/ncmdump-go) 或者使用基于此项目开发的可视化 GUI 程序 [ncmdump-gui](https://git.taurusxin.com/taurusxin/ncmdump-gui)，其中后者基于前者，均完全使用 Golang 重写，并支持自动从元数据读取封面信息后从网络获取封面图并嵌入到目标音乐文件。

### 图形界面

![ncmdump-gui](assets/screenshots/ncmdump-gui.png)

在 [Releases](https://github.com/taurusxin/ncmdump/releases) 选择对应系统和架构的 `ncmdump-gui-*`，解压后启动 `ncmdump-gui`。GUI 可独立运行。Linux 桌面需要 Pango、X11 或 Wayland，并安装 Zenity 或 KDialog 以选择文件。

1. 点击「添加文件」或「浏览文件」，可一次选中多个 NCM 文件。
2. 点击「选择目录」指定输出位置。点击「与源文件相同」可恢复默认设置，分别导出到各源文件所在目录。
3. 点击「开始转换」。绿色表示成功，橙色表示已跳过同名文件或导出时缺少标签、封面，红色表示转换失败。GUI 始终保留源文件。

### 命令行工具

从 [Release](https://github.com/taurusxin/ncmdump/releases) 下载对应系统的 `ncmdump-cli-*` 压缩包，Windows 版本同时包含 DLL。

使用 `-h` 或 `--help` 参数来打印帮助

```shell
ncmdump -h
```

使用 `-v` 或 `--version` 参数来打印版本信息

```shell
ncmdump -v
```

处理单个或多个文件

```shell
ncmdump 1.ncm 2.ncm...
```

使用 `-d` 参数来指定一个文件夹，对文件夹下的所有以 ncm 为扩展名的文件进行批量处理

```shell
ncmdump -d source_dir
```

使用 `-r` 配合 `-d` 参数来递归处理文件夹下的所有以 ncm 为扩展名的文件

```shell
ncmdump -d source_dir -r
```

使用 `-m` 参数来删除源文件若正确处理

```shell
ncmdump -m
```

使用 `-o` 参数来指定输出目录，将转换后的文件输出到指定目录，该参数支持与 `-r` 参数一起使用

```shell
# 处理单个或多个文件并输出到指定目录
ncmdump 1.ncm 2.ncm -o output_dir

# 处理文件夹下的所有以 ncm 为扩展名并输出到指定目录，不包含子文件夹
ncmdump -d source_dir -o output_dir

# 递归处理文件夹并输出到指定目录，并保留目录结构
ncmdump -d source_dir -o output_dir -r
```

### 转换与文件安全

CLI 先在输出目录下创建临时目录，写完音频、标签和封面后再替换同名目标。请确保目录可写且有足够空间。使用 `-m` 时，只有替换成功后才删除源文件。删除失败时，已生成的目标文件仍然保留。

文件没有附带元数据或封面时会显示 `[Warn]` 并继续，成功后仍会执行 `-m`。发现容器字段损坏、读写报错、标签保存或替换失败时，保留源文件和原目标文件。程序检查文件结构和处理结果，不会解码校验每个音频帧。重要文件建议先备份。

命令行保持原有批处理行为。参数或目录错误返回 1。单个文件失败会输出错误并继续处理其余文件，进程最终可能返回 0。脚本应检查每个文件的输出和错误信息。

### 动态库接口

Windows 发布包里的两个 EXE 都不需要 `libncmdump.dll`。其他程序可使用与进程架构匹配的动态库。公开头文件见 [libncmdump.h](include/ncmdump/libncmdump.h)，示例见 [C# 调用](example/csharp)。路径以 UTF-8 编码并以零字节结尾。

1. `CreateNeteaseCrypt(path)` 创建句柄，失败返回空指针。
2. `Dump(handle, folder)` 写出音频，空字符串表示原目录。成功返回 0，失败返回 1。目标目录需要已存在。
3. `FixMetadata(handle)` 在临时副本上补写标签和封面，成功后替换音频。原有接口返回 `void`，无法返回错误码。失败时保留上一步的输出。
4. `DestroyNeteaseCrypt(handle)` 释放句柄，同一句柄只能销毁一次。

#### Linux 和 macOS 安装动态库

安装下方构建依赖后，启用 `NCMDUMP_BUILD_SHARED`。默认仅 Windows 开启该选项。

```sh
cmake -S . -B build/shared -DCMAKE_BUILD_TYPE=Release -DNCMDUMP_BUILD_SHARED=ON
cmake --build build/shared --parallel
cmake --install build/shared
```

使用 Unix Makefiles 时也可执行 `make -C build/shared install`。安装后在源码中写 `#include <ncmdump>`，链接时使用 `-lncmdump`。Linux 对应 `libncmdump.so`，macOS 对应 `libncmdump.dylib`。如果安装前缀不在编译器或动态加载器的搜索路径中，需指定头文件、库目录和运行时搜索路径。参考 [最小调用示例](tests/installed.cpp)。

## 编译与测试

需要支持 C++20 的编译器、CMake 3.21 或更高版本、TagLib 2、nlohmann/json、cxxopts 3。静态 TagLib 若启用了 zlib，也需安装对应开发包。默认配置通过 CMake 查找已安装的依赖，不启用 vcpkg 或自动下载第三方源码。

### macOS 和 Linux

macOS 使用 `brew install cmake taglib nlohmann-json cxxopts`。Linux 可使用发行版提供的开发包。若只有 TagLib 1.x，可参考 [Linux CI](.github/workflows/ci.yml) 安装 TagLib 2，或使用下方 vcpkg 预设。

```sh
cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
cmake --install build/release --prefix ./stage
```

也可以直接运行 `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`、`cmake --build build` 和 `cmake --install build --prefix ./stage`。非标准安装路径可通过 `CMAKE_PREFIX_PATH` 指定。

### Windows 和可选的 vcpkg 构建

安装 Visual Studio 的 C++ 桌面开发工具。将 `VCPKG_ROOT` 指向已初始化的 [vcpkg](https://github.com/microsoft/vcpkg) 根目录。首次配置需要获取清单中的依赖。

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
ctest --preset windows-release
cmake --install build/windows-release --config Release --prefix stage
```

Windows x64 预设使用静态运行库，调试构建可将上述预设替换为 `windows-debug`，安装配置改为 `Debug`。跨平台工具链可用 `vcpkg-release` 预设，通过配置参数 `-DVCPKG_TARGET_TRIPLET=...` 指定目标。

### 可选的 GUI 构建

默认只构建 CLI 和 Windows DLL。按 [KerneTile 官方集成指南](https://github.com/Laster-dev/KerneTile/blob/0e74a26575345ff27dade3d0866d87822111d0c2/docs/get-started/installation.md) 使用 CMake FetchContent。开启 GUI 时首次配置会下载固定版本的源码并验证 SHA-256。离线构建可通过 `-DFETCHCONTENT_SOURCE_DIR_KERNETILE=...` 指定完整源码目录。

```sh
# 系统依赖，macOS 或 Linux
cmake --preset release -DNCMDUMP_BUILD_GUI=ON
cmake --build --preset release --parallel
ctest --preset release

# Windows x64，已设置 VCPKG_ROOT
cmake --preset windows-release -DNCMDUMP_BUILD_GUI=ON
cmake --build --preset windows-release
ctest --preset windows-release
```

Linux 构建依赖见 [CI 工作流](.github/workflows/ci.yml)。Windows 可执行文件在 `build/windows-release/src/gui/Release/`，macOS 生成 `ncmdump-gui.app`。切回纯命令行构建时显式设置 `-DNCMDUMP_BUILD_GUI=OFF`。

## 开发与发布

代码结构、兼容测试、Homebrew 配方和发布流程详见 [开发指南](docs/development.md)。
