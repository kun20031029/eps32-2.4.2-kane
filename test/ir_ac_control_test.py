"""TDD tests for the Haier AC infrared control module (HAIER_AC176).

The firmware lives in main/boards/kane/esp32s3-kane-ir/. It builds the 22 byte
frame used by the Haier "AC176" remote variant, checksums it and pushes it out
through an RMT TX channel modulated with a 38 kHz carrier.

There is no native host C++ compiler on this machine, so (like
test/kane_ui_port_test.py) this file combines:

  1. logic mirrors of the pure frame-builder / field packer helpers, checked
     against the real captures published by IRremoteESP8266
     (test/ir_Haier_test.cpp), and
  2. integration checks that assert the real sources contain the expected
     wiring.

Usage: python test/ir_ac_control_test.py
"""

import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))

passed = 0
failed = 0


def check(cond, msg):
    global passed, failed
    if cond:
        passed += 1
    else:
        failed += 1
        print(f"FAIL: {msg}")


def read_source(rel_path):
    with open(os.path.join(ROOT, rel_path), "r", encoding="utf-8") as handle:
        return handle.read()


def check_file_contains(rel_path, needle, msg):
    try:
        content = read_source(rel_path)
    except OSError as err:
        check(False, f"{msg} (cannot read {rel_path}: {err})")
        return
    check(needle in content, f"{msg} (missing {needle!r} in {rel_path})")


BOARD_DIR = "main/boards/kane/esp32s3-kane-ir"

# ---------------------------------------------------------------------------
# Logic mirrors of the C++ frame builder
# ---------------------------------------------------------------------------

STATE_LENGTH = 22

MODEL_A = 0xA6
MODEL_B = 0x59
PREFIX2 = 0xB7

MIN_TEMP_C = 16
MAX_TEMP_C = 30
DEFAULT_TEMP_C = 25

# Byte 7 bits 5..7
MODE_CODES = {
    "auto": 0b000,
    "cool": 0b001,
    "dry": 0b010,
    "heat": 0b100,
    "fan": 0b110,
}

# Byte 5 bits 5..7
FAN_CODES = {
    "high": 0b001,
    "medium": 0b010,
    "low": 0b011,
    "auto": 0b101,
}

# Byte 12 bits 0..4
BUTTON_CODES = {
    "temp_up": 0,
    "temp_down": 1,
    "swing_v": 2,
    "swing_h": 3,
    "fan": 4,
    "power": 5,
    "mode": 6,
    "health": 7,
    "turbo": 8,
    "sleep": 0b01011,
    "timer": 0b10000,
    "lock": 0b10100,
    "cfab": 0b11010,
}

# Field layout: name -> (byte index, bit offset, bit count)
FIELDS = {
    "model": (0, 0, 8),
    "swing_v": (1, 0, 4),
    "temp": (1, 4, 4),
    "swing_h": (2, 5, 3),
    "health": (3, 1, 1),
    "timer_mode": (3, 5, 3),
    "power": (4, 6, 1),
    "off_timer_hrs": (5, 0, 5),
    "fan": (5, 5, 3),
    "off_timer_mins": (6, 0, 6),
    "turbo": (6, 6, 1),
    "quiet": (6, 7, 1),
    "on_timer_hrs": (7, 0, 5),
    "mode": (7, 5, 3),
    "on_timer_mins": (8, 0, 6),
    "sleep": (8, 7, 1),
    "extra_degree_f": (10, 0, 1),
    "use_fahrenheit": (10, 5, 1),
    "button": (12, 0, 5),
    "lock": (12, 5, 1),
    "prefix2": (14, 0, 8),
    "fan2": (16, 6, 2),
}

SUM_INDEX = 13
SUM2_INDEX = 21


def set_field(buf, byte_index, bit_offset, bit_count, value):
    mask = ((1 << bit_count) - 1) << bit_offset
    buf[byte_index] = (buf[byte_index] & ~mask) | ((value << bit_offset) & mask)


def get_field(buf, byte_index, bit_offset, bit_count):
    return (buf[byte_index] >> bit_offset) & ((1 << bit_count) - 1)


def set_named(buf, name, value):
    set_field(buf, *FIELDS[name], value)


def get_named(buf, name):
    return get_field(buf, *FIELDS[name])


def update_checksum(buf):
    """Sum is over bytes 0..12, Sum2 over bytes 14..20."""
    buf[SUM_INDEX] = sum(buf[:SUM_INDEX]) & 0xFF
    buf[SUM2_INDEX] = sum(buf[SUM_INDEX + 1:SUM2_INDEX]) & 0xFF
    return buf


def valid_checksum(buf):
    return (buf[SUM_INDEX] == sum(buf[:SUM_INDEX]) & 0xFF and
            buf[SUM2_INDEX] == sum(buf[SUM_INDEX + 1:SUM2_INDEX]) & 0xFF)


def state_reset():
    buf = [0] * STATE_LENGTH
    set_named(buf, "model", MODEL_A)
    set_named(buf, "prefix2", PREFIX2)
    set_named(buf, "temp", DEFAULT_TEMP_C - MIN_TEMP_C)
    set_named(buf, "health", 1)
    set_fan(buf, "auto")
    set_named(buf, "power", 1)
    set_named(buf, "button", BUTTON_CODES["power"])
    return update_checksum(buf)


def set_power(buf, on):
    set_named(buf, "button", BUTTON_CODES["power"])
    set_named(buf, "power", 1 if on else 0)
    return buf


def set_temp(buf, celsius):
    if celsius < MIN_TEMP_C or celsius > MAX_TEMP_C:
        return None
    old_temp = get_named(buf, "temp") + MIN_TEMP_C
    if old_temp == celsius:
        return buf
    button = BUTTON_CODES["temp_up"] if celsius > old_temp else BUTTON_CODES["temp_down"]
    set_named(buf, "button", button)
    set_named(buf, "temp", celsius - MIN_TEMP_C)
    return buf


def set_mode(buf, mode):
    if mode not in MODE_CODES:
        return None
    if mode in ("auto", "dry", "fan"):
        # Turbo/Quiet are only available in Cool/Heat.
        set_named(buf, "turbo", 0)
        set_named(buf, "quiet", 0)
    set_named(buf, "button", BUTTON_CODES["mode"])
    set_named(buf, "mode", MODE_CODES[mode])
    return buf


def set_fan(buf, fan):
    if fan not in FAN_CODES:
        return None
    code = FAN_CODES[fan]
    set_named(buf, "fan", code)
    set_named(buf, "fan2", 0 if fan == "auto" else code)
    set_named(buf, "button", BUTTON_CODES["fan"])
    return buf


# --- IR waveform -----------------------------------------------------------

HDR_MARK = 3000
HDR_SPACE = 3000
HDR_GAP = 4300
BIT_MARK = 520
ONE_SPACE = 1650
ZERO_SPACE = 650
END_SPACE = 0x7FFF  # trailing gap, capped so it fits a 15 bit RMT duration
CARRIER_HZ = 38000


def encode_frame(buf):
    """Return the flat (level, duration_us) pulse list an IR LED would emit."""
    pulses = [(1, HDR_MARK), (0, HDR_SPACE), (1, HDR_MARK), (0, HDR_GAP)]
    for byte in buf:
        for bit in range(7, -1, -1):  # MSB first
            pulses.append((1, BIT_MARK))
            pulses.append((0, ONE_SPACE if (byte >> bit) & 1 else ZERO_SPACE))
    pulses.append((1, BIT_MARK))
    pulses.append((0, END_SPACE))
    return pulses


# --- reference captures (IRremoteESP8266 test/ir_Haier_test.cpp) -----------

REAL_EXAMPLE = [
    0xA6, 0x86, 0x00, 0x00, 0x40, 0xA0, 0x00, 0x20, 0x00, 0x00, 0x00,
    0x00, 0x05, 0x31, 0xB7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB7,
]

TIMER_ON_30M = [
    0xA6, 0x82, 0x00, 0x40, 0x00, 0xA0, 0x00, 0x00, 0x1E, 0x00, 0x00,
    0x00, 0x10, 0x36, 0xB7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB7,
]

TIMER_OFF = [
    0xA6, 0x82, 0x00, 0x00, 0x40, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x10, 0x18, 0xB7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB7,
]

TIMER_OFF_THEN_ON = [
    0xA6, 0x82, 0x00, 0xA0, 0x40, 0xA0, 0x1E, 0x08, 0x00, 0x00, 0x00,
    0x00, 0x10, 0xDE, 0xB7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB7,
]

SET_MODEL_B = [
    0x59, 0x82, 0x00, 0x00, 0x40, 0x60, 0x00, 0xC0, 0x00, 0x00, 0x00,
    0x00, 0x1A, 0x55, 0xB7, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x77,
]

REFERENCE_FRAMES = [
    REAL_EXAMPLE,
    TIMER_ON_30M,
    TIMER_OFF,
    TIMER_OFF_THEN_ON,
    SET_MODEL_B,
]


# ---------------------------------------------------------------------------
# Tests: frame builder
# ---------------------------------------------------------------------------

def test_checksum_matches_reference_frames():
    for index, frame in enumerate(REFERENCE_FRAMES):
        copied = list(frame)
        # Recompute both checksum bytes from the payload and compare.
        copied[SUM_INDEX] = 0
        copied[SUM2_INDEX] = 0
        update_checksum(copied)
        check(copied[SUM_INDEX] == frame[SUM_INDEX],
              f"frame {index}: Sum byte is 0x{frame[SUM_INDEX]:02X}")
        check(copied[SUM2_INDEX] == frame[SUM2_INDEX],
              f"frame {index}: Sum2 byte is 0x{frame[SUM2_INDEX]:02X}")
        check(valid_checksum(frame), f"frame {index}: checksums validate")


def test_reference_frames_decode_as_documented():
    # RealExample: Power On, Button 5 (Power), Mode 1 (Cool), 24C, Fan 5 (Auto).
    real = REAL_EXAMPLE
    check(get_named(real, "model") == MODEL_A, "RealExample model A")
    check(get_named(real, "power") == 1, "RealExample power on")
    check(get_named(real, "button") == BUTTON_CODES["power"], "RealExample button power")
    check(get_named(real, "mode") == MODE_CODES["cool"], "RealExample mode cool")
    check(get_named(real, "temp") + MIN_TEMP_C == 24, "RealExample 24C")
    check(get_named(real, "fan") == FAN_CODES["auto"], "RealExample fan auto")
    check(get_named(real, "swing_v") == 6, "RealExample swing V = 6")
    check(get_named(real, "health") == 0, "RealExample health off")

    # On timer 00:30, power off, timer mode 2.
    check(get_named(TIMER_ON_30M, "power") == 0, "timer30m power off")
    check(get_named(TIMER_ON_30M, "button") == BUTTON_CODES["timer"], "timer30m button timer")
    check(get_named(TIMER_ON_30M, "timer_mode") == 0b010, "timer30m mode On")
    check(get_named(TIMER_ON_30M, "on_timer_hrs") == 0, "timer30m on hrs 0")
    check(get_named(TIMER_ON_30M, "on_timer_mins") == 30, "timer30m on mins 30")
    check(get_named(TIMER_ON_30M, "swing_v") == 2, "timer30m swing V middle")

    # Off timer / off timer then on timer 08:00.
    check(get_named(TIMER_OFF, "timer_mode") == 0b000, "timeroff no timers")
    check(get_named(TIMER_OFF_THEN_ON, "timer_mode") == 0b101, "offthenon timer mode")
    check(get_named(TIMER_OFF_THEN_ON, "off_timer_mins") == 30, "offthenon off mins 30")
    check(get_named(TIMER_OFF_THEN_ON, "on_timer_hrs") == 8, "offthenon on hrs 8")

    # Model B / Fahrenheit button frame.
    check(get_named(SET_MODEL_B, "model") == MODEL_B, "setmodelb model B")
    check(get_named(SET_MODEL_B, "button") == BUTTON_CODES["cfab"], "setmodelb button CFAB")
    check(get_named(SET_MODEL_B, "mode") == MODE_CODES["fan"], "setmodelb mode fan")
    check(get_named(SET_MODEL_B, "fan") == FAN_CODES["low"], "setmodelb fan low")
    check(get_named(SET_MODEL_B, "fan2") == FAN_CODES["low"], "setmodelb fan2 mirrors fan")


def test_state_reset_defaults():
    buf = state_reset()
    check(len(buf) == STATE_LENGTH, "state is 22 bytes")
    check(valid_checksum(buf), "reset state has valid checksums")
    check(get_named(buf, "model") == MODEL_A, "reset model A")
    check(get_named(buf, "prefix2") == PREFIX2, "reset prefix2 0xB7")
    check(get_named(buf, "power") == 1, "reset power on")
    check(get_named(buf, "temp") + MIN_TEMP_C == DEFAULT_TEMP_C, "reset 25C")
    check(get_named(buf, "health") == 1, "reset health on")
    check(get_named(buf, "fan") == FAN_CODES["auto"], "reset fan auto")
    check(get_named(buf, "button") == BUTTON_CODES["power"], "reset button power")


def test_set_power():
    buf = state_reset()
    set_power(buf, False)
    check(get_named(buf, "power") == 0, "power off clears bit 6 of byte 4")
    check(get_named(buf, "button") == BUTTON_CODES["power"], "power button recorded")
    set_power(buf, True)
    check(get_named(buf, "power") == 1, "power on sets bit 6 of byte 4")


def test_set_temp_clamps_and_records_button():
    buf = state_reset()
    check(set_temp(buf, 15) is None, "below 16C is rejected")
    check(set_temp(buf, 31) is None, "above 30C is rejected")

    set_temp(buf, 24)
    check(get_named(buf, "temp") + MIN_TEMP_C == 24, "24C encodes as 8")
    check(get_named(buf, "button") == BUTTON_CODES["temp_down"], "cooling records TempDown")

    set_temp(buf, 30)
    check(get_named(buf, "temp") == MAX_TEMP_C - MIN_TEMP_C, "30C is the maximum")
    check(get_named(buf, "button") == BUTTON_CODES["temp_up"], "heating records TempUp")

    # Same temperature is a no-op in the reference implementation.
    before = list(buf)
    set_temp(buf, 30)
    check(buf == before, "unchanged temperature leaves the frame alone")


def test_set_mode():
    for name, code in MODE_CODES.items():
        buf = state_reset()
        set_mode(buf, name)
        check(get_named(buf, "mode") == code, f"mode {name} -> {code}")
        check(get_named(buf, "button") == BUTTON_CODES["mode"], f"mode {name} records button")
    buf = state_reset()
    check(set_mode(buf, "eco") is None, "unknown mode is rejected")

    # Turbo/Quiet are cleared outside Cool/Heat.
    buf = state_reset()
    set_named(buf, "turbo", 1)
    set_named(buf, "quiet", 1)
    set_mode(buf, "auto")
    check(get_named(buf, "turbo") == 0, "auto mode clears turbo")
    check(get_named(buf, "quiet") == 0, "auto mode clears quiet")

    buf = state_reset()
    set_named(buf, "turbo", 1)
    set_mode(buf, "heat")
    check(get_named(buf, "turbo") == 1, "heat mode keeps turbo")


def test_set_fan():
    for name, code in FAN_CODES.items():
        buf = state_reset()
        set_fan(buf, name)
        check(get_named(buf, "fan") == code, f"fan {name} -> {code}")
        expected_fan2 = 0 if name == "auto" else code
        check(get_named(buf, "fan2") == expected_fan2, f"fan {name} -> fan2 {expected_fan2}")
        check(get_named(buf, "button") == BUTTON_CODES["fan"], f"fan {name} records button")
    buf = state_reset()
    check(set_fan(buf, "turbo") is None, "unknown fan speed is rejected")


def test_encode_frame_waveform():
    buf = state_reset()
    pulses = encode_frame(buf)
    # 2 header symbols (4 pulses) + 176 bits (352 pulses) + footer mark & gap.
    check(len(pulses) == 4 + STATE_LENGTH * 8 * 2 + 2, "waveform pulse count")
    check(pulses[0] == (1, HDR_MARK), "starts with the 3000us header mark")
    check(pulses[1] == (0, HDR_SPACE), "header space is 3000us")
    check(pulses[2] == (1, HDR_MARK), "second header mark is 3000us")
    check(pulses[3] == (0, HDR_GAP), "header gap is 4300us")
    check(pulses[-2] == (1, BIT_MARK), "trailing mark is 520us")
    check(pulses[-1] == (0, END_SPACE), "trailing gap is capped to a 15 bit duration")

    # First data byte is Model A (0xA6 = 1010 0110) and is sent MSB first.
    # Each data bit occupies a mark and the following space.
    first_byte_bits = [1 if pulses[i][1] == ONE_SPACE else 0 for i in range(5, 4 + 16, 2)]
    check(first_byte_bits == [1, 0, 1, 0, 0, 1, 1, 0], "0xA6 is transmitted MSB first")
    for pulse in pulses[4:4 + 16:2]:
        check(pulse[0] == 1 and pulse[1] == BIT_MARK, "every data bit starts with a 520us mark")


def test_round_trip_after_operations():
    """Build a "heat 24C fan high" frame and compare it against the reference."""
    buf = state_reset()
    update_checksum(buf)
    # Reference frame for the disabled BuildKnownState expectation: same header
    # layout, but IRremoteESP8266 marks it disabled, so only validate the fields
    # we are confident about.
    set_temp(buf, 24)
    set_mode(buf, "heat")
    set_fan(buf, "high")
    update_checksum(buf)
    check(len(buf) == STATE_LENGTH, "frame stays 22 bytes")
    check(valid_checksum(buf), "frame checksums after edits")
    check(get_named(buf, "temp") + MIN_TEMP_C == 24, "temp 24C")
    check(get_named(buf, "mode") == MODE_CODES["heat"], "mode heat")
    check(get_named(buf, "fan") == FAN_CODES["high"], "fan high")
    check(get_named(buf, "fan2") == FAN_CODES["high"], "fan2 high")
    check(get_named(buf, "button") == BUTTON_CODES["fan"], "last button is fan")
    check(get_named(buf, "power") == 1, "power stays on")
    check(get_named(buf, "health") == 1, "health stays on")


# ---------------------------------------------------------------------------
# Integration checks: the module must be wired into the real sources
# ---------------------------------------------------------------------------

def test_board_config_declares_ir_pin():
    rel = f"{BOARD_DIR}/config.h"
    check_file_contains(rel, "#define IR_TX_GPIO", "board config defines the IR TX pin")
    check_file_contains(rel, "GPIO_NUM_4", "IR TX pin placeholder is GPIO 4")


def test_board_variant_registered():
    check_file_contains(f"{BOARD_DIR}/config.json", '"manufacturer": "kane"',
                        "config.json keeps the kane manufacturer")
    check_file_contains(f"{BOARD_DIR}/config.json", '"type": "esp32s3-kane-ir"',
                        "config.json declares the new variant type")
    check_file_contains(f"{BOARD_DIR}/config.json", '"name": "esp32s3-kane-ir"',
                        "config.json declares the variant build name")
    check_file_contains("main/Kconfig.projbuild", "config BOARD_TYPE_ESP32S3_KANE_IR",
                        "Kconfig offers the new board type")
    check_file_contains("main/CMakeLists.txt", "CONFIG_BOARD_TYPE_ESP32S3_KANE_IR",
                        "CMakeLists maps the new board type")
    check_file_contains("main/CMakeLists.txt", '"kane/esp32s3-kane-ir"',
                        "CMakeLists points at the new board directory")


def test_ir_controller_uses_rmt():
    rel = f"{BOARD_DIR}/ir_ac_controller.cc"
    check_file_contains(rel, "rmt_new_tx_channel", "creates an RMT TX channel")
    check_file_contains(rel, "rmt_new_copy_encoder", "installs the copy encoder")
    check_file_contains(rel, "rmt_apply_carrier", "modulates the carrier")
    check_file_contains(rel, "rmt_enable", "enables the channel")
    check_file_contains(rel, "rmt_transmit", "transmits the frame")
    check_file_contains(rel, "rmt_tx_wait_all_done", "waits for the frame to finish")
    check_file_contains(rel, "kHaierAcCarrierHz = 38000", "carrier is 38kHz")
    check_file_contains(rel, "kHaierAcHdrMark = 3000", "header mark is 3000us")
    check_file_contains(rel, "kHaierAcHdrGap = 4300", "header gap is 4300us")
    check_file_contains(rel, "kHaierAcBitMark = 520", "bit mark is 520us")
    check_file_contains(rel, "kHaierAcOneSpace = 1650", "one space is 1650us")
    check_file_contains(rel, "kHaierAcZeroSpace = 650", "zero space is 650us")
    check_file_contains(rel, "IR_TX_GPIO", "controller uses the board IR pin")
    check_file_contains(rel, "kHaierAc176StateLength = 22", "frame length is 22 bytes")


def test_ir_controller_checksums():
    rel = f"{BOARD_DIR}/ir_ac_controller.cc"
    check_file_contains(rel, "kHaierAcSumIndex = 13", "Sum lives in byte 13")
    check_file_contains(rel, "kHaierAcSum2Index = 21", "Sum2 lives in byte 21")
    check_file_contains(rel, "UpdateChecksum", "checksums are recalculated before sending")


def test_mcp_tools_registered():
    rel = f"{BOARD_DIR}/mcp_controller.cc"
    check_file_contains(rel, "self.ac.set_power", "power tool is registered")
    check_file_contains(rel, "self.ac.set_temperature", "temperature tool is registered")
    check_file_contains(rel, "self.ac.set_mode", "mode tool is registered")
    check_file_contains(rel, "self.ac.set_fan", "fan tool is registered")
    check_file_contains(rel, "kPropertyTypeBoolean", "power takes a boolean")
    check_file_contains(rel, "kPropertyTypeInteger", "temperature takes an integer")
    check_file_contains(rel, "InitializeMCPController", "board entry point exists")


def test_board_wires_the_controller():
    rel = f"{BOARD_DIR}/esp32s3_kane_ir.cc"
    check_file_contains(rel, "IrAcController", "board uses the IR controller")
    check_file_contains(rel, "InitializeMCPController()", "board initialises the MCP tools")
    check_file_contains(rel, "DECLARE_BOARD(ESP32S3KaneIrBoard)", "board registers itself")
    check_file_contains(rel, "ESP32S3_KANE_IR", "board has its own log tag")


def test_cmake_pulls_in_rmt_driver():
    check_file_contains("main/CMakeLists.txt", "esp_driver_rmt",
                        "esp_driver_rmt is added to the component requirements")


def main():
    test_checksum_matches_reference_frames()
    test_reference_frames_decode_as_documented()
    test_state_reset_defaults()
    test_set_power()
    test_set_temp_clamps_and_records_button()
    test_set_mode()
    test_set_fan()
    test_encode_frame_waveform()
    test_round_trip_after_operations()
    test_board_config_declares_ir_pin()
    test_board_variant_registered()
    test_ir_controller_uses_rmt()
    test_ir_controller_checksums()
    test_mcp_tools_registered()
    test_board_wires_the_controller()
    test_cmake_pulls_in_rmt_driver()

    print(f"Passed: {passed}, Failed: {failed}")
    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()
