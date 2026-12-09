#ifndef _IR_AC_CONTROLLER_H_
#define _IR_AC_CONTROLLER_H_

#include <stddef.h>
#include <stdint.h>

#include <driver/rmt_tx.h>

// Haier air conditioner IR remote.
//
// Builds the 22 byte frame of the "HAIER_AC176" variant (the one used by most
// recent Haier split units) and pushes it out through an RMT TX channel that is
// modulated with a 38 kHz carrier, which is what a bare IR LED needs.
class IrAcController {
public:
    static IrAcController& GetInstance();

    // Creates the RMT channel/encoder and resets the internal A/C state.
    bool Initialize();

    // Update the internal state and transmit the resulting frame.
    // Returns false when the argument is out of range or the transmit failed.
    bool SetPower(bool on);
    bool SetTemperature(int celsius);
    bool SetMode(const char* mode);
    bool SetFan(const char* fan);

    bool GetPower() const;
    int GetTemperature() const;
    const char* GetMode() const;
    const char* GetFan() const;

    // Re-send the current state without changing anything.
    bool Transmit();

private:
    IrAcController() = default;
    IrAcController(const IrAcController&) = delete;
    IrAcController& operator=(const IrAcController&) = delete;

    void StateReset();
    void UpdateChecksum();
    size_t EncodeFrame(rmt_symbol_word_t* out, size_t capacity) const;

    uint8_t state_[22] = {};
    rmt_channel_handle_t tx_channel_ = nullptr;
    rmt_encoder_handle_t copy_encoder_ = nullptr;
    bool initialized_ = false;
};

#endif  // _IR_AC_CONTROLLER_H_
