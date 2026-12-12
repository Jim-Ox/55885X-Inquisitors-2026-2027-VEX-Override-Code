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

struct AutonSpots {
    bool rightSide;
    float goalMid1X; float goalMid1Y; float goalMid1Heading;
    float fieldPin1X; float fieldPin1Y; float fieldPin1Heading;
    float goalPin1X; float goalPin1Y; float goalPin1Heading;
    float pin1BackX; float pin1BackY; float pin1BackHeading;
    float fieldPin2X; float fieldPin2Y;  float fieldPin2Heading;
    float goalPin2X; float goalPin2Y; float goalPin2Heading;
    float backWallPinFacing1X; float backWallPinFacing1Y; float backWallPinFacing1Heading;
    float backWallPin1X; float backWallPin1Y; float backWallPin1Heading; float backWallPin1Swing; float backWallPin1ToGoalHeading;
    float blackGoalPin1X; float blackGoalPin1Y; float blackGoalPin1Heading;
    float backWallPinFacing2X; float backWallPinFacing2Y; float backWallPinFacing2Heading;
    float backWallPin2X; float backWallPin2Y; float backWallPin2Heading; float backWallPin2Swing;
    float blackGoalPin2X; float blackGoalPin2Y; float blackGoalPin2Heading;
};

constexpr AutonSpots LEFT_SPOTS {false, 
    18.7, 15.0, 90.0, 
    16, 29, 45.0,
    24.0, 22.0, 180.0,
    24.0, 38.0, 135.0,
    38.5, 22.5, 135.0,
    29, 15.5, -91.0,
    0, 0, 0,
    0, 0, 0, 0, 0,
    0, 0, 0,
    0, 0, 0,
    0, 0, 0,
    0, 0, 0,};
constexpr AutonSpots RIGHT_SPOTS {false, 
    -18.7, 15.0, -90.0, 
    -16, 29, -45.0,
    -24.0, 22.0, -180.0,
    -24.0, 38.0, -135.0,
    -38.5, 22.5, -135.0,
    -29, 15.5, 91.0,
    0, 0, 0,
    0, 0, 0, 0, 0,
    0, 0, 0,
    0, 0, 0,
    0, 0, 0,
    0, 0, 0,};

constexpr int TOGGLE_SPIN_MS = 655;
constexpr int RELEASE_MS = 250;
constexpr uint32_t PIN_SEEK_TIMEOUT_MS = 2250;
constexpr uint32_t PIN_SEEK_SPINUP_MS = 150;
constexpr uint32_t PIN_GRAB_TIME_MS = 50;

void goToPin() {
    chassis.arcade(16, 0, true);
    uint32_t start = pros::millis();
    uint32_t highSince = 0;
    while (pros::millis() - start < PIN_SEEK_TIMEOUT_MS) {
        const uint32_t now = pros::millis();
        if (now - start >= PIN_SEEK_SPINUP_MS && clawCurrentHigh()) {
            if (highSince == 0) highSince = now;
            if (now - highSince >= PIN_GRAB_TIME_MS) break;
        } else {
            highSince = 0;
        }
        pros::delay(10);
    }
    pros::delay(500);
    chassis.arcade(0, 0, true);
}

constexpr int PIN_SWING_SPEED = 24;

void swingToPin(float heading, lemlib::DriveSide lockedSide) {
    chassis.swingToHeading(heading, lockedSide, PIN_SEEK_TIMEOUT_MS, {.maxSpeed = PIN_SWING_SPEED});
    const uint32_t start = pros::millis();
    uint32_t highSince = 0;
    bool creeping = false;
    while (pros::millis() - start < PIN_SEEK_TIMEOUT_MS) {
        const uint32_t now = pros::millis();
        if (now - start >= PIN_SEEK_SPINUP_MS && clawCurrentHigh()) {
            if (highSince == 0) highSince = now;
            if (now - highSince >= PIN_GRAB_TIME_MS) break;
        } else {
            highSince = 0;
        }
        if (!creeping && !chassis.isInMotion()) {
            chassis.arcade(24, 0, true);
            creeping = true;
        }
        pros::delay(10);
    }
    pros::delay(500);
    chassis.cancelMotion();
    chassis.arcade(0, 0, true);
}

void mainAuton(const AutonSpots& spots) {
    chassis.setPose(0, 0, 0);

    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.mid);

    toggle.move(127);
    pros::delay(TOGGLE_SPIN_MS/2);
    claw.move(0);
    pros::delay(TOGGLE_SPIN_MS/2);
    toggle.move(0);

    chassis.moveToPoint(0, spots.goalMid1Y, 750, {}, false);
    chassis.turnToHeading(spots.goalMid1Heading, 750, {}, false);
    chassis.moveToPoint(spots.goalMid1X, spots.goalMid1Y, 1000, {}, false);

    chassis.arcade(32,0,true);

    setLiftHeight(LIFT_HEIGHTS.first);
    waitUntilLiftSettled(1000);
    claw.move(-127);
    pros::delay(500);

    chassis.moveToPoint(0, spots.goalMid1Y, 1000, {.forwards = false}, false);
    claw.move(0);
    setLiftHeight(LIFT_HEIGHTS.pinHeight);
    chassis.turnToHeading(spots.fieldPin1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.fieldPin1X, spots.fieldPin1Y, 1000, {}, false);

    claw.move(127);
    goToPin();
    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.secondMid);

    chassis.turnToHeading(spots.goalPin1Heading, 1000, {}, false);
    claw.move(0);
    chassis.moveToPoint(spots.goalPin1X, spots.goalPin1Y, 1000, {}, false);

    chassis.arcade(24, 0, true);

    setLiftHeight(LIFT_HEIGHTS.second);
    waitUntilLiftSettled(1000);
    claw.move(-127);

    chassis.moveToPoint(spots.pin1BackX, spots.pin1BackY, 1000, {.forwards = false}, false);
    claw.move(0);

    setLiftHeight(LIFT_HEIGHTS.pinHeight);
    chassis.turnToHeading(spots.pin1BackHeading, 750, {}, false);
    chassis.moveToPoint(spots.fieldPin2X, spots.fieldPin2Y, 1000, {}, false);

    claw.move(127);
    goToPin();
    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.thirdMid);

    chassis.turnToHeading(spots.goalPin2Heading, 1000, {}, false);
    claw.move(0);
    chassis.moveToPoint(spots.goalPin2X, spots.goalPin2Y, 750, {.maxSpeed = 64}, false);

    chassis.arcade(24, 0, true);

    setLiftHeight(LIFT_HEIGHTS.third);
    waitUntilLiftSettled(1000);
    claw.move(-127);
    /*
    chassis.arcade(-24, 0, true);
    pros::delay(500);
    claw.move(0);
    chassis.arcade(0, 0, true);

    
    
    chassis.turnToHeading(spots.backWallPinFacing1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.backWallPinFacing1X, spots.backWallPinFacing1Y, 1000, {}, false);
    chassis.turnToHeading(spots.backWallPin1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.backWallPin1X, spots.backWallPin1Y, 1000, {}, false);

    setLiftHeight(1);
    claw.move(127);
    swingToPin(spots.backWallPin1Swing, spots.rightSide ? lemlib::DriveSide::RIGHT : lemlib::DriveSide::LEFT);
    setLiftHeight(LIFT_HEIGHTS.third);
    claw.move(30);
    chassis.swingToPoint(spots.backWallPin1X, spots.backWallPin1Y, spots.rightSide ? lemlib::DriveSide::LEFT : lemlib::DriveSide::RIGHT, 1000, {}, false);
    claw.move(0);

    chassis.turnToHeading(spots.backWallPin1ToGoalHeading, 1000, {}, false);
    chassis.moveToPoint(0, spots.goalMid1Y/2, 1000, {}, false);

    chassis.turnToHeading(spots.blackGoalPin1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.blackGoalPin1X, spots.blackGoalPin1Y, 1000, {}, false);

    setLiftHeight(LIFT_HEIGHTS.blackGoal1);
    waitUntilLiftSettled(1000);
    claw.move(-127);

    chassis.arcade(-24, 0, true);
    pros::delay(500);
    claw.move(0);
    chassis.arcade(0, 0, true);*/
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