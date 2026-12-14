# ncmdump 开发指南

## 模块边界

| 目录 | 职责 |
| --- | --- |
| `src/core` | 读取 NCM 容器，解析 JSON，协调音频输出和 TagLib 写入 |
| `src/crypto` | AES、Base64 和循环密钥流，按音频偏移处理数据块 |
| `src/io` | UTF-8 路径转换和同一文件系统内的临时文件替换 |
| `src/cli`、`src/platform` | 命令行、遍历、错误提示、删除策略和 Windows 宽字符入口 |
| `src/gui` | KerneTile 文件选择、列表与进度绑定、后台转换及 UI 线程调度 |
| `src/dll`、`include/ncmdump` | Windows C ABI 实现和公开头文件 |

CLI、GUI 和 DLL 静态链接内部的 `ncmdump_core`。核心使用文件系统路径、按值保存的元数据和自动释放的流。读取容器时逐项检查剩余长度，单个读入内存的字段上限为 64 MiB，音频按 32 KiB 分块处理。对外的 C 函数捕获 C++ 异常。

CLI 在一次临时写入中完成解密和标签保存，关闭文件后才替换目标。DLL 的调用者可以在 `Dump` 后立即读取音频，`FixMetadata` 另建副本再提交。临时文件留在目标目录所在文件系统，不需要跨卷移动。进程被强制终止时可能残留 `.ncmdump-*` 目录。

## 本地回归

使用 [README 中的构建命令](../README.md#编译与测试) 运行 CTest。测试在构建目录使用样本副本，勿直接对仓库中的原样本执行 `-m`。

- `core` 检查现有 FLAC 的音频长度、封面、中文标题和歌手，覆盖缺失字段、损坏长度、短读、标签失败，以及合成 MPEG 帧跨块转换。样本派生用例依赖当前 `test/test.ncm` 的字段偏移，替换样本时需同步更新。
- `cli` 检查参数、批处理、UTF-8 递归路径、覆盖、源文件删除和替换失败后的清理。
- `dll` 在 Windows 检查四个导出函数、空句柄、中文及表情路径和分步输出。Windows CI 另编译 C# 示例并对比 CLI 与 DLL 结果。

- `gui` 在启用图形界面后使用 KerneTile 的无窗口后端和模拟对话框，检查重复导入、中文路径、指定输出目录、成功与失败并存、跳过同名目标和源文件保留。

## 依赖与 Homebrew

普通构建使用已安装的 CMake 包。Windows 预设和发布构建通过工具链选择 vcpkg。升级清单的 `builtin-baseline` 时同步更新发布工作流中 vcpkg 的检出版本。

升级 [Homebrew 配方](https://github.com/Homebrew/homebrew-core/blob/HEAD/Formula/n/ncmdump.rb) 时，保留现有 CMake 配置、安装及样本转换测试，声明以下依赖。配方无需指定预设、vcpkg 或自动下载依赖。

```ruby
depends_on "cmake" => :build
depends_on "cxxopts" => :build
depends_on "nlohmann-json" => :build
depends_on "taglib"
```

## 版本和发布

普通构建默认读取 `vcpkg.json` 的版本。发布时保留 Git 标签的 `v` 前缀，去掉前缀后将版本号传入 `NCMDUMP_VERSION`，不依赖 Git 历史。可以用 `cmake -S . -B build/rc "-DNCMDUMP_VERSION=2.0.0-rc.1"` 在本地验证版本覆盖。

[CI](../.github/workflows/ci.yml) 检查 main、dev 推送和拉取请求，支持手动运行。[发布工作流](../.github/workflows/release.yml) 仅对符合以下格式的标签构建发布包，其他标签不发布。

| 标签示例 | 结果 |
| --- | --- |
| `v2.0.0` | 正式 Release |
| `v2.0.0-alpha.1`、`v2.0.0-beta.2`、`v2.0.0-rc.1` | Pre-release，不更新 Latest |
| `2.0.0`、`2.0`、`test` | 忽略 |

在打标签前，将本版面向用户的更新说明提交到 `docs/releases/<完整标签>.md`，例如 [v2.0.0.md](releases/v2.0.0.md)。发布页先展示对应文件，再附上 GitHub 自动生成的说明。缺少该文件时只使用自动说明。预发布使用独立文件，例如 `v2.0.0-rc.1.md`。

在推送标签前确认对应提交已通过 CI。推送会自动公开发布，无需手工点击确认。Windows、Linux、macOS 各覆盖 x64 和 ARM64。每个目标独立打包 CLI 和 GUI，同一版本共 12 个压缩包。

- `ncmdump-cli-2.0.0-windows-x64.zip` 包含命令行程序和 DLL。
- `ncmdump-gui-2.0.0-windows-x64.zip` 包含独立图形程序。
- Linux 和 macOS 使用同一命名规则和 `.tar.gz` 格式。macOS 图形包包含应用程序包。Linux 图形包使用系统桌面库和文件选择工具。

每个任务运行 CTest 并解包检查架构、版本和实际转换。所有任务成功后，发布任务检查全部 12 个压缩包，生成 `SHA256SUMS` 和 GitHub 发布说明。仅发布任务需要 `contents: write`。发布流程不会更新 Homebrew 配方。
