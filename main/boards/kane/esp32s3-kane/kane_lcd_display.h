#ifndef KANE_LCD_DISPLAY_H
#define KANE_LCD_DISPLAY_H

#include "display/lcd_display.h"

#include <atomic>
#include <ctime>
#include <string>

class KaneLcdDisplay : public SpiLcdDisplay {
public:
    KaneLcdDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width,
                   int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                   bool swap_xy);

    void SetupUI() override;
    void SetTime(const time_t* _timer) override;
    void SetPage(const char* page) override;

protected:
    void GetAddress();
    void GetWeather();

private:
    lv_obj_t* screen_ = nullptr;
    lv_obj_t* current_page_ = nullptr;

    std::string coordinates_;
    std::string city_;
    std::atomic_bool address_fetching_{false};
};

#endif  // KANE_LCD_DISPLAY_H
