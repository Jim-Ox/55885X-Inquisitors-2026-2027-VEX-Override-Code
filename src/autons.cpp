#include "liblvgl/widgets/image/lv_image.h"
#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "selector.h"
#include "autons.h"

LV_IMAGE_DECLARE(steamhappy);

// placeholder autons, nothing written yet
void leftAuton() {}

void rightAuton() {}

void skillsAuton() {}

void testAuton() {
    chassis.moveToPoint(0, 24, 2000);
    chassis.turnToHeading(90, 1000);
    chassis.moveToPoint(24, 24, 2000);
    chassis.swingToHeading(90, lemlib::DriveSide::RIGHT, 1000);
    chassis.moveToPoint(24, 0, 2000);
    chassis.moveToPose(0, 0, 270,2000);
    chassis.turnToHeading(0, 1000);
}

const Auton autons[] = {
    {"Left", "placeholder, starts on the left side", leftAuton},
    {"Right", "placeholder, starts on the right side", rightAuton},
    {"Skills", "60 second skills run", skillsAuton},
    {"Test", "hi hi hi hi hi", testAuton, &steamhappy},
};

const int autonCount = sizeof(autons) / sizeof(autons[0]);