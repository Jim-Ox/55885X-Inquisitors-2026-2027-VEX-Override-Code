#ifndef _AUTONS_H_
#define _AUTONS_H_
#include "liblvgl/lvgl.h"

struct Auton {
    const char* name;
    const char* description;
    void (*run)();
    const lv_image_dsc_t* image = nullptr;
};

extern void testAuton();
extern void leftAuton();
extern void rightAuton();

extern const Auton autons[];
extern const int autonCount;

#endif
