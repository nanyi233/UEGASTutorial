# 项目实施计划（Project Plan）

## 1. 项目目标

在 GitHub 仓库 `https://github.com/nanyi233/UEGASTutorial` 上构建一套完整的 **Unreal Engine 5.8.4 GAS 系统性学习教程**，包含 **8 个难度递进、玩法完整、独立可编译、独立可运行、具备自动化测试验证和 20 节教学文档的 UE 5.8 C++ 工程**。

## 2. 环境基线（已实测确认）

| 项目 | 实测结果 |
|------|----------|
| 目标仓库 | `https://github.com/nanyi233/UEGASTutorial`（本地路径 `e:\Dev\UEGASTutorial`，分支 `master`） |
| 已有内容 | 根目录存在 UE 5.3 `MyProject3.uproject`、`Source/MyProject3`、`Content/`（403.5MB）—— **完整保留不覆盖** |
| 选定引擎 | **Unreal Engine 5.8.4**（`E:\UE_5.8`，已确认 UBT / Editor / EditorCmd / GameplayAbilities / PythonScriptPlugin 完整可用） |
| 编译器 | Visual Studio 2022 Community MSVC + Windows 10 SDK |
| 磁盘空间 | `E:` 盘剩余 2,308 GB |
| GitHub 推送权限 | `git push --dry-run origin master` 退出码 0（Git Credential Manager 已就绪） |

## 3. 里程碑排期

| 里程碑 | 交付物 | 核心验收标准 |
|--------|--------|--------------|
| **M0：规划与基础文档** | `.gitignore`、`LICENSE`、`README.md`、`Docs/*`（9 份管理与架构文档） | 文档齐全、规划清晰、Git 提交干净 |
| **M1：Demo01_BasicCombat** | 独立 UE 5.8 工程 + 近战基础战斗玩法 + AutomationTest + 20 节教学 README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M2：Demo02_AbilityCostCooldown** | 独立 UE 5.8 工程 + 4 技能 Cost/Cooldown/Tag/Cancel 战斗 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M3：Demo03_BuffDebuff** | 独立 UE 5.8 工程 + 持续/周期/堆叠/护盾/免疫/净化/Cue 战斗 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M4：Demo04_RPGProgression** | 独立 UE 5.8 工程 + ExecCalc/MMC/XP/Level 成长循环 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M5：Demo05_ComboCombat** | 独立 UE 5.8 工程 + 3段连招/窗口/输入缓存/取消/打断 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M6：Demo06_ElementalCombat** | 独立 UE 5.8 工程 + TargetData/Custom Context/多目标元素反应 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M7：Demo07_MultiplayerCombat** | 独立 UE 5.8 工程 + PlayerState ASC/Prediction/权威伤害/联机对战 + 真实双实例验证 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试 & 双实例联机验证 + Git Commit |
| **M8：Demo08_AdvancedGameplay** | 独立 UE 5.8 工程 + 数据驱动 3 阶段 Boss 战 ARPG 框架 + 测试 + README | UBT 编译 0 错 + 资产生成成功 + 自动化测试全 PASS + Git Commit |
| **M9：总验收与 GitHub 发布** | 根目录 README 汇总、VerificationReport 终版、仓库敏感信息与体积检查、`git push origin master` | 全部 8 Demo 验收通过并成功推送至 GitHub |
