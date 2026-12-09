# Kane (esp32s3-kane) 固件烧录操作说明

本机环境与烧录参数固定如下，直接照抄即可。

## 0. 环境常量

| 项目 | 值 |
| --- | --- |
| 芯片 | ESP32-S3（8MB PSRAM，16MB Flash） |
| 串口 | COM20（拔插后端口号可能变化，用第 1 步确认） |
| IDF 路径 `IDF_PATH` | `E:\esp\v6.0.2\esp-idf` |
| 工具路径 `IDF_TOOLS_PATH` | `E:\Espressif`（注意不是 `Espressiff`，双 f 是错的） |
| Python 环境 | `E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe` |
| 波特率 | 460800（烧录）/ 115200（串口日志） |
| 固件目录 | `e:\xiaohui\xiaozhi-esp32-latest\build` |

关键烧录参数（来自 `build/flash_args`）：

```text
--flash-mode dio --flash-freq 80m --flash-size 16MB
```

## 1. 确认串口端口

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
```

或列出带描述的端口（找 `USB 串行设备` / VID_303A 的 Espressif 设备）：

```powershell
Get-PnpDevice -Class Ports | Select-Object Status, FriendlyName, InstanceId
```

## 2. 初始化 ESP-IDF 环境（每个新终端都要做一次）

esptool 需要正确的 PATH 与 Python 环境。推荐用 IDF 自带脚本导出环境：

```powershell
$env:IDF_TOOLS_PATH='E:\Espressif'
$env:IDF_PATH='E:\esp\v6.0.2\esp-idf'
$ps1 = & 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' 'E:\esp\v6.0.2\esp-idf\tools\activate.py' --export
. $ps1
```

验证环境是否生效：

```powershell
(Get-Command xtensa-esp32s3-elf-gcc -ErrorAction SilentlyContinue).Source
```

能打印出 gcc 路径即为成功。若只做烧录（不用编译器），也可跳过本步，直接用绝对路径调用 Python 模块（见下）。

## 3. 方式 A：一键烧录（推荐）

`merged-binary.bin` 已把全部镜像按地址合并，直接写到 `0x0` 即可：

```powershell
cd e:\xiaohui\xiaozhi-esp32-latest
& 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' -m esptool `
  --chip esp32s3 -p COM20 -b 460800 `
  --before default-reset --after hard-reset `
  write-flash 0x0 build\merged-binary.bin
```

看到 `Hash of data verified.` 即成功。`--after hard-reset` 会自动复位运行。

## 4. 方式 B：按分区分别烧录

需要单独更新某个分区（例如只换资源包）时使用。地址与文件对应关系如下：

| 地址 | 文件 | 说明 |
| --- | --- | --- |
| `0x0` | `build\bootloader\bootloader.bin` | 引导程序 |
| `0x8000` | `build\partition_table\partition-table.bin` | 分区表 |
| `0xd000` | `build\ota_data_initial.bin` | OTA 数据（首次烧录需写） |
| `0x20000` | `build\xiaozhi.bin` | 主程序（app） |
| `0x800000` | `build\generated_assets.bin` | 表情/皮肤等资源包 |

完整命令：

```powershell
cd e:\xiaohui\xiaozhi-esp32-latest
& 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' -m esptool `
  --chip esp32s3 -p COM20 -b 460800 `
  --before default-reset --after hard-reset `
  write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m `
  0x0     build\bootloader\bootloader.bin `
  0x8000  build\partition_table\partition-table.bin `
  0xd000  build\ota_data_initial.bin `
  0x20000 build\xiaozhi.bin `
  0x800000 build\generated_assets.bin
```

只烧录部分分区时，删掉不需要的「地址 + 文件」对即可，例如仅更新表情资源：

```powershell
& 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' -m esptool `
  --chip esp32s3 -p COM20 -b 460800 --after hard-reset `
  write-flash 0x800000 build\generated_assets.bin
```

## 5. 方式 C：idf.py（需先完成第 2 步环境初始化）

```powershell
cd e:\xiaohui\xiaozhi-esp32-latest
idf.py -p COM20 flash
```

等效于方式 B，`idf.py` 会读取 `build/flash_args` 自动带上正确的模式/频率/大小。

## 6. 查看运行日志

烧录后观察启动与联网日志：

```powershell
cd e:\xiaohui\xiaozhi-esp32-latest
idf.py -p COM20 monitor
```

退出监视：`Ctrl + ]`。

或用纯 Python 读取 45 秒日志（无需 idf.py）：

```powershell
cd e:\xiaohui\xiaozhi-esp32-latest
$code = @'
import serial, time
s = serial.Serial('COM20', 115200, timeout=0.5)
t0 = time.time()
while time.time() - t0 < 45:
    d = s.readline()
    if d:
        print(d.decode('utf-8', 'ignore'), end='', flush=True)
s.close()
'@
$code | & 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' -
```

正常启动的关键日志特征：

- `chip: ESP32-S3 ... 8MB PSRAM`
- `SKU=esp32s3-kane`（板型识别正确）
- LCD / ES8311 / ES7210 初始化成功，无 `panic` / `abort`

## 7. 擦除 Flash（可选，仅在需要恢复出厂时用）

```powershell
& 'E:\Espressif\python_env\idf6.0_py3.11_env\Scripts\python.exe' -m esptool `
  --chip esp32s3 -p COM20 -b 460800 erase-flash
```

注意：擦除会清掉 WiFi 配网信息，需要重新配网。

## 8. 网络配网（首次使用必需）

设备烧录后若没有已保存的 WiFi 配置，会进入配网模式：

1. 手机连接热点 `Xiaozhi-5281`（名称可能带后缀）。
2. 浏览器打开 `http://192.168.4.1`。
3. 选择并填入目标 WiFi 的 SSID 与密码，保存。

配网成功后设备会自动连接服务器，进入正常对话流程。

## 9. 常见问题

- **提示端口被占用 / 打不开 COM20**：先关闭 `idf.py monitor` 或其他串口工具再烧录，同一端口不能被两个程序同时占用。
- **找不到 COM20**：确认 USB 线插好、板子已上电；重新执行第 1 步确认实际端口号。ESP32-S3 的 USB-Serial/JTAG 端口号在重新插拔后可能改变。
- **`xtensa-esp32s3-elf-gcc` 找不到 / 构建报缺工具链**：第 2 步环境没导出成功，重新执行并验证。
- **烧录后反复重启或板型不是 kane**：确认烧的是 `e:\xiaohui\xiaozhi-esp32-latest\build\merged-binary.bin`，不要混用其他仓库（如 `esp32-jason-1-suping-202601`）的固件产物。
- **只改了资源包**：只需按方式 B 的最后一段单独烧 `0x800000`。

## 10. 让设备进入下载模式（烧录识别不到时）

多数情况 esptool 可自动复位进下载模式。若失败，手动操作：

1. 按住 `BOOT` 键不放。
2. 短按一下 `RST` 键。
3. 松开 `BOOT` 键，再执行烧录命令。
