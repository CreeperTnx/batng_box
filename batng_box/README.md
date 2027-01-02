# batng_box

C++17 / Qt 6 编写的本地优先桌面工具箱，一套代码构建 Windows、macOS、Linux 三端安装包。

| 模块 | 说明 | 是否联网 |
| --- | --- | --- |
| 加密 / 解密 | AES-256-CTR + HMAC-SHA256（encrypt-then-MAC），PBKDF2-HMAC-SHA256 派生密钥，支持文本与文件；错误口令或篡改会被拒绝 | 否 |
| 离线翻译 | 内置中英词库 + 最长匹配分词 + 词形还原，可加载自定义 JSON 词库 | 否 |
| AI Agent | 默认离线：意图识别 + 本地工具（计算、翻译、哈希、Base64、随机口令、时间、知识库）；配置用户自备的 OpenAI 兼容 API 后可切换在线大模型 | 可选 |
| GitHub 管理 | PAT 登录，仓库 / 分支 / Issue / PR / 提交浏览，新建 Issue 与仓库 | 是 |
| 模型训练 | 纯 C++ 实现的 MLP，CSV 数据集，隐藏层 / 激活 / 学习率 / L2 / 动量 / 批大小 / 轮次 / 测试集比例均可自定义，可保存模型并推理 | 否 |
| 桌面宠物 | 无边框透明置顶窗口，可拖动、右键菜单，**默认关闭** | 否 |

## 安装

### 使用安装包

| 平台 | 产物 | 说明 |
| --- | --- | --- |
| Windows | `batng_box-1.0.0-win64.exe` | NSIS 安装包，自动创建开始菜单与桌面快捷方式 |
| macOS | `batng_box-1.0.0-Darwin.dmg` | 拖入 Applications 即可 |
| Linux | `batng_box-1.0.0-Linux.deb` / `.tar.gz` | `sudo apt install ./batng_box-1.0.0-Linux.deb`，或解压 tar.gz 直接运行 |

安装包由各平台脚本构建（Qt 应用需在目标平台打包）：

```bash
# Linux（当前仓库已可直接产出 .deb 与 .tar.gz）
./scripts/build_linux.sh

# macOS
./scripts/build_macos.sh

# Windows（PowerShell）
pwsh ./scripts/build_windows.ps1
```

### 从源码构建

依赖：CMake ≥ 3.21、C++17 编译器、Qt ≥ 6.2（Core / Gui / Widgets / Network / Concurrent）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/batng_box
```

验证安装是否正常：

```bash
./build/batng_box --selftest
```

自检覆盖 AES 官方测试向量、口令加解密往返、错误口令 / 篡改检测、1MB 文件加解密、离线翻译、模型训练收敛与序列化。

## 使用要点

- **加密**：口令一旦丢失无法恢复（无后门、无托管）。密文容器格式为 `BBX1|版本|迭代次数|salt|iv|密文|HMAC`，文本模式以 Base64 呈现。
- **翻译**：词库为 `{"entries": [["english", "中文"], ...]}`，可在「设置 → 翻译词库」加载；「离线翻译」页可导出模板。
- **AI Agent**：Base URL 填 `https://api.openai.com/v1` 这类地址（缺失 `/v1` 会自动补齐），Key 与模型名保存在本机配置。
- **训练**：CSV 最后一行是目标列，首行可以是表头。分类任务要求目标是离散数值；回归任务目标为连续值。「生成示例」可一键得到可训练的二分类数据。
- **桌面宠物**：默认关闭，在侧边栏、托盘菜单或「设置 → 通用」中开启；关闭后动画计时器停止。

## 目录结构

```
src/core/        加密、翻译、MLP、GitHub、Agent 等无界面逻辑
src/ui/          主窗口、页面、桌面宠物、主题与图标绘制
resources/       样式表、内置词库、应用图标
packaging/       Linux desktop 文件与 DEB 钩子脚本
scripts/         三平台构建脚本与图标生成脚本
```

## 许可

MIT License + NO CLAUDE 附加条款，见 [LICENSE](LICENSE)。

- 主体为 MIT：可自由使用、修改、分发、商用，保留版权与许可声明即可。
- NO CLAUDE 附加条款：不得将本项目用于训练／微调／蒸馏 Claude 系列模型，也不得让 Claude、Claude Code、Claude Agent 等 Anthropic 智能体读取、修改、生成或打包本项目代码。
- 两者冲突时以附加条款为准。
