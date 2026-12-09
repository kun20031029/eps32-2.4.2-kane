# ESP32-S3 Jason 适配与刷机说明

本文档用于指导用户基于小智开源最新版本，将固件适配到当前 `ESP32-S3 Jason` 硬件，并完成基础对话功能验证与真机刷机。

适用目标：

- 基于 `xiaozhi-esp32` 最新版本进行二次适配
- 连接当前 `ESP32-S3 Jason` 硬件
- 实现基础语音对话能力
- 生成并刷写可用固件

## 1. 适配目标与范围

本次适配目标是先打通最小可用链路：

- 屏幕可正常点亮并显示基础界面
- 按键可触发对话或配网
- 音频输入输出可正常初始化
- 可通过 Wi-Fi 或 ML307 进入网络连接流程
- 可连接小智服务端完成基础语音对话

当前文档以“先可用、再扩展”为原则，优先适配以下基础模块：

- ES8311 + ES7210 音频链路
- ST7789 SPI 屏幕
- BOOT 按键
- 板载 LED
- 背光控制
- ML307 双网络框架

未纳入本次基础适配范围的内容：

- 旧项目中的天气界面定制
- 相机业务流程定制
- 电池显示与复杂电源管理
- 客制化 UI 页面和业务逻辑

## 2. 当前适配后的关键文件

本次已在小智最新仓库中新增 `ESP32-S3 Jason` 板卡目录：

`main/boards/jason/esp32s3-jason/`

其中关键文件如下：

- `main/boards/jason/esp32s3-jason/config.h`
  - 定义硬件引脚、音频参数、显示参数、ML307 UART 参数
- `main/boards/jason/esp32s3-jason/esp32s3_jason.cc`
  - 板级初始化入口，接入音频、显示、按键、LED、双网络能力
- `main/boards/jason/esp32s3-jason/config.json`
  - 定义板型信息、目标芯片、分区表与构建参数
- `main/boards/jason/esp32s3-jason/README.md`
  - 板级编译示例

另外，还需要在主线注册板型：

- `main/Kconfig.projbuild`
- `main/CMakeLists.txt`

## 3. 当前硬件配置摘要

### 3.1 音频配置

- 输入采样率：`24000`
- 输出采样率：`24000`
- 参考信号输入：`AUDIO_INPUT_REFERENCE = true`

I2S 引脚：

- `MCLK = GPIO41`
- `WS = GPIO39`
- `BCLK = GPIO40`
- `DIN = GPIO42`
- `DOUT = GPIO38`

Codec I2C：

- `SDA = GPIO13`
- `SCL = GPIO12`
- `ES8311 = 默认地址`
- `ES7210 = 0x82`

### 3.2 显示配置

- 屏幕型号：`ST7789`
- 分辨率：`240 x 320`
- `MOSI = GPIO47`
- `SCLK = GPIO48`
- `DC = GPIO21`
- `RST = GPIO14`
- `BL = GPIO45`
- SPI 时钟：`20MHz`
- SPI 模式：`3`

### 3.3 交互与网络

- `BOOT 按键 = GPIO0`
- `LED = GPIO2`
- `ML307 TX = GPIO43`
- `ML307 RX = GPIO44`

## 4. 板级逻辑说明

当前板级实现基于 `DualNetworkBoard`，核心逻辑如下：

- 单击 `BOOT`
  - 如果设备启动阶段尚未连上 Wi-Fi，则进入配网
  - 否则切换对话状态
- 长按 `BOOT`
  - 在启动阶段或配网阶段切换网络类型
- 双击 `BOOT`
  - 当开启 `CONFIG_USE_DEVICE_AEC` 时切换 AEC 状态

初始化顺序：

1. 初始化音频 Codec I2C
2. 初始化 LCD 所需 SPI
3. 初始化 ST7789 屏幕
4. 初始化按钮事件
5. 初始化背光
6. 初始化 LED
7. 交由小智应用框架进入网络与对话流程

## 5. 如何基于小智开源进行适配改造

如果用户要把自己的硬件改造成“小智能跑基础对话”的版本，建议按下面顺序操作。

### 5.1 新建独立板型，不要覆盖原板卡

不要直接修改小智已有官方板型。正确方式是新增一个独立板卡目录，例如：

```text
main/boards/jason/esp32s3-jason/
```

原因：

- 避免后续 OTA 被官方同名板卡覆盖
- 保持固件上报的 `type` 唯一
- 便于后续量产和版本管理

### 5.2 先确认 4 类硬件信息

在开始写代码前，至少先确认以下内容：

1. 音频 Codec 型号和 I2S 引脚
2. 屏幕型号、SPI 引脚、分辨率、颜色顺序
3. 按键、LED、背光、电源控制引脚
4. 网络方式是纯 Wi-Fi 还是 Wi-Fi + 4G

如果这些信息不清晰，固件即使能编译也很难在真机上工作。

### 5.3 编写 `config.h`

在 `config.h` 中完成硬件资源映射：

- 音频采样率
- I2S 引脚
- Codec I2C 引脚
- 屏幕参数
- 按键与 LED 引脚
- 4G 模组 UART 引脚

### 5.4 编写板级实现文件

在 `xxx_board.cc` 中完成：

- I2C 初始化
- SPI 初始化
- 音频 Codec 接入
- 显示驱动实例化
- 按键事件映射
- 背光、LED、网络板基类接入

### 5.5 补充 `config.json`

`config.json` 至少要包含：

- `manufacturer`
- `type`
- `target`
- `builds`

当前 Jason 板示例：

```json
{
  "manufacturer": "jason",
  "type": "esp32s3-jason",
  "target": "esp32s3",
  "builds": [
    {
      "name": "esp32s3-jason",
      "sdkconfig_append": [
        "CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y",
        "CONFIG_ESP_CONSOLE_SECONDARY_NONE=y",
        "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME=\"partitions/v2/16m.csv\""
      ]
    }
  ]
}
```

### 5.6 注册板型

需要同时修改：

- `main/Kconfig.projbuild`
- `main/CMakeLists.txt`

分别完成：

- 在板型选择里增加 `CONFIG_BOARD_TYPE_ESP32S3_JASON`
- 在 CMake 中把它映射到 `jason/esp32s3-jason`

### 5.7 编译验证

在仓库根目录执行：

```powershell
python scripts/build.py jason/esp32s3-jason --name esp32s3-jason
```

编译成功后，会在 `build/` 目录下生成刷机文件。

## 6. 当前可用刷机文件

当前编译成功后，刷机文件位于：

- `E:\xiaohui\xiaozhi-esp32-latest\build\bootloader\bootloader.bin`
- `E:\xiaohui\xiaozhi-esp32-latest\build\partition_table\partition-table.bin`
- `E:\xiaohui\xiaozhi-esp32-latest\build\ota_data_initial.bin`
- `E:\xiaohui\xiaozhi-esp32-latest\build\xiaozhi.bin`
- `E:\xiaohui\xiaozhi-esp32-latest\build\generated_assets.bin`

对应刷写地址如下：

| 地址 | 文件 |
|---|---|
| `0x0` | `bootloader\bootloader.bin` |
| `0x8000` | `partition_table\partition-table.bin` |
| `0xD000` | `ota_data_initial.bin` |
| `0x20000` | `xiaozhi.bin` |
| `0x800000` | `generated_assets.bin` |

刷机参数：

- Chip: `ESP32-S3`
- Flash Mode: `DIO`
- Flash Freq: `80MHz`
- Flash Size: `16MB`

## 7. 使用 ESP32-S3 Flash Download Tool 刷机

### 7.1 准备工作

需要准备：

- 一台 Windows 电脑
- `ESP32-S3 Flash Download Tool`
- 数据线
- 当前硬件设备
- 上述 5 个刷机文件

### 7.2 工具参数设置

打开 `Flash Download Tool` 后，选择：

- `ChipType = ESP32-S3`
- `WorkMode = Develop`
- `LoadMode = UART`

在主界面中添加以下文件和地址：

| 勾选 | 文件路径 | 地址 |
|---|---|---|
| 是 | `E:\xiaohui\xiaozhi-esp32-latest\build\bootloader\bootloader.bin` | `0x0` |
| 是 | `E:\xiaohui\xiaozhi-esp32-latest\build\partition_table\partition-table.bin` | `0x8000` |
| 是 | `E:\xiaohui\xiaozhi-esp32-latest\build\ota_data_initial.bin` | `0xD000` |
| 是 | `E:\xiaohui\xiaozhi-esp32-latest\build\xiaozhi.bin` | `0x20000` |
| 是 | `E:\xiaohui\xiaozhi-esp32-latest\build\generated_assets.bin` | `0x800000` |

下方参数建议填写：

- `SPI SPEED = 80MHz`
- `SPI MODE = DIO`
- `FLASH SIZE = 16MB`
- `BAUD = 115200` 或 `460800`

建议第一次先用 `115200`，刷通后再提升到 `460800`。

### 7.3 进入下载模式

如果设备不能自动进入下载模式，可以手动操作：

1. 按住 `BOOT`
2. 再按一下 `RST`
3. 松开 `RST`
4. 最后松开 `BOOT`
5. 在工具中点击 `START`

### 7.4 刷机完成后的预期表现

刷机成功后，设备上电应至少具备以下现象：

- 屏幕点亮
- 串口有正常启动日志
- 按键有响应
- 音频初始化无报错
- 能进入 Wi-Fi 配网或网络初始化流程

## 8. 命令行刷机方式

如果不使用图形工具，也可以直接使用 `esptool`：

在仓库根目录执行：

```powershell
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 build\bootloader\bootloader.bin 0x8000 build\partition_table\partition-table.bin 0xd000 build\ota_data_initial.bin 0x20000 build\xiaozhi.bin 0x800000 build\generated_assets.bin
```

或者在 `build` 目录执行：

```powershell
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash "@flash_args"
```

## 9. 刷机后如何验证基础对话

建议按下面顺序验证：

1. 观察串口启动日志，确认没有明显初始化失败
2. 确认屏幕是否正常显示
3. 单击 `BOOT`，确认是否能触发配网或对话
4. 确认麦克风是否正常采集
5. 确认扬声器是否能播报
6. 让设备连接小智服务端后，做一次基础语音问答

推荐至少验证以下用例：

- 设备启动
- Wi-Fi 配网
- 语音唤醒或按键唤醒
- 一问一答对话
- 重启后再次联网

## 10. 常见问题

### 10.1 能启动但黑屏

重点检查：

- `DISPLAY_MOSI_PIN`
- `DISPLAY_SCLK_PIN`
- `DISPLAY_DC_PIN`
- `DISPLAY_RESET_PIN`
- `DISPLAY_WIDTH / DISPLAY_HEIGHT`
- `DISPLAY_INVERT_COLOR`
- `DISPLAY_RGB_ORDER`
- `DISPLAY_SPI_MODE`

### 10.2 能开机但没声音

重点检查：

- ES8311 / ES7210 地址是否正确
- I2S 引脚方向是否正确
- MCLK 是否需要输出
- `AUDIO_INPUT_REFERENCE` 是否符合硬件设计

### 10.3 按键没反应

重点检查：

- `BOOT_BUTTON_GPIO`
- 按键电平是否和驱动预期一致
- 是否和下载口复用产生冲突

### 10.4 4G 不工作

重点检查：

- `ML307_TX_PIN / ML307_RX_PIN`
- 模组供电和开机时序
- 是否需要额外 PWRKEY 控制逻辑

### 10.5 刷机成功但界面资源异常

请确认 `generated_assets.bin` 已一并刷入。  
最新小智主线的字体和图标资源包含在该文件中，遗漏后容易出现显示异常。

## 11. 后续扩展建议

基础对话跑通后，再考虑逐步补齐以下能力：

- 天气页面与自定义 UI
- 摄像头采集与视觉业务
- 电池检测与功耗管理
- 待机策略
- OTA 发布流程
- 量产烧录包整理

建议始终坚持“先基础可用，再业务增强”的顺序，这样适配效率更高，问题也更容易定位。

