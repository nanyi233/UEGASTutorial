# UEGASTutorial — Unreal Engine 5.8 GAS 系统性实战教程（8 个完整玩法 Demo）

> 一个面向 Unreal Engine 开发者的 **Gameplay Ability System（GAS）系统性学习项目**。
> 通过 **8 个独立、完整、难度递进、可编译、可运行、带自动化验收测试的 UE 5.8 C++ 工程**，由浅入深掌握 GAS 核心机制、架构设计与多人联机实战。

---

## 项目特色

- **基于 Unreal Engine 5.8.4 现代 GAS API**：全面采用 `BuildSettingsVersion.V7`、`Unreal5_8`、`SetAssetTags`、`GetDynamicSpecSourceTags` 与 `UGameplayEffectComponent` 组件化设计，零旧版弃用 API 陷阱。
- **8 个独立可运行工程**：每个 Demo 拥有独立的 `.uproject`、`Source/`、`Config/`、`Content/`（轻量化地图、Enhanced Input 与 Blueprint 资产）、UE5 自动化验收测试和 20 节深度教学文档。
- **C++ 为主、Blueprint 与 Editor 资产为辅**：核心系统（ASC、AttributeSet、GameplayAbility、GameplayEffect、ExecCalc、AbilityTask、GameplayCue、网络同步）均用清晰可读的 C++ 实现，杜绝“所有逻辑塞进蓝图或 Character”的反模式。
- **零外部付费资源依赖**：使用 UE 内置基础几何体与动态材质实例呈现清晰的战斗状态、受击、元素与技能反馈，clone 后直接打开即可编译运行。
- **严格真实验证**：每个 Demo 均经过实际 UE 5.8 UBT 编译、编辑器加载与资产生成、UE 5.8 AutomationTest 玩法验证，并在 [Docs/VerificationReport.md](Docs/VerificationReport.md) 如实记录结果。

---

## 8 个 Demo 学习路线导航

| # | 目录 | 主题 | 核心 GAS 知识点 | 状态 |
|---|------|------|-----------------|------|
| 01 | [Demo01_BasicCombat](Demo01_BasicCombat/) | 基础战斗 | ASC 初始化、AttributeSet、`IncomingDamage` Meta Attribute、Instant GE、基础 GA、死亡判定、HUD | 已完成 (已验证) |
| 02 | [Demo02_AbilityCostCooldown](Demo02_AbilityCostCooldown/) | 技能资源与冷却 | GA 生命周期、Cost GE、Cooldown GE、Tag 阻塞/取消、Enhanced Input Tag 驱动、技能状态 UI | 已完成 (已验证) |
| 03 | [Demo03_BuffDebuff](Demo03_BuffDebuff/) | Buff 与 Debuff | Instant/Duration/Infinite/Periodic GE、Stacking、免疫、净化移除、GameplayCue 表现 | 已完成 (已验证) |
| 04 | [Demo04_RPGProgression](Demo04_RPGProgression/) | RPG 属性成长 | Base vs Current Value、`ExecCalc` 伤害公式、`MMC`、XP 与升级属性成长循环 | 已完成 (已验证) |
| 05 | [Demo05_ComboCombat](Demo05_ComboCombat/) | 动作连招系统 | `GameplayEvent`、自定义 `AbilityTask`、连招窗口、输入缓存、闪避取消与受击打断 | 已完成 (已验证) |
| 06 | [Demo06_ElementalCombat](Demo06_ElementalCombat/) | 元素技能与交互 | `TargetData`、自定义 `GameplayEffectContext`、多目标技能、元素反应矩阵 | 已完成 (已验证) |
| 07 | [Demo07_MultiplayerCombat](Demo07_MultiplayerCombat/) | 多人联机战斗 | `PlayerState` ASC、`Mixed` 复制、`LocalPredicted` 预测、服务器权威伤害、双进程真实联机验证 | 已完成 (已验证) |
| 08 | [Demo08_AdvancedGameplay](Demo08_AdvancedGameplay/) | 完整 GAS 框架 + 中世纪奇幻山谷村庄 | 整合前 7 个 Demo + 数据驱动配置 + **Elderbrook 中世纪村庄（PBR/NPC/任务/锻造/交易/存档/城堡山路）** + 3 阶段 Boss 战（RTX 3060 1080p 127.8 FPS） | 已完成 (已验证) |

---

## 核心教程与项目管理文档

- [学习路线（GASLearningRoadmap.md）](Docs/GASLearningRoadmap.md)
- [GAS 核心概念速查（GASCoreConcepts.md）](Docs/GASCoreConcepts.md)
- [整体架构设计（Architecture.md）](Docs/Architecture.md)
- [开发与构建工作流（DevelopmentWorkflow.md）](Docs/DevelopmentWorkflow.md)
- [测试与验证指南（TestingGuide.md）](Docs/TestingGuide.md)
- [项目实施计划（ProjectPlan.md）](Docs/ProjectPlan.md)
- [任务看板（TaskBoard.md）](Docs/TaskBoard.md)
- [进度日志（Progress.md）](Docs/Progress.md)
- [真实验证报告（VerificationReport.md）](Docs/VerificationReport.md)

---

## 环境要求与快速开始

- **Unreal Engine**：5.8.4（或兼容 5.8.x）
- **IDE / 编译器**：Visual Studio 2022（Windows 10/11 SDK）或 JetBrains Rider

快速运行任意 Demo：
1. 进入对应 Demo 目录（例如 `Demo01_BasicCombat/`）。
2. 右键 `Demo01_BasicCombat.uproject` → **Generate Visual Studio project files**，或直接双击使用 Unreal Engine 5.8 打开（首次打开会自动提示编译 C++ 模块）。
3. 打开后默认加载对应战斗地图，按 **Alt + P** 开始游玩。
4. 按 `~` 输入 `showdebug abilitysystem` 实时观察 GAS 属性、Effect、Ability 与 Tag 状态。

> 说明：仓库根目录保留了早期 UE 5.3 实验性起点项目 `MyProject3.uproject` 以保护既有提交历史；本教程的 8 个完整 UE 5.8 Demo 均位于独立的 `Demo01_*` ~ `Demo08_*` 目录中。

---

## License

本项目采用 [MIT License](LICENSE) 开源。
