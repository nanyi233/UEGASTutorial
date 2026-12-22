# 项目架构设计（Architecture）

## 1. 仓库顶层架构决策

本仓库同时满足两个核心目标：
1. **保护既有内容**：保留仓库根目录原有 UE 5.3 `MyProject3` 项目及既有资产，不做删除或覆盖。
2. **8 个独立可运行的 UE 5.8.4 教学工程**：在 `Demo01_BasicCombat/` 至 `Demo08_AdvancedGameplay/` 各自建立完整的独立 `.uproject` 工程，确保每个 Demo 可独立打开、独立编译、独立运行、独立学习，无需阅读庞大公共框架即可看懂核心机制。

```mermaid
flowchart TB
    ROOT["UEGASTutorial/ (Git Root)"]
    DOCS["Docs/<br/>规划、路线、概念、看板、进度、验证报告"]
    LEGACY["既有根目录 MyProject3 (UE 5.3)<br/>完整保留不动"]
    D1["Demo01_BasicCombat/ (UE 5.8.4)"]
    D2["Demo02_AbilityCostCooldown/ (UE 5.8.4)"]
    D3["Demo03_BuffDebuff/ (UE 5.8.4)"]
    D4["Demo04_RPGProgression/ (UE 5.8.4)"]
    D5["Demo05_ComboCombat/ (UE 5.8.4)"]
    D6["Demo06_ElementalCombat/ (UE 5.8.4)"]
    D7["Demo07_MultiplayerCombat/ (UE 5.8.4)"]
    D8["Demo08_AdvancedGameplay/ (UE 5.8.4)"]

    ROOT --> DOCS
    ROOT --> LEGACY
    ROOT --> D1
    ROOT --> D2
    ROOT --> D3
    ROOT --> D4
    ROOT --> D5
    ROOT --> D6
    ROOT --> D7
    ROOT --> D8
```

---

## 2. 单个 Demo 的标准分层结构

每个 Demo 内部严格采用 **“C++ 核心逻辑 + 轻量化 UE 编辑器资产 + 自动化验收测试”** 三层结构：

```
DemoXX_<Name>/
├── DemoXX_<Name>.uproject          # UE 5.8 工程文件，启用 GameplayAbilities + EnhancedInput
├── README.md                       # 20 节完整教学教程 + 3 张 Mermaid 架构/时序/交互图
├── Config/
│   ├── DefaultEngine.ini           # 默认地图、默认 GameMode、GAS Globals 配置
│   ├── DefaultGame.ini             # 项目标识
│   ├── DefaultGameplayTags.ini     # 层级化 GameplayTag 注册表
│   └── DefaultInput.ini            # EnhancedInput 默认输入类配置
├── Scripts/
│   └── GenerateAssets.py           # UE 5.8 Editor Python 脚本：生成 .umap / IA / IMC / BP 资产
├── Content/
│   ├── Maps/Map_DemoXX.umap        # 可直接 PIE 的 3D 战斗竞技场关卡
│   ├── Input/IA_*.uasset & IMC_*   # 真实 Enhanced Input 资产
│   └── Blueprints/BP_*.uasset      # 派生自 C++ 的蓝图角色与 GameMode 资产
└── Source/
    ├── DemoXX_<Name>.Target.cs
    ├── DemoXX_<Name>Editor.Target.cs
    └── DemoXX_<Name>/
        ├── DemoXX_<Name>.Build.cs
        ├── Public/
        │   ├── Core/               # GameMode, PlayerController, HUD, GameplayTags
        │   ├── Characters/         # PlayerCharacter, EnemyCharacter, BaseCombatCharacter
        │   ├── GAS/
        │   │   ├── Attributes/     # AttributeSet
        │   │   ├── Abilities/      # GameplayAbility + Custom AbilityTask
        │   │   ├── Effects/        # GameplayEffect + ExecCalc / MMC
        │   │   └── Cues/           # GameplayCueNotify
        │   └── UI/                 # UUserWidget / Canvas HUD 辅助
        └── Private/
            ├── ...                 # 对应实现
            └── Tests/              # UE5 AutomationTest 端到端 GAS 玩法验证测试
```

---

## 3. 核心设计约束

1. **零外部付费资源依赖**：角色、敌人、武器、技能投射物与竞技场均使用 UE 引擎内置几何体（`/Engine/BasicShapes/*`）与动态材质实例（`UMaterialInstanceDynamic`），既能清晰区分阵营、状态、元素与受击反馈，又让单个 Demo 的 `Content/` 体积保持在 2MB 以内，适合开源 Git 仓库。
2. **事件驱动优先，避免 Tick 轮询**：
   - 属性变化通过 `ASC->GetGameplayAttributeValueChangeDelegate` 推送给角色与 HUD；
   - 状态变化通过 `ASC->RegisterGameplayTagEvent` 监听；
   - 敌人 AI 与技能冷却/阶段使用 `FTimerManager` 或 `UAbilityTask`，角色默认禁用不必要的 `Tick` 轮询。
3. **教学清晰度优先**：
   - 每个 Demo 只保留当前阶段必需的抽象，拒绝过度工程化；
   - 在 Demo01–07 循序渐进引入每个 GAS 机制，最终在 Demo08 展示真实中大型项目的数据驱动模块化架构。
