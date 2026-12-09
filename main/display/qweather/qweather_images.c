#include "qweather_images.h"
#include "string.h"

// ls qweather_*[0-9].c | sed 's/\.c$//' | awk '{print "    { \"" substr($1,10) "\", &" $1 " },"}'
const ext_img_desc_t qweather_images[62] = {
        { "100", &qweather_100 },
        { "101", &qweather_101 },
        { "102", &qweather_102 },
        { "103", &qweather_103 },
        { "104", &qweather_104 },
        { "150", &qweather_150 },
        { "151", &qweather_151 },
        { "152", &qweather_152 },
        { "153", &qweather_153 },
        { "300", &qweather_300 },
        { "301", &qweather_301 },
        { "302", &qweather_302 },
        { "303", &qweather_303 },
        { "304", &qweather_304 },
        { "305", &qweather_305 },
        { "306", &qweather_306 },
        { "307", &qweather_307 },
        { "308", &qweather_308 },
        { "309", &qweather_309 },
        { "310", &qweather_310 },
        { "311", &qweather_311 },
        { "312", &qweather_312 },
        { "313", &qweather_313 },
        { "314", &qweather_314 },
        { "315", &qweather_315 },
        { "316", &qweather_316 },
        { "317", &qweather_317 },
        { "318", &qweather_318 },
        { "350", &qweather_350 },
        { "351", &qweather_351 },
        { "399", &qweather_399 },
        { "400", &qweather_400 },
        { "401", &qweather_401 },
        { "402", &qweather_402 },
        { "403", &qweather_403 },
        { "404", &qweather_404 },
        { "405", &qweather_405 },
        { "406", &qweather_406 },
        { "407", &qweather_407 },
        { "408", &qweather_408 },
        { "409", &qweather_409 },
        { "410", &qweather_410 },
        { "456", &qweather_456 },
        { "457", &qweather_457 },
        { "499", &qweather_499 },
        { "500", &qweather_500 },
        { "501", &qweather_501 },
        { "502", &qweather_502 },
        { "503", &qweather_503 },
        { "504", &qweather_504 },
        { "507", &qweather_507 },
        { "508", &qweather_508 },
        { "509", &qweather_509 },
        { "510", &qweather_510 },
        { "511", &qweather_511 },
        { "512", &qweather_512 },
        { "513", &qweather_513 },
        { "514", &qweather_514 },
        { "515", &qweather_515 },
        { "900", &qweather_900 },
        { "901", &qweather_901 },
        { "999", &qweather_999 },
};

const lv_img_dsc_t* set_weather_icon(const char* icon) {
    for (size_t i = 0; i < sizeof(qweather_images) / sizeof(qweather_images[0]); ++i) {
        if (strcmp(qweather_images[i].name, icon) == 0) {
            return qweather_images[i].img_dsc;
        }
    }
    // 没找到，使用默认
    return &qweather_100;
}
