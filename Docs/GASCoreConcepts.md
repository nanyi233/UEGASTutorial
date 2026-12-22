# GAS 核心概念速查手册（UE 5.8 版）

本文档作为 8 个 Demo 的公共概念索引，帮助学习者快速对齐 GAS 核心类的职责边界与 UE 5.8 现代 API。

---

## 1. 五大核心支柱

```mermaid
flowchart TB
    ASC["UAbilitySystemComponent (ASC)<br/>核心中枢：管理能力/效果/属性/标签/网络预测"]
    GA["UGameplayAbility (GA)<br/>可执行的行为与技能逻辑"]
    GE["UGameplayEffect (GE)<br/>数据化的属性修改与状态载体"]
    AS["UAttributeSet (AS)<br/>数值属性存储、钳制与复制"]
    TAG["FGameplayTag<br/>层级化状态/能力/事件标识"]
    GC["GameplayCue (GC)<br/>表现层：特效/音效/受击反馈"]
    AT["UAbilityTask (AT)<br/>GA 内的异步任务单元"]

    ASC --> GA
    ASC --> GE
    ASC --> AS
    ASC --> TAG
    GA -->|"创建并应用 Spec"| GE
    GA -->|"异步驱动"| AT
    GE -->|"修改 Attribute"| AS
    GE -->|"授予/移除 Tag"| TAG
    GE -->|"触发表现"| GC
    TAG -->|"阻塞/取消/条件"| GA
```

## 2. 核心类职责与关键机制

### 2.1 `UAbilitySystemComponent`（ASC）
- 通过 `IAbilitySystemInterface::GetAbilitySystemComponent()` 对外暴露，任何系统只需拿到 `AActor*` 即可通过 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor)` 解耦访问。
- 必须调用 `InitAbilityActorInfo(OwnerActor, AvatarActor)` 完成初始化：
  - 单机角色 / AI：`OwnerActor == AvatarActor == Character`
  - 联机玩家角色：`OwnerActor == APlayerState`，`AvatarActor == ACharacter`（角色重生时 ASC 与属性不会丢失）

### 2.2 `UAttributeSet` 与 Meta Attribute
- 每个属性使用 `FGameplayAttributeData` 存储 **BaseValue（永久基础值）** 与 **CurrentValue（含临时 Buff/Debuff 的当前值）**。
- 强烈推荐使用 **Meta Attribute（如 `IncomingDamage`、`IncomingXP`）**：
  - GameplayEffect 不直接扣减 `Health`，而是向 `IncomingDamage` 写入数值；
  - 在 `PostGameplayEffectExecute` 中集中处理护盾吸收、暴击提示、受击事件、血量钳制与死亡判定，并将 `IncomingDamage` 清零；
  - Meta Attribute **不需要网络复制**（仅在服务端计算，最终变化体现在复制的 `Health` 上）。

### 2.3 `UGameplayEffect`（UE 5.8 组件化设计）
- 三种持续策略：`Instant`（永久修改 BaseValue）、`HasDuration`（临时修改 CurrentValue 或周期触发）、`Infinite`（持续至手动移除）。
- UE 5.8 中使用 `UGameplayEffectComponent` 扩展行为：
  - `UTargetTagsGameplayEffectComponent`：向目标授予状态 Tag（如 `State.Stunned`、`Cooldown.Skill.Dash`）
  - `UAssetTagsGameplayEffectComponent`：标识 GE 自身的资产 Tag（如 `Effect.Debuff.Poison`、`Damage.Element.Fire`）
  - `UImmunityGameplayEffectComponent`：阻止匹配 `FGameplayEffectQuery` 的 GE 生效
  - `URemoveOtherGameplayEffectComponent`：应用时净化/驱散匹配查询的活跃 GE

### 2.4 `UGameplayAbility` 生命周期
1. `GiveAbility`（仅权威端）：将能力授予 ASC，返回 `FGameplayAbilitySpecHandle`。
2. `CanActivateAbility`：检查 Cost、Cooldown、ActivationRequired/BlockedTags。
3. `ActivateAbility`：执行前必须调用 `CommitAbility`（扣除资源并进入冷却）。
4. `AbilityTask` 异步推进（等待事件、延迟、目标选择、动画阶段）。
5. `EndAbility`（正常结束）或 `CancelAbility`（外部打断，设置 `bWasCancelled = true`）。

### 2.5 网络复制与预测（Demo07 重点）
- `ReplicationMode`：
  - `Minimal`：仅同步 GameplayTags 与 GameplayCues（适用于 AI）
  - `Mixed`：GE 仅同步给拥有者客户端，Tags/Cues 同步给所有人（适用于联机玩家）
  - `Full`：向所有客户端完整同步 GE（适用于单人或极小规模调试）
- `NetExecutionPolicy`：
  - `LocalPredicted`：客户端立即预测执行 + 服务端权威确认/回滚
  - `ServerOnly`：仅服务端执行（AI 技能、权威裁判逻辑）
  - `LocalOnly`：仅本地执行（纯本地视觉辅助）
