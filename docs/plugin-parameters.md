# Infinite Collapse Delay 参数与自动化

[parameters.json](../effect_plugins/InfiniteCollapseDelay/parameters.json) 按注册顺序列出 32 个参数，包含持久 ID、英文宿主名、类型和实际默认值。源定义在 [Parameters.h](../effect_plugins/InfiniteCollapseDelay/Source/Parameters.h)，宿主注册在 [Processor.cpp](../effect_plugins/InfiniteCollapseDelay/Source/Processor.cpp)。

## 在 FL Studio 中控制

用混音器轨道和插槽定位实例，先调用 [plugins 模块](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/midi_scripting.htm) 的 `isValid` 和 `getPluginName` 核对目标。根据参数表的 `name`，用 `getParamCount` 与 `getParamName` 查找唯一匹配的宿主索引。参数表的数组下标不能直接作为宿主索引。实例或名称不匹配时跳过写入。

`getParamValue` 和 `setParamValue` 使用 0–1 归一化数值。写入前拒绝非有限值，将有限值限制到参数范围。

| 参数类型 | 转换方法 | 示例 |
| --- | --- | --- |
| float | `((x - min) / (max - min)) ** skew` | Collapse 72% 对应 0.72 |
| choice | 从零计数的选项序号除以选项数减一 | Algorithm 的 Dissolve 对应 2 / 5 |
| bool | 关闭为 0，开启为 1 | Sync 开启为 1 |

Sync 开启时用 Division 控制节拍，关闭时用 Time 控制毫秒。Link Times 关闭后，Right Division 和 Right Time 分别设置右声道。Ping Pong 会覆盖 Cross Feedback 的路由。Swell 为临时增强，写入 1 后记得写回 0。

## 修改与验证

在仓库根目录运行 [README 中的构建命令](../README.md)，然后运行 CollapseChecks 核对参数清单。修改参数定义后可用 `--export` 重新生成清单。发布后保留已有参数的 ID、英文名、注册顺序、类型、范围、步长、曲线和选项映射。新参数追加在末尾，避免影响已保存的工程和自动化。
