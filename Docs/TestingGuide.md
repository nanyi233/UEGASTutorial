# 测试与验证指南（Testing Guide）

本教程为每个 Demo 提供 **双轨验证方法**：
1. **自动化引擎内验收测试（UE 5.8 Automation Framework）**：可在命令行无人值守重复执行，真实驱动 `UWorld`、角色、ASC、GA、GE、Attribute、Tag、AI 与胜负状态。
2. **UE 编辑器交互式 PIE 玩法验证**：供学习者在编辑器中亲手操作体验，配合 `showdebug abilitysystem` 实时观察 GAS 内部状态。

---

## 1. 在 UE 编辑器中交互式测试（PIE）

1. 使用 **Unreal Engine 5.8** 打开目标目录中的 `DemoXX_*.uproject`。
2. 默认启动地图即为 `Content/Maps/Map_DemoXX.umap`。
3. 点击工具栏 **Play (Alt + P)** 进入游戏。
4. 按 `~` 打开控制台，输入以下 GAS 官方调试命令观察实时状态：
   - `showdebug abilitysystem` — 显示当前目标的 Attributes、Active GameplayEffects、Granted Abilities 与 Owned GameplayTags
   - `AbilitySystem.Debug.NextTarget` — 切换调试目标（如切换到敌人或 Boss 查看其 Debuff 与属性变化）
   - `AbilitySystem.Debug.NextCategory` — 在 Attributes / GameplayEffects / Abilities 三个调试面板间切换

## 2. 自动化测试验证标准

每个 Demo 均内置 `UEGASTutorial.DemoXX.*` 测试套件，覆盖：
- **基础配置验证**：地图存在、GameMode 与 ASC 初始化正确、GameplayTags 全部有效注册
- **GAS 核心机制验证**：GA 激活/拒绝/取消、Cost 扣除、Cooldown 阻塞、GE 堆叠/刷新/免疫/净化、ExecCalc 数值公式、GameplayEvent 连招窗口、元素反应触发、网络属性复制等
- **完整玩法循环验证**：模拟真实战斗流程直至胜利与失败结束条件触发，确认状态重置/重开逻辑正常

## 3. Demo07 多人联机测试方法

### 编辑器内联机 PIE
1. 在工具栏 Play 旁边的下拉菜单中设置：
   - **Number of Players**: `2`
   - **Net Mode**: `Play As Listen Server`（或 `Play As Client` 启动独立 Dedicated Server）
2. 启动后将同时弹出 Server 窗口与 Client 窗口，可直观验证：
   - 客户端预测技能立即响应 vs 服务端权威扣血
   - 双端 HP / Mana / Tag / GameplayCue 完全一致
   - 击杀计数与重生（PlayerState 上的 ASC 状态持久化）

### 命令行双实例联机测试
1. 启动 Listen Server / Server 实例并监听本地端口；
2. 启动 Client 实例通过 `127.0.0.1` 连接并运行联机同步检查与日志校验。
