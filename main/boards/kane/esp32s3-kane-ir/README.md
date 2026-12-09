# ESP32S3 Kane IR

Same hardware as `kane/esp32s3-kane`, plus an infrared transmitter for controlling a Haier
air conditioner (HAIER_AC176 protocol, 22 byte frame) over an RMT TX channel with a 38 kHz
carrier.

Wiring (IR LED + NPN driver, e.g. S8050):

```
GPIO4 --[ 220R ]-- S8050 base
                  S8050 collector -- IR LED anode
                  IR LED cathode --[ 10R ]-- 3V3
                  S8050 emitter  -- GND
```

`IR_TX_GPIO` currently defaults to `GPIO_NUM_4` in `config.h`; change it to the pin you
actually wired the IR LED to.

Exposed MCP tools: `self.ac.set_power`, `self.ac.set_temperature`, `self.ac.set_mode`,
`self.ac.set_fan`, `self.ac.get_status`.

Build example:

```powershell
python scripts/build.py kane/esp32s3-kane-ir --name esp32s3-kane-ir
```

Tests:

```powershell
python test/ir_ac_control_test.py
```
