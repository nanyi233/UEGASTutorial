# Demo06：Elemental Combat —— 多目标 TargetData 与元素反应系统

> **UEGASTutorial（UE 5.8.4）第六课**。打造火/冰/雷三元素群攻与元素反应战斗系统，深度实践 **`FGameplayAbilityTargetData_ActorArray` 多目标投递、自定义 `FGameplayEffectContext`（支持网络序列化）、自定义 `UAbilitySystemGlobals`、元素状态组合判定与 `GameplayEvent` 反应驱动**。

---

## 1. 项目简介

`Demo06_ElementalCombat` 是独立的 UE 5.8.4 C++ 工程。玩家扮演大法师（Archmage），使用火球术、冰霜新星与连锁闪电对抗 4 名元素魔像，利用多目标 `TargetData` 与 **融化（Melt）/ 超载（Overload）/ 超导（Superconduct）** 三大元素反应清场获胜。

## 2. 完整玩法

| 按键 | 法术 | 范围与目标 | 元素与附着 |
|------|------|------------|------------|
| `LMB / 1` | **Fireball Burst（爆裂火球）** | 前方 300cm 多目标 | `Damage.Element.Fire`（30 伤），无反应时附着 `Status.Element.Burning` |
| `RMB / 2` | **Frost Nova（冰霜新星）** | 自身周围 420cm 360° 群攻 | `Damage.Element.Ice`（20 伤），无反应时附着 `Status.Element.Frozen`（冻结减速至 80） |
| `Q / 3` | **Chain Lightning（连锁闪电）** | 前方 380cm 多目标 | `Damage.Element.Lightning`（24 伤），无反应时附着 `Status.Element.Shocked` |

### 元素反应矩阵
- **MELT（融化）**：`Fire` 命中 `Frozen` 目标 → **2.0x 伤害（60 伤）** + **立刻解冻移除 `Status.Element.Frozen`**！
- **OVERLOAD（超载）**：`Fire + Shocked` 或 `Lightning + Burning` → **1.75x 伤害** + 清除附着！
- **SUPERCONDUCT（超导）**：`Ice + Shocked` 或 `Lightning + Frozen` → **1.5x 伤害** + 施加 6 秒 **`-30% ElementalResistance` 减抗 Debuff**！

## 3. 学习目标

1. 掌握如何使用 `FGameplayAbilityTargetData_ActorArray` 和 `ApplyGameplayEffectSpecToTarget(Handle, ActorInfo, ActivationInfo, SpecHandle, TargetData)` 实现标准 GAS 多目标技能。
2. 掌握如何继承 `FGameplayEffectContext`（实现 `GetScriptStruct`、`Duplicate`、`NetSerialize` 与 `TStructOpsTypeTraits`）携带自定义战斗元数据。
3. 掌握如何继承 `UAbilitySystemGlobals::AllocGameplayEffectContext()` 并在 `DefaultEngine.ini` 注册生效。
4. 掌握在 `UExecCalc_ElementalDamage` 中基于 Target Tags 组合判定元素反应、动态移除旧附着、施加派生减抗并发送 `Event.Element.Reaction`。

## 4. 本 Demo 新增的 GAS 知识点

- `FGameplayAbilityTargetDataHandle` & `FGameplayAbilityTargetData_ActorArray`
- `UGameplayAbility::ApplyGameplayEffectSpecToTarget(..., TargetDataHandle)`
- 自定义 `FElementalGameplayEffectContext` + `TStructOpsTypeTraits::WithNetSerializer`
- `UElementalAbilitySystemGlobals` + `Config/DefaultEngine.ini` 全局注册
- ExecCalc 读写 Custom Context + `RemoveActiveEffectsWithGrantedTags` 消耗附着状态 + `SendGameplayEventToActor` 广播反应事件

## 5. 前置知识

- 已完成 Demo01–05，熟悉 `ExecCalc`、`GameplayEvent` 与 Tag 组合判定。

## 6. 项目结构

```text
Demo06_ElementalCombat/
├── Demo06_ElementalCombat.uproject
├── README.md
├── Config/DefaultEngine.ini            # 注册 AbilitySystemGlobalsClassName=/Script/Demo06_ElementalCombat.ElementalAbilitySystemGlobals
├── Scripts/GenerateAssets.py & Content/
└── Source/Demo06_ElementalCombat/
    ├── Public/
    │   ├── Core/ (Demo06GameplayTags, ElementalGameMode)
    │   ├── Characters/ (Base, Player, Enemy)
    │   ├── GAS/
    │   │   ├── ElementalEffectContext.h        # Custom FGameplayEffectContext + UAbilitySystemGlobals
    │   │   ├── Attributes/ElementalAttributeSet.h
    │   │   ├── Calculations/ExecCalc_ElementalDamage.h
    │   │   ├── Effects/Demo06Effects.h
    │   │   └── Abilities/Demo06Abilities.h     # Multi-target TargetData spells
    │   └── UI/ElementalHUD.h
    └── Private/ (对应实现 + Tests/Demo06AutomationTests.cpp)
```

### 系统架构图

```mermaid
flowchart TB
    GLOBALS["UElementalAbilitySystemGlobals<br/>(DefaultEngine.ini 注册)"] -->|"AllocGameplayEffectContext()"| CTX["FElementalGameplayEffectContext<br/>ElementTag + ReactionTag + bTriggeredReaction"]
    SPELL["UGA_ElementalSpellBase<br/>Fireball / FrostNova / ChainLightning"] -->|"GatherTargetsAsTargetData()"| TD["FGameplayAbilityTargetData_ActorArray<br/>(多目标 Handle)"]
    SPELL -->|"写入 ElementTag"| CTX
    SPELL -->|"ApplyGameplayEffectSpecToTarget(Spec, TargetData)"| EXEC["UExecCalc_ElementalDamage<br/>判定 Melt / Overload / Superconduct"]
    EXEC -->|"写回 ReactionTag"| CTX
    EXEC -->|"消耗旧附着 / 施加减抗 / 发送 Event.Element.Reaction"| AS["Target UElementalAttributeSet<br/>读取 Context 广播元素与反应日志"]
```

## 7. 核心类职责

| 类名 | 核心职责 |
|------|----------|
| `FElementalGameplayEffectContext` | 扩展原生 Context，在 Ability → Spec → ExecCalc → AttributeSet → HUD 全链路携带 `ElementTag` 与 `ReactionTag` |
| `UElementalAbilitySystemGlobals` | 覆写 `AllocGameplayEffectContext()` 让整个工程自动使用自定义 Context |
| `UGA_ElementalSpellBase` | 收集范围内敌对目标封装进 `FGameplayAbilityTargetData_ActorArray`，用统一多目标管线施法 |
| `UExecCalc_ElementalDamage` | 根据传入元素与目标当前附着 Tag 计算反应倍率、解冻/消附着、附加超导减抗并触发 `Event.Element.Reaction` |

## 8. 重要代码解析

### 8.1 自定义 `FGameplayEffectContext` 与 `DefaultGame.ini` 注册

注意 `UAbilitySystemGlobals` 的反射声明为 `UCLASS(config = Game)`，因此必须配置在 **`Config/DefaultGame.ini`**（而不是 `DefaultEngine.ini`）中：

```ini
[/Script/GameplayAbilities.AbilitySystemGlobals]
AbilitySystemGlobalsClassName=/Script/Demo06_ElementalCombat.ElementalAbilitySystemGlobals
```

```cpp
virtual FGameplayEffectContext* Duplicate() const override
{
    FElementalGameplayEffectContext* NewContext = new FElementalGameplayEffectContext();
    *NewContext = *this;
    if (GetHitResult()) { NewContext->AddHitResult(*GetHitResult(), true); }
    return NewContext;
}
```

### 8.2 多目标 `FGameplayAbilityTargetData_ActorArray` 投递

```cpp
FGameplayAbilityTargetData_ActorArray* ActorArrayData = new FGameplayAbilityTargetData_ActorArray();
for (AElementalCharacterBase* Target : HitTargets) { ActorArrayData->TargetActorArray.Add(Target); }
DataHandle.Add(ActorArrayData);
ApplyGameplayEffectSpecToTarget(Handle, ActorInfo, ActivationInfo, SpecHandle, TargetData);
```

## 9. 多目标元素反应执行时序图

```mermaid
sequenceDiagram
    participant P as Archmage
    participant GA as UGA_FireballBurst
    participant TD as TargetDataHandle (Golem1, Golem2)
    participant Exec as UExecCalc_ElementalDamage
    participant G as Frozen Golem

    P->>GA: Activate FireballBurst (Damage.Element.Fire, Base=30)
    GA->>TD: 打包 2 名魔像进 FGameplayAbilityTargetData_ActorArray
    GA->>Exec: ApplyGameplayEffectSpecToTarget (对每个目标执行)
    Exec->>G: 检查 HasMatchingGameplayTag(Status.Element.Frozen) == true
    Exec->>Exec: 触发 Reaction.Melt (2.0x = 60 dmg), 写入 Custom Context
    Exec->>G: RemoveActiveEffectsWithGrantedTags(Status.Element.Frozen) 解冻
    Exec->>G: SendGameplayEvent(Event.Element.Reaction) + IncomingDamage += 60
```

## 10. Gameplay Effect 应用流程

- 每个元素法术只发射一个 `UGE_ElementalDamageExec`；
- 在 `ExecCalc` 内部分流：触发反应时消费旧附着并按需施加派生 Debuff（如超导减抗 `UGE_Debuff_ResShred`）；未触发反应时附着对应元素状态 GE（Burning / Frozen / Shocked）。

## 11. Attribute 变化流程

`UElementalAttributeSet::PostGameplayEffectExecute` 不仅扣减血量，还直接从 `Data.EffectSpec.GetEffectContext()` 强转读取 `FElementalGameplayEffectContext` 里的 `ElementTag` 与 `ReactionTag`，把反应结果广播给角色与 HUD。

## 12. Gameplay Tag 设计

- 元素伤害标签：`Damage.Element.Fire` / `Ice` / `Lightning`
- 元素附着标签：`Status.Element.Burning` / `Frozen` / `Shocked`
- 反应标签：`Reaction.Melt` / `Overload` / `Superconduct` + `Event.Element.Reaction`

## 13. GAS 运行机制解析

`FGameplayEffectContext` 是贯穿整个伤害管线的“快递包裹”——通过自定义它并在 `AbilitySystemGlobals` 注册，我们可以零入侵地在 `Ability`（写入元素类型）→ `ExecCalc`（写入是否触发反应与反应类型）→ `AttributeSet`（读取反应类型播报/飘字）→ 网络客户端（通过 `NetSerialize` 同步）之间传递结构化战斗数据。

## 14. 为什么采用这种架构

元素反应本质上是 **“传入标签 × 目标当前状态标签” 的二维矩阵**；放在 `ExecCalc` 中集中判定，使任何新火系技能（火球、火墙、火焰斩）只需贴上 `Damage.Element.Fire`，无需写一行反应代码即可自动与所有冰/雷状态产生反应！

## 15. 如果不用 GAS 会怎么实现

传统做法往往把反应逻辑散落在每个技能的 `OnHit()` 中，或给角色写巨大的 `EElementType CurrentElement` 枚举与嵌套 `switch-case`，每次新增一个元素技能都必须重复编写反应判断、解冻与抗性计算逻辑。

## 16. UE 编辑器运行方法

1. 用 **UE 5.8.4** 打开 `Demo06_ElementalCombat/Demo06_ElementalCombat.uproject`，按 **Alt + P** 进入 `/Game/Maps/Map_Demo06`。
2. 靠近魔像群先按 **RMB（FrostNova）** 群冻（观察魔像血条变蓝并标注 `[FROZEN]`），再按 **LMB（Fireball）** 触发 **MELT 2.0x** 群爆并瞬间解冻！
3. 按 **Q（ChainLightning）** 挂 `[SHOCKED]` 后按 **RMB** 触发 **SUPERCONDUCT** 减抗！

## 17. 测试与验证方法

```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo06_ElementalCombat\Demo06_ElementalCombat.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo06; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

### 元素反应状态机图

```mermaid
flowchart LR
    NONE["无元素附着"] -->|"Ice"| FRZ["Status.Element.Frozen<br/>(MoveSpeed=80)"]
    NONE -->|"Fire"| BRN["Status.Element.Burning"]
    NONE -->|"Lightning"| SHK["Status.Element.Shocked"]
    FRZ -->|"Fire"| MELT["MELT (2.0x + 解冻)"] --> NONE
    SHK -->|"Fire"| OVL["OVERLOAD (1.75x)"] --> NONE
    BRN -->|"Lightning"| OVL
    SHK -->|"Ice"| SC["SUPERCONDUCT (1.5x + -30% 抗性)"] --> NONE
    FRZ -->|"Lightning"| SC
```

## 18. 常见问题

1. **为什么 `MakeEffectContext()` 返回的还是基类 `FGameplayEffectContext`？**
   - 检查 `Config/DefaultEngine.ini` 中的 `AbilitySystemGlobalsClassName` 路径拼写是否与模块名和类名完全一致（不要带 `U` 前缀），修改后需重启编辑器生效。
2. **`NetSerialize` 为什么要按位压缩 `RepBits`？**
   - GAS Context 会在多人网络中频繁复制，只序列化非空 Tag 位标志能显著节省联机带宽。

## 19. 本 Demo 学习总结

本 Demo 攻克了 GAS 中高级战斗系统的三大支柱：**多目标 `TargetData`、自定义 `FGameplayEffectContext`（含 `AbilitySystemGlobals` 注册与 `NetSerialize`）以及数据解耦的元素反应矩阵**。

## 20. 下一阶段学习方向

在 **[Demo07_MultiplayerCombat](../Demo07_MultiplayerCombat/)** 中，我们将迈入 GAS 最具价值也最具挑战性的领域：**多人联机架构（`APlayerState` 挂载 ASC、`Mixed` 复制模式、`LocalPredicted` 客户端预测与服务器权威伤害、双实例真实联机同步验证）**！
