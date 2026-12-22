# Demo04：RPG Progression —— RPG 属性成长与自定义伤害计算

> **UEGASTutorial（UE 5.8.4）第四课**。构建 3 波次 RPG 成长竞技场，彻底掌握 **Base Value vs Current Value、`UGameplayEffectExecutionCalculation`（攻击-护甲-暴击-等级缩放公式）、`UGameplayModMagnitudeCalculation`（MMC）、Meta Attribute `IncomingXP` 与 GameplayEffect 驱动的完整升级循环**。

---

## 1. 项目简介

`Demo04_RPGProgression` 是独立的 UE 5.8.4 C++ 工程。玩家从 **Lv1** 起步，通过击败 3 波逐渐变强的敌人（Lv1 Scouts → Lv2 Armored Knights → Lv3 Elite Champion）获取 XP 升级，实打实地观察基础属性永久成长、临时 Buff 只修改 CurrentValue、护甲减伤与技能等级缩放对真实战斗伤害的影响。

## 2. 完整玩法

- **操作**：
  - `LMB / 1`：**RPG Strike**（1.0x 技能倍率，伤害随角色等级提升）
  - `RMB / 2`：**Power Smash**（1.8x 技能倍率 + 210cm AoE）
  - `Q / 3`：**WarCry**（8s 持续 Buff，`Current ATK +12`、`Current Crit +35%`，**BaseValue 保持不变**，HUD 同步对比显示 `Base -> Current`！）
  - `R`：重开 3 波挑战
- **成长循环**：击败敌人 → 敌人向击杀者施加 `UGE_XPReward`（写入 `IncomingXP`）→ 经验满触发 `UGE_LevelUpGrowth`（永久提高 Level/STR/AGI/ATK/Armor/Crit 的 BaseValue）+ `UGE_RecalcMaxHealthMMC`（用 MMC 重算 `MaxHealth = 80 + STR*5 + Lv*15` 并满血回复）→ 迎接下一波更高护甲敌人，清完 3 波判定 **VICTORY**。

## 3. 学习目标

1. 深刻理解 `FGameplayAttributeData` 内部 **BaseValue（永久基础值）** 与 **CurrentValue（含临时修改器的当前值）** 的区别。
2. 掌握 `UGameplayEffectExecutionCalculation`（ExecCalc）如何同时捕获攻击者（Source）与防御者（Target）多个属性进行复杂伤害公式运算。
3. 掌握 `UGameplayModMagnitudeCalculation`（MMC）如何根据主属性（Strength + Level）派生次级属性（MaxHealth）。
4. 掌握 **Meta Attribute `IncomingXP` + GE 驱动升级** 的完整 RPG 闭环。

## 4. 本 Demo 新增的 GAS 知识点

- `FGameplayAttributeData::GetBaseValue()` vs `GetCurrentValue()`
- `UGameplayEffectExecutionCalculation` + `DECLARE_ATTRIBUTE_CAPTUREDEF` / `DEFINE_ATTRIBUTE_CAPTUREDEF`
- `AttemptCalculateCapturedAttributeMagnitude` + `FGameplayEffectCustomExecutionOutput::AddOutputModifier`
- `UGameplayModMagnitudeCalculation`（`CalculateBaseMagnitude_Implementation` + `FCustomCalculationBasedFloat`）
- `FGameplayEffectSpec::GetLevel()` 技能等级缩放
- 双 Meta Attribute 模式：`IncomingDamage` + `IncomingXP`

## 5. 前置知识

- 已完成 Demo01–03，熟悉 AttributeSet、Duration Buff、SetByCaller 与 Meta Attribute。

## 6. 项目结构

```text
Demo04_RPGProgression/
├── Demo04_RPGProgression.uproject
├── README.md
├── Config/ & Scripts/GenerateAssets.py & Content/
└── Source/Demo04_RPGProgression/
    ├── Public/
    │   ├── Core/ (Demo04GameplayTags, RPGGameMode)
    │   ├── Characters/ (RPGCharacterBase, RPGPlayerCharacter, RPGEnemyCharacter)
    │   ├── GAS/
    │   │   ├── Attributes/RPGAttributeSet.h
    │   │   ├── Calculations/
    │   │   │   ├── ExecCalc_RPGDamage.h
    │   │   │   └── MMC_LevelScaledMaxHealth.h
    │   │   ├── Effects/Demo04Effects.h
    │   │   └── Abilities/Demo04Abilities.h
    │   └── UI/RPGHUD.h
    └── Private/ (对应实现 + Tests/Demo04AutomationTests.cpp)
```

### 系统架构图

```mermaid
flowchart TB
    GA["UGA_RPGStrike / UGA_PowerSmash<br/>SpecLevel = Character Level"] -->|"UGE_RPGDamageExec"| EXEC["UExecCalc_RPGDamage<br/>捕获 Source(ATK/Crit) + Target(Armor)"]
    EXEC -->|"IncomingDamage"| ENEMY_AS["Enemy URPGAttributeSet"]
    ENEMY_AS -->|"HP <= 0 触发死亡"| XP_GE["UGE_XPReward (SetByCaller Data.XP)"]
    XP_GE -->|"IncomingXP"| PLAYER_AS["Player URPGAttributeSet"]
    PLAYER_AS -->|"XP >= XPToNextLevel"| LVL_GE["UGE_LevelUpGrowth (Instant)<br/>永久提升 BaseValue"]
    PLAYER_AS -->|"重算派生上限"| MMC_GE["UGE_RecalcMaxHealthMMC<br/>UMMC_LevelScaledMaxHealth"]
    WARCRY["UGA_WarCry -> UGE_Buff_WarCry (Duration 8s)"] -->|"只改 CurrentValue"| PLAYER_AS
```

## 7. 核心类职责

| 类名 | 核心职责 |
|------|----------|
| `URPGAttributeSet` | 管理 Primary（Level/XP/STR/AGI）、Combat（HP/MaxHP/ATK/Armor/Crit）与双 Meta Attribute（`IncomingDamage`、`IncomingXP`） |
| `UExecCalc_RPGDamage` | 自定义伤害执行计算：读取攻击力、技能倍率、等级缩放、目标护甲减伤与暴击判定，输出至 `IncomingDamage` |
| `UMMC_LevelScaledMaxHealth` | 自定义 MMC：捕获 `Strength` 与 `Level` 计算派生最大生命值 `80 + STR*5 + Lv*15` |
| `UGE_LevelUpGrowth` / `UGE_Buff_WarCry` | 鲜明对比 Instant 永久改 BaseValue vs Duration 临时改 CurrentValue |
| `ARPGGameMode` | 驱动 3 波渐进难度敌人刷怪与胜负闭环 |

## 8. 重要代码解析

### 8.1 自定义 `UExecCalc_RPGDamage` 捕获多方属性

```cpp
struct FRPGDamageStatics
{
    DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
    DECLARE_ATTRIBUTE_CAPTUREDEF(CritChance);
    DECLARE_ATTRIBUTE_CAPTUREDEF(CritMultiplier);
    DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);

    FRPGDamageStatics()
    {
        DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, AttackPower, Source, false);
        DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, CritChance, Source, false);
        DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, CritMultiplier, Source, false);
        DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, Armor, Target, false);
    }
};
```

公式计算与输出：

```cpp
const float RawDamage = AttackPower * SkillMult * (1.f + 0.15f * (AbilityLevel - 1.f));
const float ArmorMitigation = 100.f / (100.f + TargetArmor);
float FinalDamage = RawDamage * ArmorMitigation * (bIsCrit ? CritMultiplier : 1.f);
OutExecutionOutput.AddOutputModifier(
    FGameplayModifierEvaluatedData(URPGAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
```

### 8.2 自定义 `UMMC_LevelScaledMaxHealth`

```cpp
float UMMC_LevelScaledMaxHealth::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    float Strength = 0.f, Level = 1.f;
    GetCapturedAttributeMagnitude(StrengthDef, Spec, EvalParams, Strength);
    GetCapturedAttributeMagnitude(LevelDef, Spec, EvalParams, Level);
    return 80.f + Strength * 5.f + Level * 15.f;
}
```

## 9. 伤害计算与升级执行流程

```mermaid
sequenceDiagram
    participant P as Player (Lv1, ATK 24)
    participant Exec as UExecCalc_RPGDamage
    participant E as Lv1 Scout (Armor 10, 65 HP)
    participant PAS as Player URPGAttributeSet

    P->>Exec: Apply UGE_RPGDamageExec (Level=1, Mult=1.8)
    Exec->>Exec: Raw = 24 * 1.8 = 43.2; Mit = 100/110 = 0.909
    Exec->>E: IncomingDamage += 39.3
    Note over E: 再次击杀后 HP -> 0
    E->>PAS: Apply UGE_XPReward (Data.XP = 65) -> IncomingXP
    PAS->>PAS: XP >= 100 触发 LevelUp
    PAS->>PAS: Apply UGE_LevelUpGrowth (Base STR/ATK/Armor/Level 永久增加)
    PAS->>PAS: Apply UGE_RecalcMaxHealthMMC (MaxHP = 80 + 14*5 + 2*15 = 180)
```

## 10. Gameplay Effect 应用流程

- `UGE_RPGDamageExec`：零直接 Modifier，全权交由 `Executions` 中的 `UExecCalc_RPGDamage` 输出。
- `UGE_LevelUpGrowth`：Instant GE，永久提升 BaseValue。
- `UGE_Buff_WarCry`：Duration GE（8s），挂载于 Aggregator 临时修改 CurrentValue，到期自动归位。

## 11. Attribute 变化流程

- **BaseValue 变化**：仅由 `Instant` GE（`UGE_LevelUpGrowth`、`UGE_RecalcMaxHealthMMC`）或直接 `Set*` 改变；
- **CurrentValue 变化**：由 BaseValue 叠加所有活跃 `Duration`/`Infinite` GE（如 `UGE_Buff_WarCry`）动态聚合而成。

## 12. Gameplay Tag 设计

- `Ability.Skill.Strike` / `PowerSmash` / `WarCry`
- `Data.SkillMultiplier` / `Data.ForceNoCrit` / `Data.XP`
- `Status.Buff.WarCry` / `State.Dead`

## 13. GAS 运行机制解析

- **何时用 MMC，何时用 ExecCalc？**
  - **MMC** 返回单个 `float`，可直接填进单个 Modifier 的 Magnitude，支持预测（Prediction）和持续刷新，适合“主属性派生单个次级属性（如 MaxHealth）”；
  - **ExecCalc** 可以同时捕获源和目标的任意数量属性、读取 SetByCaller、做暴击/格挡判定并输出多个修改器，仅适用于 `Instant` / `Periodic` GE 的复杂结算（如伤害公式）。

## 14. 为什么采用这种架构

将伤害公式、派生公式与升级奖励全部拆分为独立可测试的 Calculation / Effect 类，实现数值策划公式与角色代码的彻底解耦。

## 15. 如果不用 GAS 会怎么实现

传统 RPG 项目往往把 `ComputeDamage(Attacker, Defender)` 写成数百行静态函数，直接访问角色上的 10 几个浮点变量，还要手写一套 `BaseAttack` + `TArray<StatModifier>` 缓存来区分基础值与临时 Buff 值——而 GAS 的 `Aggregator + ExecCalc + MMC` 天生就是为此而生的。

## 16. UE 编辑器运行方法

1. 使用 **UE 5.8.4** 打开 `Demo04_RPGProgression/Demo04_RPGProgression.uproject`，按 **Alt + P** 进入 `/Game/Maps/Map_Demo04`。
2. 按 **Q** 激活 WarCry，观察左上角 HUD `ATK: Base 24 -> Current 36`；
3. 击败第 1 波 2 名 Scout 升级至 Lv2，观察 `Base ATK` 永久从 `24 -> 32`，`MaxHP` 通过 MMC 自动跃升至 `180`！

## 17. 测试与验证方法

```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo04_RPGProgression\Demo04_RPGProgression.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo04; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

### 关键 RPG 成长循环图

```mermaid
flowchart TD
    W1["Wave 1: Lv1 Scouts (Armor 10)"] --> KILL1["击杀获得 130 XP"]
    KILL1 --> LV2["升级至 Lv2<br/>Base ATK 24->32, MMC MaxHP 120->180"]
    LV2 --> W2["Wave 2: Lv2 Knights (Armor 30)"]
    W2 --> KILL2["击杀获得 220 XP"]
    KILL2 --> LV3["升级至 Lv3<br/>Base ATK 32->40, MMC MaxHP -> 215"]
    LV3 --> W3["Wave 3: Lv3 Elite Champion (Armor 45)"]
    W3 --> WIN["击败精英 -> VICTORY"]
```

## 18. 常见问题

1. **为什么 `ExecCalc_RPGDamage` 中 `DEFINE_ATTRIBUTE_CAPTUREDEF(..., false)` 的第 4 个参数填 `false`？**
   - `bSnapshot = false` 表示在 GE **真正执行时**读取最新属性（例如飞行投射物命中时享受刚开启的 WarCry 增益）；填 `true` 则在构造 Spec 的瞬间锁定快照。
2. **为什么测试里需要 `Data.ForceNoCrit`？**
   - 战斗中暴击依赖随机概率，自动化测试通过 SetByCaller 注入确定性开关即可精确断言护甲减伤浮点公式（`24 * 100 / 200 == 12.0`）。

## 19. 本 Demo 学习总结

本 Demo 完整实现了 **Base vs Current Value、`UExecCalc_RPGDamage`、`UMMC_LevelScaledMaxHealth`、`IncomingXP` 驱动升级与 3 波 RPG 数值成长循环**。

## 20. 下一阶段学习方向

在 **[Demo05_ComboCombat](../Demo05_ComboCombat/)** 中，我们将进入动作游戏的核心领域：**`GameplayEvent`、自定义 `UAbilityTask`、3 段近战连招窗口、输入缓存（Input Buffering）、闪避取消与受击硬直打断**。
