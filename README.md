# LtsTrainer

> 联想教学系统（Lenovo teaching system / NeiCloud）学生端助手
>
> 基于开源项目 [JiYuTrainer](https://github.com/imengyu/JiYuTrainer) 改造，保留其界面与使用方式，目标从极域电子教室切换为联想教学系统。

## 声明

- 本项目仅供**学习、研究**，请在**已授权的实验环境**中使用。
- 请勿用于违反法律、校规或单位规定的行为；使用后果由使用者自行承担。
- 本项目沿用上游 MIT 许可，二次分发请保留原作者署名（见文末）。

## 功能

- **广播窗口化**：教师演示窗口变为普通窗口（有标题栏、可移动缩放、不置顶、光标正常）。
- **黑屏解除**：自动结束黑屏安静进程并隐藏其窗口。
- **键鼠解锁**：解除键盘锁进程与鼠标底层钩子，锁定状态下依然有效。
- **网络限制拦截**：阻止学生端下发网络过滤，正常上网不受影响。
- **防被清场**：以管理员权限运行，避免被"程序使用限制"批量结束。
- **自动提权**：普通方式启动时会自动请求管理员权限。
- 保留原项目的托盘图标、快捷键、日志窗口、配置界面等能力。

## 使用

1. 运行 `Release\LtsTrainer.exe`（单文件分发，所需模块已内置于 exe，首次运行自动释放）。
2. 弹出 UAC 时选择"是"（程序需要管理员权限才能注入与解锁）。
3. **建议先启动本工具，再启动学生端**；若学生端已在锁定/黑屏状态，后启动也能自动解除。
4. 运行后在 exe 同目录生成 `LtsTrainer.ini`（配置）与 `LtsTrainer.log`（日志，关闭程序后写入完整）。
5. 本工具使用独立的单实例互斥量（`LtsTrainerMutex`）与窗口类名，可与 JiYuTrainer 同时运行，分别控制联想和极域学生端。
6. 默认快捷键：`Ctrl+Alt+L` 显示/隐藏主窗口，`Ctrl+Alt+Shift+L` 紧急全屏（可在“高级配置”中修改）。

常用命令行参数：

```
LtsTrainer.exe -config        打开高级配置
LtsTrainer.exe -hidden        静默启动
LtsTrainer.exe -killst        直接结束学生端进程
LtsTrainer.exe -bugreport     生成问题反馈信息
```

> 提示：更新版本后请先删除旧的 `LtsTrainerHooks.dll`（程序仅在文件不存在时释放模块）。

## 开发

### 工程结构

| 工程 | 说明 |
| --- | --- |
| `JiYuTrainer` | 主程序：目标定位、注入、窗口与进程处理 |
| `JiYuTrainerHooks` | 注入模块：在目标进程内做窗口接管与解锁 |
| `JiYuTrainerUI` | 界面 |
| `JiYuTrainerUpdater` | 更新器（上游遗留，默认不启用） |
| `JiYuTrainerDriver` | 旧版内核驱动，仅 32 位系统可用，非必需 |

### 编译

- Visual Studio 2019（或 2022 + **v142** 工具集），安装"使用 C++ 的桌面开发"
- Windows 10 SDK
- 配置 **Release / x86**（目标学生端为 32 位）

```
msbuild JiYuTrainer.sln /t:JiYuTrainer /p:Configuration=Release /p:Platform=x86 /m
```

产物：`Release\LtsTrainer.exe` + `Release\LtsTrainerHooks.dll`。

**构建前置（干净克隆即可编译）**

| 项 | 说明 |
| --- | --- |
| `Release/sciter.lib` | x86 导入库，只导出 `SciterAPI` 一个符号，**已随仓库提供**。缺失会让 UI 工程 LNK1104。若需重建：`dumpbin /exports sciter.dll` + `lib /def:sciter.def /machine:x86 /out:Release/sciter.lib` |
| `JiYuTrainerDriver` | 工程保留，但**不参与默认构建**（`.sln` 中已摘掉 `Build.0`）。它需要 WDK 8.1 + 签名，只在 32 位系统下有意义，非必需 |
| `thirdparty/duilib` | 上游没有、本分支也不使用，源码零引用；保持原样，不与任何工程链接 |

**代码分区约定**

- 无标记的代码 = 上游极域实现，尽量保持原样，便于与上游比对。
- `// [Lenovo]` = 联想适配：目标定位、注入对象、窗口判定、键鼠解锁、网络限制拦截。
- 联想新增的常量集中在 `TrainerWorker.cpp` 与 `JiYuTrainerHooks.cpp` 顶部的 `LTS_*` 宏，数值与改造前一致。
- 联想新增的函数以 `Lts` 前缀命名（`LtsClearWfpFilters`、`LtsKillHelperProcesses`、`LtsIsMultiRenderWindow`），上游函数名一律不改。


### 文件编码约定

| 文件 | 编码 |
| --- | --- |
| `JiYuTrainerHooks\JiYuTrainerHooks.cpp` | UTF-8 带 BOM |
| 其余 `.cpp` / `.h` / `.html` | GBK |
| `.rc` 资源文件 | UTF-16LE 带 BOM |

用编辑器保存时请保持原编码，否则中文会损坏并导致编译报错。

## 已知限制

- **防监控尚未适配联想**：界面中的「允许教师监视你的电脑」及其实现在自上游（假桌面、拦截 GDI 与 JPEG 编码），只注入 `Student.exe` / `MultiRender.exe` / `Multi.exe`，未覆盖 `ScreenSender` 等屏幕采集进程，也未拦截 DXGI 桌面复制，因此对联想是否有效**未经实测**。当前默认允许监控（即不启用防监控）。
- **网络限制解除为尽力而为**：启动时及之后每约 10 秒清理一次厂商 WFP 过滤器并尝试停止 `Inspect` 服务。若厂商对象命名不在匹配名单内，日志 `[NetGuard]` 会显示 `filters removed=0`，此时仍可能处于受限状态。
- **广播窗口化依赖识别规则**：按窗口类名（`MultiRenderWindowClass`）与标题匹配，联想客户端改版后可能失效。

## 许可

[MIT License](LICENSE)

- 上游项目：[imengyu/JiYuTrainer](https://github.com/imengyu/JiYuTrainer)
- 感谢上游作者「快乐的梦鱼」及所有贡献者。
