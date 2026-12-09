#include "kane_lcd_display.h"

#include <cJSON.h>
#include <esp_log.h>

#include <cstring>
#include <thread>

#include "board.h"
#include "display/qweather/qweather_images.h"
#include "display/ui/screens.h"

#define TAG "KaneLcdDisplay"

const char* EnglishToChineseWeekday(const char* eng_weekday) {
    if (strcmp(eng_weekday, "Monday") == 0) return "周一";
    if (strcmp(eng_weekday, "Tuesday") == 0) return "周二";
    if (strcmp(eng_weekday, "Wednesday") == 0) return "周三";
    if (strcmp(eng_weekday, "Thursday") == 0) return "周四";
    if (strcmp(eng_weekday, "Friday") == 0) return "周五";
    if (strcmp(eng_weekday, "Saturday") == 0) return "周六";
    if (strcmp(eng_weekday, "Sunday") == 0) return "周日";
    return "未知";
}

KaneLcdDisplay::KaneLcdDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                               int width, int height, int offset_x, int offset_y, bool mirror_x,
                               bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y,
                    swap_xy) {
    create_screen_main();
    SetupUI();
    current_page_ = screen_;
}

void KaneLcdDisplay::SetupUI() {
    if (IsSetupUICalled()) {
        return;
    }
    SpiLcdDisplay::SetupUI();

    DisplayLockGuard lock(this);
    screen_ = lv_screen_active();
    current_page_ = screen_;
}

void KaneLcdDisplay::SetTime(const time_t* _timer) {
    if (city_.empty()) {
        bool expected = false;
        if (address_fetching_.compare_exchange_strong(expected, true)) {
            std::thread([this]() { GetAddress(); }).detach();
        }
    }

    DisplayLockGuard lock(this);
    if (current_page_ != objects.main) return;

    char time_str[64];
    char date_str[64];
    struct tm* timeinfo = localtime(_timer);

    strftime(time_str, sizeof(time_str), "%H:%M:%S", timeinfo);
    strftime(date_str, sizeof(date_str), "%m月%d日", timeinfo);

    char week_str[20];
    strftime(week_str, sizeof(week_str), "%A", timeinfo);
    strcat(date_str, " ");
    strcat(date_str, EnglishToChineseWeekday(week_str));

    lv_label_set_text(objects.text_time, time_str);
    lv_label_set_text(objects.text_date, date_str);
}

void KaneLcdDisplay::SetPage(const char* page) {
    if (page == nullptr) {
        return;
    }

    if (strcmp(page, "main") == 0) {
        {
            DisplayLockGuard lock(this);
            lv_screen_load(objects.main);
            current_page_ = objects.main;
        }
        std::thread([this]() { GetWeather(); }).detach();
    }
    if (strcmp(page, "screen") == 0) {
        DisplayLockGuard lock(this);
        lv_screen_load(screen_);
        current_page_ = screen_;
    }
}

void KaneLcdDisplay::GetAddress() {
    auto& board = Board::GetInstance();

    std::string url =
        "http://ip-api.com/json/?fields=status,message,country,regionName,city,lat,lon,timezone,"
        "query&lang=zh-CN";

    auto http = board.GetNetwork()->CreateHttp(0);

    if (!http->Open("GET", url)) {
        ESP_LOGE(TAG, "Failed to open HTTP connection");
        address_fetching_ = false;
        return;
    }

    auto status_code = http->GetStatusCode();
    if (status_code != 200) {
        ESP_LOGE(TAG, "Failed to get address, status code: %d", status_code);
        address_fetching_ = false;
        return;
    }

    std::string data = http->ReadAll();
    http->Close();

    cJSON* root = cJSON_Parse(data.c_str());
    if (root == nullptr) {
        ESP_LOGE(TAG, "Failed to parse JSON response");
        address_fetching_ = false;
        return;
    }

    cJSON* city = cJSON_GetObjectItem(root, "city");
    if (cJSON_IsString(city)) {
        city_ = city->valuestring;
        ESP_LOGI(TAG, "city %s", city_.c_str());
    }

    cJSON* lon = cJSON_GetObjectItem(root, "lon");
    cJSON* lat = cJSON_GetObjectItem(root, "lat");
    if (cJSON_IsNumber(lon) && cJSON_IsNumber(lat)) {
        coordinates_ = std::to_string(lon->valuedouble) + "," + std::to_string(lat->valuedouble);
        ESP_LOGI(TAG, "coordinates %s", coordinates_.c_str());
    }

    cJSON_Delete(root);

    if (!city_.empty()) {
        DisplayLockGuard lock(this);
        lv_label_set_text(objects.text_city, city_.c_str());
    }

    address_fetching_ = false;
}

void KaneLcdDisplay::GetWeather() {
    auto& board = Board::GetInstance();

    std::string url =
        std::string("http://117.50.54.22:27950/jason/weather?") + "location=" + coordinates_;

    auto http = board.GetNetwork()->CreateHttp(0);

    if (!http->Open("GET", url)) {
        ESP_LOGE(TAG, "Failed to open HTTP connection");
        return;
    }

    auto status_code = http->GetStatusCode();
    if (status_code != 200) {
        ESP_LOGE(TAG, "Failed to get weather, status code: %d", status_code);
        return;
    }

    std::string data = http->ReadAll();
    http->Close();

    DisplayLockGuard lock(this);

    cJSON* root = cJSON_Parse(data.c_str());
    if (root == nullptr) {
        ESP_LOGE(TAG, "Failed to parse JSON response");
        return;
    }

    cJSON* now = cJSON_GetObjectItem(root, "now");
    if (cJSON_IsObject(now)) {
        cJSON* temp = cJSON_GetObjectItem(now, "temp");
        if (cJSON_IsString(temp)) {
            lv_label_set_text(objects.text_obs_temp,
                              std::string(std::string(temp->valuestring) + "°C").c_str());
        }
        cJSON* text = cJSON_GetObjectItem(now, "text");
        if (cJSON_IsString(text)) {
            lv_label_set_text(objects.text_obs_text, text->valuestring);
        }
        cJSON* icon = cJSON_GetObjectItem(now, "icon");
        if (cJSON_IsString(icon)) {
            lv_img_set_src(objects.img_weather, set_weather_icon(icon->valuestring));
        }
    }

    cJSON_Delete(root);
}
