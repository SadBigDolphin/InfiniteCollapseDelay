# Infinite Collapse Delay

**Melancholy Dolphin** · Windows x64 · VST3 · v0.1.0

[下载 Windows VST3（ZIP）](https://github.com/SadBigDolphin/InfiniteCollapseDelay/releases/download/v0.1.0/InfiniteCollapseDelay-0.1.0-Windows-x64.zip) · [发行说明](https://github.com/SadBigDolphin/InfiniteCollapseDelay/releases/tag/v0.1.0) · [高级面板](preview/Advanced.png) · [参数表](effect_plugins/InfiniteCollapseDelay/parameters.json)

A stereo delay for shoegaze, blackgaze and experimental guitar. Keep the first echo in time, then let each repeat diffuse into a wider, softer layer of sound.

![Infinite Collapse Delay 主界面](preview/Main.png)

先弹一个开放和弦，再上下拖动黑洞。**Feedback** 决定回声重复多久，**Collapse** 决定后续回声如何从清晰的拨弦渐渐融成声墙。支持单声道、单声道转立体声和立体声，干声路径不增加延迟。

## 在 FL Studio 中使用

1. 解压 ZIP，把整个 `Infinite Collapse Delay.vst3` 文件夹放进 `C:\Program Files\Common Files\VST3\`。保留 Contents 目录。重新扫描插件，在 Mixer 插槽加载 Infinite Collapse Delay。
2. 先把它放在箱体模拟后、长混响前。用 Flowers in Static 弹一个开放和弦，保持 Feedback 不动，上下拖动黑洞或 Collapse 旋钮。注意第二声之后的音头如何散开。
3. 轮拨试 White Funeral。调高 Duck 可以让旋律更清楚，低频拥挤时打开 Advanced 提高 Low Cut。想听饱和与漂移，可低音量试 Everything Collapses。
4. 用发送轨时将 Mix 设为 100% 并开启 Mix Lock。预设保留 Input、Output、Mix Lock 和 Bypass，释放 Hold 和 Swell。预设菜单显示 Custom 时，当前声音仍随工程保存。
5. 悬停看提示，双击旋钮或滑条恢复默认值。右下角拖动缩放，Advanced 展开第二层面板。WET 表显示混合之前的回声峰值，最终输出仍可能过载。

## 控件

- **Time** 决定首声时刻。Sync 开启时旋钮选择节拍，D 为附点，T 为三连音。没有宿主速度时使用 120 BPM，实际延迟限制在 10–4000 ms。变速或换时值采用 25 ms 双读头过渡。
- **Feedback** 延长重复，**Collapse** 在后续重复上逐步增加五级全通扩散。Feedback 为零且未按 Swell 时，Collapse 不改变第一声。**Drift** 驱动反馈中的慢速摇摆、快速抖动和独立随机游走。
- **Tone** 调整湿声亮度，**Width** 控制湿声立体声宽度，**Duck** 在演奏时压低湿声，**Mix** 在干湿之间线性混合。
- **Hold** 循环延迟线当前内容，阻止新输入进入。建议在回声响起后使用，解除后恢复写入。**Swell** 按住时临时增强扩散、反馈和漂移，松开回到旋钮值。工程保存控制状态，不保存延迟线里的临时音频。若在 Hold 开启时重载工程，先关闭 Hold 再演奏。
- **Advanced** 关闭 Link Times 后独立设置 Right Time。Cross Feedback 决定跨声道的反馈比例。Ping Pong 优先于此比例，将输入合并后先送到左侧再左右交替。Low Cut 在湿声与反馈分支共同生效，High Cut 只影响反馈。Size、Density、Saturation 调整扩散时间、密度和饱和。Wow Rate、Flutter、Wander 细调 Drift。Duck Attack 和 Duck Release 以毫秒设置避让速度。Input 和 Output 以 dB 调整增益。

## 模式和推荐预设

| 模式 | 预设 | 适合 |
| --- | --- | --- |
| Crystal | Pale September | 保持音准，清晰的附点分解 |
| Velvet | Strawberry Haze | 逐次变暗的柔和磁带声 |
| Dissolve | Flowers in Static、Sleep Forever | 和弦从离散回声过渡到声墙 |
| Blizzard | White Funeral、Winter Cathedral | 收紧低频，拨弦时额外避让湿声中频 |
| Backwards | Swallow the Sky | 交叠倒放，Time 决定窗口长度，首声时刻随窗口位置变化 |
| Ruins | Everything Collapses | 饱和、失稳的音高和收窄的频带 |

## 高级面板

![左右时值、反馈、扩散、调制和动态控制](preview/Advanced.png)

## 构建、验证与试听

使用 Visual Studio 2026 的 x64 C++ 桌面开发工具、CMake 和 JUCE 9.0.7。下列命令在同一个 PowerShell 窗口执行。已有 JUCE 时可跳过第二次 clone，并在配置命令后加上 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"`。只构建插件时保留 `InfiniteCollapseDelay_VST3` 目标即可，生成试听输入才需要 Node.js。

```powershell
git clone https://github.com/SadBigDolphin/InfiniteCollapseDelay.git
cd InfiniteCollapseDelay
git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git JUCE
```

在仓库根目录构建并运行测试。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target InfiniteCollapseDelay_VST3 CollapseChecks CollapseHost --parallel 1 -- /nr:false
$dir = "build/effect_plugins/InfiniteCollapseDelay"
& "$dir/Release/CollapseChecks.exe"
node effect_plugins/InfiniteCollapseDelay/Tests/Phrases.cjs "$dir/checks"
& "$dir/CollapseHost_artefacts/Release/CollapseHost.exe" "$dir/InfiniteCollapseDelay_artefacts/Release/VST3/Infinite Collapse Delay.vst3" "$dir/checks"
```

CollapseChecks 核对 [parameters.json](effect_plugins/InfiniteCollapseDelay/parameters.json)、自动化、状态、实例隔离、脉冲与反馈，生成界面截图。修改定义后可加 `--export` 重新导出参数表。发布后映射需保持兼容，见[工作区规范](docs/plugin-parameters.md)。

CollapseHost 用 JUCE VST3 宿主加载构建产物，在 checks 下输出三段 48 kHz / 24 bit 立体声 WAV。每段前 8 秒是合成吉他干声，后 8 秒是同一演奏加效果，按前 5 秒左声道 RMS 配平。Shoegaze 对应 Flowers in Static（80 BPM），Blackgaze 对应 White Funeral（180 BPM），Ruins 对应 Everything Collapses（850 ms）。这些测试不包含 FL Studio 实机验证或真实吉他录音。
