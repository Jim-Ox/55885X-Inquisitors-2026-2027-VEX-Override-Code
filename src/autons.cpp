#include "liblvgl/widgets/image/lv_image.h"
#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "selector.h"
#include "autons.h"
#include "claw.h"

#include <iostream>
#include <limits>

double inf = std::numeric_limits<double>::infinity();

LV_IMAGE_DECLARE(newjeans);

// where things are from each starting spot on the back wall, measured on the red side
// inches, x is right and y is forward, heading 0 is straight out from the wall
struct AutonSpots {
    float goalX;
    float goalY;
    float goalHeading;
    float backWallPin1X;
    float backWallPin1Y;
    float backWallPin2X;
    float backWallPin2Y;
};

// placeholders, measure on the field
constexpr AutonSpots LEFT_SPOTS {0, 0, 0, 0, 0, 0, 0};
constexpr AutonSpots RIGHT_SPOTS {0, 0, 0, 0, 0, 0, 0};

// placeholders, tune on the field
constexpr int TOGGLE_SPIN_MS = 500;
// 1 or -1, which way the toggle motor spins to flip it to red
constexpr int TOGGLE_RED_DIRECTION = 1;
constexpr float GOAL_LIFT_HEIGHT = 0;
// drive into the goal gently so the aligner lines the claw up
constexpr int BUMP_POWER = 40;
constexpr int BUMP_MS = 600;
constexpr int RELEASE_MS = 400;
constexpr int BACK_UP_MS = 400;
// false if blue runs the exact same path as red instead of a mirror image
constexpr bool MIRROR_FOR_BLUE = true;

bool mirrored() { return MIRROR_FOR_BLUE && !isRedAlliance(); }
float sideX(float x) { return mirrored() ? -x : x; }
float sideHeading(float heading) { return mirrored() ? -heading : heading; }

void mainAuton(const AutonSpots& spots) {
    chassis.setPose(0, 0, 0);

    toggle.move(127 * (isRedAlliance() ? TOGGLE_RED_DIRECTION : -TOGGLE_RED_DIRECTION));
    pros::delay(TOGGLE_SPIN_MS);
    toggle.move(0);

    chassis.moveToPoint(0, spots.goalY, inf, {.maxSpeed = 90}, false);
    chassis.turnToHeading(sideHeading(spots.goalHeading), 1000, {}, false);

    setLiftHeight(GOAL_LIFT_HEIGHT);
    waitUntilLiftSettled(1500);

    chassis.moveToPoint(sideX(spots.goalX), spots.goalY, 1500, {.maxSpeed = 90}, false);
    chassis.turnToHeading(sideHeading(spots.goalHeading), 1000, {}, false);

    chassis.arcade(BUMP_POWER, 0, true);
    pros::delay(BUMP_MS);
    chassis.arcade(0, 0, true);

    clawOpenFor(RELEASE_MS);

    chassis.arcade(-BUMP_POWER, 0, true);
    pros::delay(BACK_UP_MS);
    chassis.arcade(0, 0, true);
    setLiftHeight(0);
}

void skillsAuton() {
    mainAuton(LEFT_SPOTS);
}

void leftAuton() { mainAuton(LEFT_SPOTS); }

void rightAuton() { mainAuton(RIGHT_SPOTS); }

void skillAuton() { skillsAuton(); }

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
    {"Left", "start on the back wall, left side. flips toggle, scores preloaded pin", leftAuton},
    {"Right", "start on the back wall, right side. flips toggle, scores preloaded pin", rightAuton},
    {"Skills", "60 second skills run", skillsAuton},
    {"Test", "hi hi hi hi hi", testAuton, &newjeans},
};

const int autonCount = sizeof(autons) / sizeof(autons[0]);