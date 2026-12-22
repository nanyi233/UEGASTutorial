# Demo08: Advanced Gameplay —— 完整数据驱动 GAS Boss 战框架

> **UE 版本**：Unreal Engine 5.8.4 | **核心定位**：整合前 7 个 Demo 精华的模块化、数据驱动 ARPG Boss 挑战框架（Lyra 风格 `UAbilitySetDataAsset` + 3 阶段元素弱点切换 + 失衡条破防事件 + 完整胜负与重开循环）

---

## 1. 项目简介

`Demo08_AdvancedGameplay` 是本系列教程的**终极整合 Capstone ARPG 工程**，目前已集成完整可探索、可交互、可存档的**中世纪奇幻山谷村庄区域 `Elderbrook Valley`（`/Game/Maps/Map_ElderbrookVillage`）**，并与原有三阶段 Boss 挑战玩法（`/Game/Maps/Map_Demo08`）无缝融为一体：

### 实机 1920×1080 渲染预览（NVIDIA RTX 3060 12GB 高画质，实测 127.8 FPS）

| 山谷村庄全景与山顶城堡 | 主街与村庄广场 |
| :---: | :---: |
| ![Valley Panorama](Docs/Screenshots/03_Preview_ValleyPanorama.jpg) | ![Main Street](Docs/Screenshots/04_Preview_MainStreet_Square.jpg) |

| 石拱桥与城堡山路 | 南门入村实机 HUD | 金狮鹫酒馆 NPC 对话交互 |
| :---: | :---: | :---: |
| ![Bridge & Castle](Docs/Screenshots/05_Preview_Bridge_Castle.jpg) | ![South Gate HUD](Docs/Screenshots/01_Gameplay_SouthGate_HUD.jpg) | ![Tavern NPC](Docs/Screenshots/02_Gameplay_TavernNPC_HUD.jpg) |

核心架构亮点：
- **中世纪奇幻山谷村庄 + 原有 GAS 玩法深度融合**：
  - 玩家从 **Elderbrook 南门**进入，穿越鹅卵石主街、村庄广场（金狮鹫酒馆、铁匠铺、集市、石井）、**水晶河石拱桥**、松橡森林与蜿蜒**城堡山路**，直抵**山顶城堡大门传送门**进入原三阶段 Boss 圣殿（`Map_Demo08`），并可经圣殿回程传送门返回村庄。
  - **4 名可互动村民 NPC（全由 GAS 效果驱动）**：酒馆老板 Aldric（提供 Boss 弱点情报与 `+30 MaxHP / +6 ATK` 的 `UGE_TavernFeastBuff` 盛宴 Buff、旅店存档）、铁匠 Borin（消耗金币与探索获得的锻造水晶，通过永久 `UGE_BlacksmithUpgrade` 强化武器 `+8 ATK / +6 Armor` 最高 3 阶）、集市商人 Elara（出售由 GAS `UGE_HealthPotion` / `UGE_ManaElixir` 驱动的生命/法力药水）、桥头守卫队长 Rowan（发布清剿城堡山路 3 名腐化哨兵悬赏任务）。
  - **5 个隐藏探索宝箱 + 3 名城堡山路巡逻腐化哨兵（完全复用 Demo08 GAS 战斗管线）+ `UAdvancedGameInstance` / `UAdvancedSaveGame` 跨关卡与磁盘存档系统**。
  - **高性能资产管线**：16 套无缝 PBR 材质（48 张 BaseColor/Normal/Roughness 贴图）、23 个多材质中世纪 3D 模型、HISM 实例化 220+ 棵松橡树/85 块岩石/百余灌木丛，RTX 3060 1080p 高画质实测 **127.8 FPS（1% Low 100.9 FPS）**。
- **Lyra 风格数据驱动技能包（`UAbilitySetDataAsset`）**：策划只需配置资产即可赋予一整套技能、输入 Tag、冷却 Tag 与初始效果，角色代码不再硬编码具体技能列表。
- **数据驱动多阶段 Boss（`UBossPhaseDataAsset`）**：3 个阶段（Phase 1 冰霜哨兵 → Phase 2 雷电风暴 → Phase 3 灰烬霸主）的血量阈值、元素弱点、阶段护盾、攻防属性全由配置驱动，通过属性监听自动切阶段。
- **全管线统一结算（`UExecCalc_AdvancedCombat`）**：一次伤害同时整合：攻防减伤 + 阶段元素弱点（1.5x）+ 元素反应（Melt 2.0x / Overload 1.5x / Superconduct 1.35x）+ 破防易伤（`State.Boss.Staggered` 1.5x）+ 护盾优先吸收 + 无敌闪避免疫（`State.Invulnerable`）。

> **如何进入新村庄与切换 Boss 圣殿**：用 UE 5.8.4 打开 `Demo08_AdvancedGameplay.uproject` 后默认加载 `Map_ElderbrookVillage`，按 `Alt+P` 即可从南门探索；按 `[F]` 与 NPC/宝箱/传送门互动，`[H]`/`[G]` 饮用药水，`[F5]` 快速存档；沿石拱桥与城堡山路登上山顶城堡大门按 `[F]`（或在桥头与 Rowan 对话选 `[1]`）即可带着村庄强化与 Buff 进入 `Map_Demo08` Boss 圣殿，战后经回程传送门返回村庄。

---

## 2. 完整玩法

玩家扮演「元素魔剑士（Spellblade）」，进入圆形柱阵竞技场挑战 600 HP 的三阶段 Boss「**Archon of the Elements**」：

| 操作键 | 技能（InputTag 路由） | 消耗 / 冷却 | 战术作用 |
| :--- | :--- | :--- | :--- |
| `WASD` + 鼠标 | 移动与视角 | — | 绕柱走位躲避 Boss 追击 |
| `LMB` / `1` | **Light Combo**（连击挥砍） | 无消耗 / 无冷却 | 3 段循环伤害，命中回复 `+12 Mana` 并累积大量失衡值 |
| `RMB` / `2` | **Fire Burst**（烈焰爆发） | 20 Mana / 2.5s CD | 施加 Burning；**克制 Phase 1 弱点**；对 Frozen 目标触发 **Melt (2.0x)** |
| `Q` / `3` | **Frost Wave**（冰霜新星） | 20 Mana / 3.0s CD | 360° 施加 Frozen；**克制 Phase 2 弱点** |
| `E` / `4` | **Storm Strike**（雷霆强击） | 20 Mana / 3.0s CD | 施加 Shocked；**克制 Phase 3 弱点**；触发 **Overload / Superconduct** |
| `Left Shift` / `5` | **Dodge & Aegis**（闪避护盾净化） | 25 Stamina / 2.5s CD | 取消当前攻击动作 + 0.45s 无敌帧 + `+40 Shield` + 净化自身 Debuff |
| `R` | **Restart** | — | 一键重开 Boss 挑战 |

**Boss 三阶段机制**：
1. **Phase 1: Frost Sentinel（100%~65% HP）**：弱点 **Fire**，初始护甲 20，攻击间隔 2.3s。
2. **Phase 2: Storm Sovereign（<=65% HP）**：切入时获得 `+120 Phase Shield`，弱点切换为 **Ice**，攻击力与护甲提升，攻击间隔 1.9s。
3. **Phase 3: Ashen Overlord（<=30% HP）**：切入时获得 `+150 Phase Shield`，弱点切换为 **Lightning**，攻击间隔加速至 1.5s。
4. **Stagger Break（破防机制）**：每次攻击累积 `IncomingStagger` → `StaggerGauge` 满 100 时，由 AttributeSet 发送 `Event.Boss.StaggerBreak` 激活 Boss 的 `UGA_BossStaggered`，使其晕眩 4 秒并承受 **1.5x 易伤**！

---

## 3. 学习目标

1. 掌握工业级 `UPrimaryDataAsset`（`UAbilitySetDataAsset` / `UBossPhaseDataAsset`）驱动 GAS 技能、效果与 Boss 阶段配置的方法。
2. 掌握通过 `FGameplayAbilitySpec::GetDynamicSpecSourceTags()` 实现**输入 Tag 与具体技能类解耦**。
3. 掌握在单个 `UGameplayEffectExecutionCalculation` 中优雅组合多维战斗规则（护甲、弱点、元素反应、破防易伤、无敌免疫）。
4. 掌握 `Meta Attribute`（`IncomingDamage`、`IncomingStagger`）触发 `GameplayEvent` 驱动被动/反应型 Ability（`UGA_BossStaggered`）。
5. 掌握完整战斗循环（进场 → 战斗数据统计 → 胜负结算面板 → 重开重置）与 GAS 生命周期的结合。

---

## 4. GAS 知识点（全系列总览集成）

| 知识点来源 | 在 Demo08 中的落地实现 |
| :--- | :--- |
| **Demo01 基础管线** | `UCombatGASComponent`、`UAdvancedAttributeSet`、Meta Attribute、死亡状态 `UGE_AdvDeadState` |
| **Demo02 消耗与冷却** | Mana/Stamina 消耗 GE、Cooldown Tag 查询驱动底部 5 格技能栏、Dodge 取消攻击 |
| **Demo03 Buff/Debuff/净化** | Burning/Frozen/Shocked 状态、护盾优先扣减、Dodge 净化所有 `Effect.Debuff` |
| **Demo04 ExecCalc 与成长** | `UExecCalc_AdvancedCombat` 统一攻防公式 + 阶段属性成长 |
| **Demo05 连招与事件打断** | 3 段 Light Combo、Dodge 取消连招、`Event.Boss.StaggerBreak` 打断 Boss 行动 |
| **Demo06 自定义 Context 与反应** | `FAdvancedEffectContext` 透传 `ElementTag` / `ReactionTag` / `bHitWeakness`，多元素反应 |
| **Demo07 网络友好设计** | 全部属性标记 `ReplicatedUsing`、`FAdvancedEffectContext::NetSerialize`、ASC 复制配置 |
| **Demo08 框架级扩展** | `UAbilitySetDataAsset` + `UBossPhaseDataAsset` + `AbilityInputTagPressed` 数据驱动解耦 |

---

## 5. 前置知识

建议按顺序完成 Demo01~Demo07，熟悉 `FGameplayEffectContext`、`UGameplayEffectExecutionCalculation`、`UAbilitySystemGlobals`、`FGameplayEventData` 与 `UPrimaryDataAsset`。

---

## 6. 项目结构

```text
Demo08_AdvancedGameplay/
├── Demo08_AdvancedGameplay.uproject
├── Config/
│   ├── DefaultEngine.ini              # 默认地图 Map_Demo08 & DefaultGameMode
│   ├── DefaultGame.ini                # 注册 UAdvancedAbilitySystemGlobals
│   ├── DefaultGameplayTags.ini        # 完整分层 GameplayTag 注册表
│   └── DefaultInput.ini               # Enhanced Input 启用配置
├── Scripts/
│   └── GenerateAssets.py              # UE 5.8 Python 资产与圆形柱阵 Boss 竞技场生成脚本
├── Content/                           # 自动生成的真实 UE 5.8 资产（地图/蓝图/输入）
└── Source/Demo08_AdvancedGameplay/
    ├── Public/ & Private/
    │   ├── Core/
    │   │   ├── Demo08GameplayTags.*   # 全套 InputTag / Ability / Cooldown / Element / Boss Tag
    │   │   └── AdvancedGameMode.*     # Boss 生成、战斗统计、胜负判定与重开
    │   ├── Data/
    │   │   └── AbilitySetDataAsset.*  # UAbilitySetDataAsset & UBossPhaseDataAsset
    │   ├── GAS/
    │   │   ├── AdvancedEffectContext.*    # 自定义 Context + UAdvancedAbilitySystemGlobals
    │   │   ├── CombatGASComponent.*       # InputTag 路由与冷却进度查询
    │   │   ├── Attributes/AdvancedAttributeSet.* # 12 战斗属性 + 2 Meta 属性 + 破防事件派发
    │   │   ├── Calculations/ExecCalc_AdvancedCombat.* # 全管线伤害/反应/弱点/破防计算
    │   │   ├── Effects/Demo08Effects.*    # 13 个 C++ 规则化 GameplayEffect
    │   │   └── Abilities/Demo08Abilities.* # 5 玩家技能 + 2 Boss 技能（含事件触发破防）
    │   ├── Characters/
    │   │   ├── AdvancedCharacterBase.*    # 角色 GAS 基类、护盾/死亡表现
    │   │   ├── AdvancedPlayerCharacter.*  # DataAsset 技能装配 + Enhanced Input 映射
    │   │   └── AdvancedBossCharacter.*    # 3 阶段状态机 + 破防响应 + Boss AI
    │   ├── UI/AdvancedHUD.*               # Raid Boss 血条/失衡条/数据驱动 5 格技能栏/结算面板
    │   └── Tests/Demo08AutomationTests.cpp # 2 组 UE 自动化验收测试
```

---

## 7. 核心类职责

- **`UAbilitySetDataAsset`**：把技能类、InputTag、等级、UI 名称和 CooldownTag 打包为可复用的资产，通过 `GiveToAbilitySystem` 统一装配并记录 `FAbilitySetGrantedHandles` 方便卸载/换职业。
- **`UBossPhaseDataAsset`**：描述 Boss 名称、最大血量、最大失衡条及 `TArray<FBossPhaseConfig>`，策划无需改一行 C++ 即可新增 Phase 4 或调整弱点。
- **`UCombatGASComponent`**：封装 `AbilityInputTagPressed(InputTag)`（通过 `GetDynamicSpecSourceTags()` 查找并激活技能）和 `GetCooldownRemainingByTag()`（供 HUD 实时绘制冷却倒计时）。
- **`UAdvancedAttributeSet`**：管理 12 个持久化属性与 `IncomingDamage`/`IncomingStagger` 两个 Meta 属性；护盾优先吸收伤害；失衡条满时清零并发送 `Event.Boss.StaggerBreak`。
- **`UExecCalc_AdvancedCombat`**：统一结算伤害，综合护甲减伤、元素反应倍率、Boss 阶段弱点匹配（1.5x）、破防易伤（1.5x）和无敌免疫，并将结果写回 `FAdvancedEffectContext`。
- **`AAdvancedBossCharacter`**：监听 `OnDamageResolved` 自动触发阶段跃迁与阶段护盾，监听 `OnStaggerBreak` 记录统计并由 `UGA_BossStaggered` 冻结 AI 行动 4 秒。

### 架构图

```mermaid
flowchart TD
    DA1[UAbilitySetDataAsset\n技能/输入Tag/冷却/初始GE] -->|GiveToAbilitySystem| PASC[Player UCombatGASComponent]
    DA2[UBossPhaseDataAsset\n3阶段阈值/弱点/护盾] -->|EnterPhase| Boss[AAdvancedBossCharacter]
    Input[Enhanced Input\nLMB/RMB/Q/E/Shift] -->|InputTag| PASC
    PASC -->|DynamicSpecSourceTags| GA[Player Abilities\nCombo/Fire/Frost/Storm/Dodge]
    GA -->|FAdvancedEffectContext\nSetByCaller BaseDmg+Stagger| Exec[UExecCalc_AdvancedCombat]
    Exec -->|IncomingDamage + IncomingStagger| BAS[Boss UAdvancedAttributeSet]
    BAS -->|Stagger >= Max| Evt[Event.Boss.StaggerBreak]
    Evt -->|Trigger| StaggerGA[UGA_BossStaggered\n4s 1.5x易伤]
    BAS -->|OnDamageResolved| Boss
    BAS -->|OnOutOfHealth| GM[AAdvancedGameMode\nVictory/Defeat]
    PASC & Boss & GM -->|Read Only| HUD[AAdvancedHUD]
```

---

## 8. 重要代码解析

### 8.1 DataAsset 统一赋予技能并绑定 Dynamic InputTag

在 `AbilitySetDataAsset.cpp` 中，赋予每个技能时将配置的 `InputTag` 写入 `Spec.GetDynamicSpecSourceTags()`：

```cpp
for (const FAbilitySetEntry& Entry : GrantedAbilities)
{
    if (!Entry.AbilityClass) { continue; }
    FGameplayAbilitySpec Spec(Entry.AbilityClass, Entry.AbilityLevel, INDEX_NONE, SourceObject);
    if (Entry.InputTag.IsValid())
    {
        Spec.GetDynamicSpecSourceTags().AddTag(Entry.InputTag);
    }
    const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(Spec);
    if (OutHandles) { OutHandles->AbilityHandles.Add(Handle); }
}
```

### 8.2 输入 Tag 解耦路由

玩家角色按键时**不关心槽位里装的是什么技能**，只向 ASC 广播 `InputTag`：

```cpp
bool UCombatGASComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
    if (!InputTag.IsValid()) { return false; }
    for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
    {
        if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
        {
            return TryActivateAbility(Spec.Handle);
        }
    }
    return false;
}
```

### 8.3 Meta Attribute 驱动 Boss 破防 GameplayEvent

当 `IncomingStagger` 填满 `StaggerGauge` 时，AttributeSet 直接通过 GAS 事件系统唤醒 Boss 的受控破防技能 `UGA_BossStaggered`：

```cpp
if (NewStagger >= GetMaxStaggerGauge() && GetMaxStaggerGauge() > 0.f &&
    !TargetASC->HasMatchingGameplayTag(Demo08Tags::State_Boss_Staggered))
{
    SetStaggerGauge(0.f);
    FGameplayEventData EventData;
    EventData.EventTag = Demo08Tags::Event_Boss_StaggerBreak;
    TargetASC->HandleGameplayEvent(Demo08Tags::Event_Boss_StaggerBreak, &EventData);
    OnStaggerBreak.Broadcast();
}
```

---

## 9. Ability 激活流程

```mermaid
sequenceDiagram
    participant Input as Enhanced Input
    participant Player as AAdvancedPlayerCharacter
    participant ASC as UCombatGASComponent
    participant GA as UGA_AdvFireBurst
    participant Exec as UExecCalc_AdvancedCombat
    participant BossAS as Boss UAdvancedAttributeSet

    Input->>Player: 按下 RMB / 2
    Player->>ASC: AbilityInputTagPressed(InputTag.Adv.FireBurst)
    ASC->>GA: TryActivateAbility(SpecHandle)
    GA->>ASC: CommitAbility() (扣 20 Mana + 加 2.5s Cooldown GE)
    GA->>GA: 球形范围目标检测 (TeamId 过滤)
    GA->>Exec: 构造 FAdvancedEffectContext(Element=Fire) + SetByCaller
    Exec->>Exec: 检查 Frozen→Melt(2.0x) + Phase1弱点(1.5x) + Staggered(1.5x)
    Exec->>BossAS: 输出 IncomingDamage & IncomingStagger
    BossAS->>BossAS: 护盾吸收 -> 扣血 -> 累加失衡值
    GA->>ASC: EndAbility()
```

---

## 10. Gameplay Effect 应用流程

Demo08 中共有 15 个职责单一、可组合的 C++ GameplayEffect：
- **属性恢复与回能**：`UGE_AdvPassiveRegen`（Infinite Periodic 回蓝回体）、`UGE_AdvManaRestore`（Light Combo 命中 `+12 Mana`）
- **资源与冷却**：`UGE_AdvCostMana20`、`UGE_AdvCostStamina25`、`UGE_AdvCD_Fire` / `UGE_AdvCD_Frost` / `UGE_AdvCD_Storm` / `UGE_AdvCD_Dodge`
- **战斗状态、护盾与净化**：`UGE_AdvBurning`、`UGE_AdvFrozen`、`UGE_AdvShocked`（全部带 `Effect.Debuff`）、`UGE_AdvDodgeShield`（+40 护盾 + 0.45s `State.Invulnerable`）、`UGE_AdvCleanse`（净化 `Effect.Debuff`）、`UGE_AdvDeadState`
- **统一伤害入口**：`UGE_AdvCombatExec`（挂载 `UExecCalc_AdvancedCombat`）

---

## 11. Attribute 变化流程

1. **`PreAttributeChange`**：把 `Health`/`Mana`/`Stamina`/`Shield`/`StaggerGauge` 严格钳制在 `[0, Max]`。
2. **`PostGameplayEffectExecute`**：
   - `IncomingDamage`：清零 → 若 `Shield > 0` 先扣护盾再扣残余生命 → 广播 `OnDamageResolved(Instigator, TotalDmg, ReactionTag, bHitWeakness, RemainingHP)` → 若 `Health <= 0` 触发一次性 `OnOutOfHealth`。
   - `IncomingStagger`：清零 → 若未处于 `State.Boss.Staggered` 则累加 → 满槽归零并触发 `Event.Boss.StaggerBreak`。

---

## 12. Gameplay Tag 设计

| 层级前缀 | 代表 Tag | 职责 |
| :--- | :--- | :--- |
| `InputTag.Adv.*` | `LightCombo`, `FireBurst`, `FrostWave`, `StormStrike`, `DodgeShield` | 输入与具体技能解耦键 |
| `Ability.Adv.*` / `Ability.Boss.*` | `Combat`, `Boss.Strike`, `Boss.Staggered` | 互斥与取消分组（Dodge 取消所有 `Ability.Adv.Combat`） |
| `Cooldown.Adv.*` | `FireBurst`, `FrostWave`, `StormStrike`, `DodgeShield` | 冷却 GE 资产 Tag & HUD 倒计时查询 |
| `Damage.Element.*` | `Physical`, `Fire`, `Ice`, `Lightning` | 伤害属性与 Boss 阶段弱点匹配 |
| `Status.Element.*` + `Effect.Debuff` | `Burning`, `Frozen`, `Shocked` | 元素附着状态与统一净化过滤 |
| `State.*` | `Invulnerable`, `Boss.Phase1/2/3`, `Boss.Staggered`, `Dead` | 战斗状态机与技能阻塞条件 |
| `Event.Boss.StaggerBreak` | — | 破防 GameplayEvent 触发键 |

---

## 13. GAS 运行机制（关键交互流程）

```mermaid
flowchart LR
    P1["Phase 1: Frost Sentinel\nWeak=Fire"] -->|"HP <= 65%\n+120 Shield"| P2["Phase 2: Storm Sovereign\nWeak=Ice"]
    P2 -->|"HP <= 30%\n+150 Shield"| P3["Phase 3: Solar Cataclysm\nWeak=Lightning"]
    P3 -->|"HP == 0"| Win["State.Dead -> Match Victory"]

    Hit["玩家任意攻击命中"] -->|"IncomingStagger"| Gauge["StaggerGauge >= 100"]
    Gauge -->|"HandleGameplayEvent"| Break["UGA_BossStaggered\n4s 暂停AI + 1.5x易伤"]
    Break -->|"4s WaitDelay 结束"| Resume["恢复 Boss AI 行动"]
```

---

## 14. 为什么采用这种架构？

- **新增职业/技能零入侵角色类**：只需新建一个 `UAbilitySetDataAsset`，填好技能列表和 `InputTag`，`AAdvancedPlayerCharacter` 和 `AAdvancedHUD` 会自动适配动作栏和输入路由。
- **战斗规则集中于单点**：所有乘区（护甲、弱点、反应、破防、无敌）只在 `UExecCalc_AdvancedCombat` 一处维护，杜绝“护盾扣了但弱点没乘”、“无敌帧仍触发反应”等常见 Bug。
- **Boss 阶段与破防完全事件驱动**：零 Tick 轮询检查血量或失衡条，全部由属性回调与 `GameplayEvent` 精确触发。

---

## 15. 如果不用 GAS 会怎么实现？

传统做法通常会在 `BossCharacter::Tick()` 里塞满 `if (HP < 0.65f && !bPhase2)`、`if (Stagger >= 100) { bStaggered = true; StaggerTimer = 4.0f; }`、`if (bIsFrozen && IncomingElem == Fire)` 等数百行耦合布尔状态，且玩家闪避取消攻击、净化 Debuff、冷却 UI 同步都需要手写定时器与互相引用，扩展到多职业/多人联机时维护成本呈指数级上升。

---

## 16. UE 编辑器运行方法

1. 编译 C++ 模块：
   ```powershell
   & "E:\UE_5.8\Engine\Build\BatchFiles\Build.bat" Demo08_AdvancedGameplayEditor Win64 Development -Project="e:\Dev\UEGASTutorial\Demo08_AdvancedGameplay\Demo08_AdvancedGameplay.uproject" -WaitMutex -FromMsBuild -NoUBA
   ```
2. 用 Unreal Engine 5.8.4 打开 `Demo08_AdvancedGameplay.uproject`，自动加载 `/Game/Maps/Map_Demo08`。
3. 点击 **Play (PIE)**，使用 `WASD` + `LMB/RMB/Q/E/Shift` 挑战三阶段 Boss，观察顶部 Boss 血条/阶段盾/失衡条与左下角 GAS 日志；胜负后按 `R` 重开。

---

## 17. 测试与验证方法

运行内置的两组 UE Automation Test：
```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo08_AdvancedGameplay\Demo08_AdvancedGameplay.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo08; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty" -stdout -FullStdOutLogOutput
```
验证项：
- `UEGASTutorial.Demo08.DataDrivenAndStaggerBreak`：验证 `UAdvancedAbilitySystemGlobals` 分配自定义 Context、DataAsset 授予 5 技能、`InputTag` 路由触发 Frost→Fire Melt + 弱点命中、`StaggerGauge` 满槽触发 `Event.Boss.StaggerBreak` → `State.Boss.Staggered`，以及 `DodgeShield` 净化 Burning 并赋予护盾和无敌帧。
- `UEGASTutorial.Demo08.BossPhasesAndVictory`：验证 Boss 血量跨越 65%/30% 自动切 Phase 2/Phase 3、刷新阶段护盾、切换元素弱点，以及击杀 Boss 后进入 `Victory` 状态。

---

## 18. 常见问题

1. **为什么 `FAdvancedEffectContext` 必须在 `DefaultGame.ini` 配置？**
   因为 `UAbilitySystemGlobals` 类声明为 `UCLASS(config = Game)`，若误写在 `DefaultEngine.ini`，引擎只会分配基类 `FGameplayEffectContext`，导致元素与弱点元数据丢失。
2. **为什么 HUD 底部 5 格技能栏能直接显示技能名和冷却？**
   `AAdvancedHUD` 直接读取 `Player->GetActiveAbilitySet()->GrantedAbilities` 中的 `DisplayName` 与 `CooldownTag`，再调用 `UCombatGASComponent::GetCooldownRemainingByTag()` 查询剩余冷却，实现了 UI 与技能逻辑的彻底解耦。

---

## 19. 本 Demo 学习总结

通过 `Demo08_AdvancedGameplay`，我们把前 7 个 Demo 拆解掌握的 GAS 机制真正融会贯通，组装成了一套**具备工业扩展潜力的轻量级 ARPG Gameplay Framework**。你现在已经具备从零设计中大型项目技能、状态、属性、事件与数据驱动配置架构的完整能力。

---

## 20. 下一阶段学习方向

完成全部 8 个 Demo 后，你可以继续向生产级架构深化：
- 将本 Demo 的 `UAbilitySetDataAsset` 与 **UE Modular Gameplay / GameFeature Plugins**（参考官方 Lyra 示例）结合，实现按关卡热插拔技能包。
- 为每个技能接入 **GameplayCue Notify Static/Actor**、Niagara 粒子与真实骨骼动画 Montage（AnimNotify 精准派发 `GameplayEvent` 命中帧）。
- 基于 Demo07 的网络复制模式，把 Demo08 的三阶段 Boss 战升级为 **4 人协作 Co-op Raid Boss**！
