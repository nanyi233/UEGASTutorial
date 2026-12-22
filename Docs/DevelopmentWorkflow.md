# 开发与验证工作流（Development Workflow）

本项目采用严格可复现的 8 阶段闭环流程推进每个 Demo（Demo01 → Demo08）。

## 1. 环境基线

- **Unreal Engine 版本**：UE 5.8.4（`E:\UE_5.8`）
- **编译工具链**：Visual Studio 2022 / MSVC + UE 5.8 内置 DotNet / `UnrealBuildTool`
- **构建配置**：`BuildSettingsVersion.V7`、`EngineIncludeOrderVersion.Unreal5_8`
- **资产生成方式**：`UnrealEditor-Cmd.exe -ExecutePythonScript=<Demo>/Scripts/GenerateAssets.py`
- **运行时验证方式**：`UnrealEditor-Cmd.exe <Demo>.uproject -ExecCmds="Automation RunTests UEGASTutorial.<Demo>; Quit"`

## 2. 单 Demo 8 阶段标准循环

```mermaid
flowchart LR
    A["A. 技术规划<br/>玩法+GAS边界"] --> B["B. 工程骨架<br/>uproject+Config+Tags"]
    B --> C["C. 核心玩法<br/>角色/敌人/胜负循环"]
    C --> D["D. GAS 系统<br/>ASC/AS/GA/GE/GC"]
    D --> E["E. UI 与反馈<br/>HUD/受击/结束界面"]
    E --> F["F. 编译与验证<br/>UBT+资产生成+AutomationTest"]
    F --> G["G. 教学文档<br/>20节README+3张图"]
    G --> H["H. 验收与提交<br/>更新看板+Git Commit"]
```

## 3. 常用命令参考（Windows PowerShell）

### 编译指定 Demo（Editor Target）
```powershell
& "E:\UE_5.8\Engine\Build\BatchFiles\Build.bat" Demo01_BasicCombatEditor Win64 Development -Project="e:\Dev\UEGASTutorial\Demo01_BasicCombat\Demo01_BasicCombat.uproject" -WaitMutex -FromMsBuild
```

### 运行 UE 5.8 编辑器 Python 脚本生成地图与资产
```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo01_BasicCombat\Demo01_BasicCombat.uproject" -ExecutePythonScript="e:\Dev\UEGASTutorial\Demo01_BasicCombat\Scripts\GenerateAssets.py" -unattended -nop4 -nosplash -NullRHI
```

### 运行 UE 5.8 引擎内 Automation Test
```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo01_BasicCombat\Demo01_BasicCombat.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo01; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty" -ReportExportPath="e:\Dev\UEGASTutorial\Demo01_BasicCombat\Saved\TestReports"
```

## 4. 严格区分完成状态

所有进度与验证报告严格区分以下四个级别，绝不混为一谈：
1. **代码实现完成**：C++、Config、脚本编写完成
2. **编译通过**：`UnrealBuildTool` 编译 Editor Target 退出码 0
3. **编辑器加载与资产生成通过**：`UnrealEditor-Cmd.exe` 成功加载模块并生成保存 `.umap` / `.uasset`
4. **玩法与 GAS 验证通过**：UE 5.8 运行时 Automation Test 加载关卡、激活真实 GA/GE/Attribute/Tag/胜负循环全部 PASS（联机 Demo07 额外执行真实 Server + Client 网络连接与复制验证）
