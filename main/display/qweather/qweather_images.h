#ifndef QWEATHER_IMAGES_H
#define QWEATHER_IMAGES_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// ls qweather_*[0-9].c | sed 's/\.c$/;/' | awk '{print "extern const lv_img_dsc_t " $1}'
extern const lv_img_dsc_t qweather_100;
extern const lv_img_dsc_t qweather_101;
extern const lv_img_dsc_t qweather_102;
extern const lv_img_dsc_t qweather_103;
extern const lv_img_dsc_t qweather_104;
extern const lv_img_dsc_t qweather_150;
extern const lv_img_dsc_t qweather_151;
extern const lv_img_dsc_t qweather_152;
extern const lv_img_dsc_t qweather_153;
extern const lv_img_dsc_t qweather_300;
extern const lv_img_dsc_t qweather_301;
extern const lv_img_dsc_t qweather_302;
extern const lv_img_dsc_t qweather_303;
extern const lv_img_dsc_t qweather_304;
extern const lv_img_dsc_t qweather_305;
extern const lv_img_dsc_t qweather_306;
extern const lv_img_dsc_t qweather_307;
extern const lv_img_dsc_t qweather_308;
extern const lv_img_dsc_t qweather_309;
extern const lv_img_dsc_t qweather_310;
extern const lv_img_dsc_t qweather_311;
extern const lv_img_dsc_t qweather_312;
extern const lv_img_dsc_t qweather_313;
extern const lv_img_dsc_t qweather_314;
extern const lv_img_dsc_t qweather_315;
extern const lv_img_dsc_t qweather_316;
extern const lv_img_dsc_t qweather_317;
extern const lv_img_dsc_t qweather_318;
extern const lv_img_dsc_t qweather_350;
extern const lv_img_dsc_t qweather_351;
extern const lv_img_dsc_t qweather_399;
extern const lv_img_dsc_t qweather_400;
extern const lv_img_dsc_t qweather_401;
extern const lv_img_dsc_t qweather_402;
extern const lv_img_dsc_t qweather_403;
extern const lv_img_dsc_t qweather_404;
extern const lv_img_dsc_t qweather_405;
extern const lv_img_dsc_t qweather_406;
extern const lv_img_dsc_t qweather_407;
extern const lv_img_dsc_t qweather_408;
extern const lv_img_dsc_t qweather_409;
extern const lv_img_dsc_t qweather_410;
extern const lv_img_dsc_t qweather_456;
extern const lv_img_dsc_t qweather_457;
extern const lv_img_dsc_t qweather_499;
extern const lv_img_dsc_t qweather_500;
extern const lv_img_dsc_t qweather_501;
extern const lv_img_dsc_t qweather_502;
extern const lv_img_dsc_t qweather_503;
extern const lv_img_dsc_t qweather_504;
extern const lv_img_dsc_t qweather_507;
extern const lv_img_dsc_t qweather_508;
extern const lv_img_dsc_t qweather_509;
extern const lv_img_dsc_t qweather_510;
extern const lv_img_dsc_t qweather_511;
extern const lv_img_dsc_t qweather_512;
extern const lv_img_dsc_t qweather_513;
extern const lv_img_dsc_t qweather_514;
extern const lv_img_dsc_t qweather_515;
extern const lv_img_dsc_t qweather_900;
extern const lv_img_dsc_t qweather_901;
extern const lv_img_dsc_t qweather_999;

#ifndef EXT_IMG_DESC_T
#define EXT_IMG_DESC_T
typedef struct _ext_img_desc_t {
    const char *name;
    const lv_img_dsc_t *img_dsc;
} ext_img_desc_t;
#endif

extern const ext_img_desc_t qweather_images[62];

const lv_img_dsc_t* set_weather_icon(const char* icon);

#ifdef __cplusplus
}
#endif

#endif /*QWEATHER_IMAGES_H*/