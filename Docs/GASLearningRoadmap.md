# GAS 系统学习路线（GAS Learning Roadmap）

本项目面向希望系统掌握 **Unreal Engine 5.8 Gameplay Ability System（GAS）** 的开发者，通过 **8 个独立、完整、难度递进的可运行 UE 5.8 C++ 工程**，从最基础的 ASC/Attribute/GE/GA 一路推进到联机预测同步与模块化 ARPG Boss 战框架。

---

## 学习路线总览

```mermaid
flowchart LR
    D1["Demo01<br/>Basic Combat<br/>ASC + Attribute + GE + GA"] --> D2["Demo02<br/>Ability Cost & Cooldown<br/>Cost + Cooldown + Tag + Input"]
    D2 --> D3["Demo03<br/>Buff & Debuff<br/>Duration/Infinite/Periodic<br/>Stacking + Immunity + Cue"]
    D3 --> D4["Demo04<br/>RPG Progression<br/>Base vs Current + ExecCalc<br/>XP/Level 成长循环"]
    D4 --> D5["Demo05<br/>Combo Combat<br/>GameplayEvent + AbilityTask<br/>连招窗口 + 输入缓存 + 打断"]
    D5 --> D6["Demo06<br/>Elemental Combat<br/>TargetData + GE Context<br/>多目标 + 元素反应矩阵"]
    D6 --> D7["Demo07<br/>Multiplayer Combat<br/>PlayerState ASC + Prediction<br/>Server/Client 复制与一致性"]
    D7 --> D8["Demo08<br/>Advanced Gameplay<br/>数据驱动 Boss 战 ARPG<br/>模块化 Gameplay Framework"]
```

---

## 8 个 Demo 详细递进矩阵

| 阶段 | 目录 | 玩法核心 | 新增核心 GAS 机制 | 前置依赖 | 结束条件 / 玩法循环 |
|------|------|----------|-------------------|----------|---------------------|
| **Demo01** | `Demo01_BasicCombat` | 玩家与 3 名训练木桩/敌人在竞技场进行近战基础战斗 | `UAbilitySystemComponent`、`IAbilitySystemInterface`、`UAttributeSet`、Meta Attribute (`IncomingDamage`)、Instant `UGameplayEffect`、基础 `UGameplayAbility`、死亡 Tag 与委派驱动 HUD | UE5 C++ 基础、Enhanced Input 基础 | 击杀全部敌人（胜利）或玩家 HP 归零（失败），按 `R` 重开 |
| **Demo02** | `Demo02_AbilityCostCooldown` | 玩家掌握 4 个主动技能（轻击回蓝、重斩、冲刺、治疗/取消），管理法力/耐力与冷却击败 4 名敌人 | GA 生命周期 (`CanActivateAbility`/`CommitAbility`/`CancelAbility`/`EndAbility`)、Cost GE、Cooldown GE + `UTargetTagsGameplayEffectComponent`、`SetAssetTags`、Tag 阻塞/取消规则、Enhanced Input Tag 驱动技能、技能冷却 HUD | Demo01 | 策略性管理资源与 CD 击败波次敌人（胜利）或阵亡（失败） |
| **Demo03** | `Demo03_BuffDebuff` | 玩家与带护盾/狂暴的敌人对战，运用中毒 DoT、减速、攻速增益、护盾、净化与免疫状态赢得战斗 | Instant / Duration / Infinite / Periodic GE、GE Stacking (`AggregateByTarget` + 刷新/过期策略)、`UImmunityGameplayEffectComponent`、`URemoveOtherGameplayEffectComponent`、`UGameplayCueNotify_Static` 状态视觉反馈 | Demo01–02 | 运用 Buff/Debuff/净化机制击破护盾与免疫敌人赢得战斗 |
| **Demo04** | `Demo04_RPGProgression` | 玩家在多波次竞技场击杀敌人获取 XP 升级，属性成长并通过公式影响暴击/护甲减伤/技能伤害 | Base Value vs Current Value、Secondary Attributes、Custom `UGameplayEffectExecutionCalculation`（攻击力-护甲-暴击）、`UGameplayModMagnitudeCalculation` (MMC)、GE 驱动 XP 与 LevelUp 成长、Curve/Level 缩放 | Demo01–03 | 从 Lv1 成长至满级并击败最终精英波次（胜利）或阵亡（失败） |
| **Demo05** | `Demo05_ComboCombat` | 动作近战战斗：3 段普攻连招、重击派生、闪避取消、受击硬直与打断敌方蓄力 | `UAbilityTask_WaitGameplayEvent`、自定义 `UAbilityTask`（连招窗口/挥砍判定）、Montage/阶段时间轴驱动、输入缓存 (Input Buffering)、`GameplayEvent`、Cancel/Block Tag 矩阵、受击硬直 (HitReact) 与霸体状态 | Demo01–04 | 依靠连招、取消与打断机制击败蓄力型近战敌人 |
| **Demo06** | `Demo06_ElementalCombat` | 玩家使用火球、冰霜新星、连锁闪电等元素技能对抗多敌人，触发冻结+融化、潮湿+感电、过载等元素反应 | `FGameplayAbilityTargetData`（球形/扇形多目标）、自定义 `FGameplayEffectContext`（携带元素类型/暴击/反应标志）、多目标 Ability、GameplayTag 元素状态组合判定、`GameplayEvent` 触发元素反应与自定义 `ExecCalc` | Demo01–05 | 利用元素反应链清剿全部元素抗性各异的敌人小队 |
| **Demo07** | `Demo07_MultiplayerCombat` | 双人联机对战/协作竞技场（Listen Server + Client 或 2 Clients），支持技能预测、服务器权威伤害、状态同步与重生 | `APlayerState` 挂载 ASC (`Owner` vs `Avatar`)、`EGameplayEffectReplicationMode::Mixed`、`NetExecutionPolicy::LocalPredicted` / `ServerOnly`、Prediction Key、`DOREPLIFETIME_CONDITION_NOTIFY`、服务器权威伤害判定、GameplayCue 网络广播、客户端状态一致性 HUD | Demo01–06 | 双玩家联机连接、移动、互相或共同战斗直至一方达成击杀目标并可重开 |
| **Demo08** | `Demo08_AdvancedGameplay` | 完整多阶段 Boss 战 ARPG 挑战：数据驱动职业技能组、连招与元素弱点、Buff/护盾/打断机制、Boss 三阶段转换、成长强化与完整胜负重开 | 整合前 7 个 Demo 全部机制 + `UPrimaryDataAsset` 数据驱动技能/角色/Boss 配置、模块化 GAS 组件架构、多阶段 Boss AI Ability 调度、弱点击破系统、完整 UI 与胜负/重开闭环 | Demo01–07 | 击败 3 阶段 Boss（胜利）或玩家阵亡（失败），支持结算统计与一键重开 |

---

## UE 5.8 现代 API 规范说明

本教程所有 8 个 Demo 均基于 **Unreal Engine 5.8.4** 构建，全面采用 UE 5.5–5.8 现代 GAS API（零弃用警告）：

- Target 构建配置：`BuildSettingsVersion.V7`、`EngineIncludeOrderVersion.Unreal5_8`
- Ability 标签配置：构造函数使用 `SetAssetTags(...)`，运行时读取使用 `GetAssetTags()`（替代已弃用的 `AbilityTags`）
- AbilitySpec 动态标签：使用 `Spec.GetDynamicSpecSourceTags()`（替代已弃用的 `DynamicAbilityTags`）
- GameplayEffect 标签与高级行为：使用 `UGameplayEffectComponent` 体系（`UTargetTagsGameplayEffectComponent`、`UAssetTagsGameplayEffectComponent`、`UImmunityGameplayEffectComponent`、`URemoveOtherGameplayEffectComponent`），堆叠配置使用 `SetStackingType(...)` / `GetStackingType()`
- 原生 Gameplay Tag：统一使用 `UE_DECLARE_GAMEPLAY_TAG_EXTERN` / `UE_DEFINE_GAMEPLAY_TAG` 并在 `Config/DefaultGameplayTags.ini` 中同步注册
