#include "ir_ac_controller.h"

#include <cstring>

#include <esp_log.h>
#include <esp_err.h>

#include "config.h"

#define TAG "IrAcController"

namespace {

// --- HAIER_AC176 frame layout ----------------------------------------------
// 22 bytes, each one a little endian bitfield. Byte 13 and byte 21 are the two
// checksums, byte 14 is a fixed prefix shared by the "176" variant.
constexpr size_t kHaierAc176StateLength = 22;
constexpr size_t kHaierAcSumIndex = 13;
constexpr size_t kHaierAcSum2Index = 21;

constexpr size_t kModelByte = 0;
constexpr size_t kTempByte = 1;
constexpr size_t kHealthByte = 3;
constexpr size_t kPowerByte = 4;
constexpr size_t kFanByte = 5;
constexpr size_t kTurboByte = 6;
constexpr size_t kQuietByte = 6;
constexpr size_t kModeByte = 7;
constexpr size_t kButtonByte = 12;
constexpr size_t kPrefix2Byte = 14;
constexpr size_t kFan2Byte = 16;

// --- HAIER_AC176 bit timing, in microseconds --------------------------------
// The reference sends a 150ms end gap, but an RMT symbol duration field is only
// 15 bits wide. Anything noticeably longer than the 1650us bit space still
// terminates the frame for the receiver.
constexpr uint16_t kHaierAcHdrMark = 3000;
constexpr uint16_t kHaierAcHdrSpace = 3000;
constexpr uint16_t kHaierAcHdrGap = 4300;
constexpr uint16_t kHaierAcBitMark = 520;
constexpr uint16_t kHaierAcOneSpace = 1650;
constexpr uint16_t kHaierAcZeroSpace = 650;
constexpr uint16_t kHaierAcEndSpace = 0x7FFF;

constexpr uint32_t kHaierAcResolutionHz = 1000000;  // 1 tick = 1us
constexpr uint32_t kHaierAcCarrierHz = 38000;
constexpr float kHaierAcCarrierDuty = 0.33f;

// 2 header symbols + 8 bits per byte + 1 trailing symbol.
constexpr size_t kHaierAcMaxSymbols = 4 + kHaierAc176StateLength * 8;
constexpr int kHaierAcTransmitTimeoutMs = 1000;

// --- Field values -----------------------------------------------------------
constexpr uint8_t kHaierAcModelA = 0xA6;
constexpr uint8_t kHaierAc176Prefix = 0xB7;
constexpr int kHaierAcMinTempC = 16;
constexpr int kHaierAcMaxTempC = 30;
constexpr int kHaierAcDefaultTempC = 25;

constexpr uint8_t kButtonTempUp = 0;
constexpr uint8_t kButtonTempDown = 1;
constexpr uint8_t kButtonFan = 4;
constexpr uint8_t kButtonPower = 5;
constexpr uint8_t kButtonMode = 6;

constexpr uint8_t kFanHigh = 0b001;
constexpr uint8_t kFanMedium = 0b010;
constexpr uint8_t kFanLow = 0b011;
constexpr uint8_t kFanAuto = 0b101;

struct ModeEntry {
    const char* name;
    uint8_t code;
    bool clears_turbo_quiet;  // Turbo/Quiet only exist in Cool/Heat modes.
};

constexpr ModeEntry kModes[] = {
    {"auto", 0b000, true},
    {"cool", 0b001, false},
    {"dry", 0b010, true},
    {"heat", 0b100, false},
    {"fan", 0b110, true},
};

struct FanEntry {
    const char* name;
    uint8_t code;
};

constexpr FanEntry kFans[] = {
    {"high", kFanHigh},
    {"medium", kFanMedium},
    {"low", kFanLow},
    {"auto", kFanAuto},
};

void SetField(uint8_t* buf, size_t byte_index, uint8_t bit_offset, uint8_t bit_count,
              uint8_t value) {
    const uint8_t mask = static_cast<uint8_t>(((1u << bit_count) - 1u) << bit_offset);
    buf[byte_index] =
        static_cast<uint8_t>((buf[byte_index] & ~mask) | ((value << bit_offset) & mask));
}

uint8_t GetField(const uint8_t* buf, size_t byte_index, uint8_t bit_offset, uint8_t bit_count) {
    return static_cast<uint8_t>((buf[byte_index] >> bit_offset) & ((1u << bit_count) - 1u));
}

// An IR mark is a burst of carrier (level 1), a space is idle (level 0).
rmt_symbol_word_t MakeSymbol(uint16_t mark_us, uint16_t space_us) {
    rmt_symbol_word_t symbol = {};
    symbol.level0 = 1;
    symbol.duration0 = mark_us;
    symbol.level1 = 0;
    symbol.duration1 = space_us;
    return symbol;
}

}  // namespace

IrAcController& IrAcController::GetInstance() {
    static IrAcController instance;
    return instance;
}

bool IrAcController::Initialize() {
    if (initialized_) {
        return true;
    }

    StateReset();

    rmt_tx_channel_config_t channel_config = {};
    channel_config.gpio_num = IR_TX_GPIO;
    channel_config.clk_src = RMT_CLK_SRC_DEFAULT;
    channel_config.resolution_hz = kHaierAcResolutionHz;
    channel_config.mem_block_symbols = 64;
    channel_config.trans_queue_depth = 4;
    channel_config.intr_priority = 0;
    channel_config.flags.invert_out = 0;
    channel_config.flags.with_dma = 0;
    channel_config.flags.init_level = 0;

    esp_err_t err = rmt_new_tx_channel(&channel_config, &tx_channel_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_new_tx_channel failed: %s", esp_err_to_name(err));
        return false;
    }

    rmt_carrier_config_t carrier_config = {};
    carrier_config.frequency_hz = kHaierAcCarrierHz;
    carrier_config.duty_cycle = kHaierAcCarrierDuty;
    err = rmt_apply_carrier(tx_channel_, &carrier_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_apply_carrier failed: %s", esp_err_to_name(err));
        return false;
    }

    rmt_copy_encoder_config_t encoder_config = {};
    err = rmt_new_copy_encoder(&encoder_config, &copy_encoder_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_new_copy_encoder failed: %s", esp_err_to_name(err));
        return false;
    }

    err = rmt_enable(tx_channel_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_enable failed: %s", esp_err_to_name(err));
        return false;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "Haier AC176 IR transmitter ready on GPIO %d", static_cast<int>(IR_TX_GPIO));
    return true;
}

void IrAcController::StateReset() {
    std::memset(state_, 0, sizeof(state_));
    SetField(state_, kModelByte, 0, 8, kHaierAcModelA);
    SetField(state_, kPrefix2Byte, 0, 8, kHaierAc176Prefix);
    SetField(state_, kTempByte, 4, 4, kHaierAcDefaultTempC - kHaierAcMinTempC);
    SetField(state_, kHealthByte, 1, 1, 1);
    SetField(state_, kFanByte, 5, 3, kFanAuto);
    SetField(state_, kFan2Byte, 6, 2, 0);
    SetField(state_, kPowerByte, 6, 1, 1);
    SetField(state_, kButtonByte, 0, 5, kButtonPower);
}

void IrAcController::UpdateChecksum() {
    uint32_t sum = 0;
    for (size_t i = 0; i < kHaierAcSumIndex; i++) {
        sum += state_[i];
    }
    state_[kHaierAcSumIndex] = static_cast<uint8_t>(sum);

    uint32_t sum2 = 0;
    for (size_t i = kHaierAcSumIndex + 1; i < kHaierAcSum2Index; i++) {
        sum2 += state_[i];
    }
    state_[kHaierAcSum2Index] = static_cast<uint8_t>(sum2);
}

size_t IrAcController::EncodeFrame(rmt_symbol_word_t* out, size_t capacity) const {
    const size_t needed = 3 + kHaierAc176StateLength * 8;
    if (capacity < needed) {
        return 0;
    }

    size_t count = 0;
    out[count++] = MakeSymbol(kHaierAcHdrMark, kHaierAcHdrSpace);
    out[count++] = MakeSymbol(kHaierAcHdrMark, kHaierAcHdrGap);

    for (size_t i = 0; i < kHaierAc176StateLength; i++) {
        for (int bit = 7; bit >= 0; bit--) {  // MSB first
            const bool one = ((state_[i] >> bit) & 0x01) != 0;
            out[count++] =
                MakeSymbol(kHaierAcBitMark, one ? kHaierAcOneSpace : kHaierAcZeroSpace);
        }
    }

    out[count++] = MakeSymbol(kHaierAcBitMark, kHaierAcEndSpace);
    return count;
}

bool IrAcController::Transmit() {
    if (!initialized_) {
        ESP_LOGE(TAG, "IR transmitter is not initialized");
        return false;
    }

    UpdateChecksum();

    rmt_symbol_word_t frame[kHaierAcMaxSymbols];
    const size_t count = EncodeFrame(frame, kHaierAcMaxSymbols);
    if (count == 0) {
        ESP_LOGE(TAG, "Frame does not fit into the RMT symbol buffer");
        return false;
    }

    rmt_transmit_config_t transmit_config = {};
    transmit_config.loop_count = 0;

    esp_err_t err = rmt_transmit(tx_channel_, copy_encoder_, frame,
                                 count * sizeof(rmt_symbol_word_t), &transmit_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_transmit failed: %s", esp_err_to_name(err));
        return false;
    }

    // `frame` must stay valid until the transmission really finished.
    err = rmt_tx_wait_all_done(tx_channel_, kHaierAcTransmitTimeoutMs);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_tx_wait_all_done failed: %s", esp_err_to_name(err));
        return false;
    }

    return true;
}

bool IrAcController::SetPower(bool on) {
    SetField(state_, kButtonByte, 0, 5, kButtonPower);
    SetField(state_, kPowerByte, 6, 1, on ? 1 : 0);
    return Transmit();
}

bool IrAcController::SetTemperature(int celsius) {
    if (celsius < kHaierAcMinTempC || celsius > kHaierAcMaxTempC) {
        ESP_LOGW(TAG, "Temperature %d is out of the supported range [%d, %d]", celsius,
                 kHaierAcMinTempC, kHaierAcMaxTempC);
        return false;
    }

    const int old_temp = GetTemperature();
    if (old_temp != celsius) {
        SetField(state_, kButtonByte, 0, 5,
                 celsius > old_temp ? kButtonTempUp : kButtonTempDown);
        SetField(state_, kTempByte, 4, 4, static_cast<uint8_t>(celsius - kHaierAcMinTempC));
    }
    return Transmit();
}

bool IrAcController::SetMode(const char* mode) {
    if (mode == nullptr) {
        return false;
    }

    for (const auto& entry : kModes) {
        if (strcmp(entry.name, mode) != 0) {
            continue;
        }
        if (entry.clears_turbo_quiet) {
            SetField(state_, kTurboByte, 6, 1, 0);
            SetField(state_, kQuietByte, 7, 1, 0);
        }
        SetField(state_, kButtonByte, 0, 5, kButtonMode);
        SetField(state_, kModeByte, 5, 3, entry.code);
        return Transmit();
    }

    ESP_LOGW(TAG, "Unknown mode: %s", mode);
    return false;
}

bool IrAcController::SetFan(const char* fan) {
    if (fan == nullptr) {
        return false;
    }

    for (const auto& entry : kFans) {
        if (strcmp(entry.name, fan) != 0) {
            continue;
        }
        SetField(state_, kFanByte, 5, 3, entry.code);
        SetField(state_, kFan2Byte, 6, 2, entry.code == kFanAuto ? 0 : entry.code);
        SetField(state_, kButtonByte, 0, 5, kButtonFan);
        return Transmit();
    }

    ESP_LOGW(TAG, "Unknown fan speed: %s", fan);
    return false;
}

bool IrAcController::GetPower() const { return GetField(state_, kPowerByte, 6, 1) != 0; }

int IrAcController::GetTemperature() const {
    return GetField(state_, kTempByte, 4, 4) + kHaierAcMinTempC;
}

const char* IrAcController::GetMode() const {
    const uint8_t code = GetField(state_, kModeByte, 5, 3);
    for (const auto& entry : kModes) {
        if (entry.code == code) {
            return entry.name;
        }
    }
    return "auto";
}

const char* IrAcController::GetFan() const {
    const uint8_t code = GetField(state_, kFanByte, 5, 3);
    for (const auto& entry : kFans) {
        if (entry.code == code) {
            return entry.name;
        }
    }
    return "auto";
}
