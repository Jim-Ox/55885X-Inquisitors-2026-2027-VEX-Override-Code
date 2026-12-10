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
    float goalMid2X; float goalMid2Y; float goalMid2Heading;
    float backWallPinFacing1X; float backWallPinFacing1Y; float backWallPinFacing1Heading;
    float backWallPin1X; float backWallPin1Y; float backWallPin1Heading;
    float backWallPinFacing2X; float backWallPinFacing2Y; float backWallPinFacing2Heading;
    float backWallPin2X; float backWallPin2Y; float backWallPin2Heading;
    float pinSwing1X; float pinSwing1Y;
    float fieldPin1X; float fieldPin1Y; float fieldPin1Heading;
    float goalPin1X; float goalPin1Y; float goalPin1Heading;
    float pinSwing2X; float pinSwing2Y;
    float fieldPin2X; float fieldPin2Y;  float fieldPin2Heading;
    float goalPin2X; float goalPin2Y; float goalPin2Heading;
};

constexpr AutonSpots LEFT_SPOTS {false, 
    18.7, 15.0, 90.0, 
    0, 0, 0,
    0, 0, 0, 
    0, 0, 0,
    0, 0, 0,
    0, 0, 0,
    5.0, 23.5,
    17.0, 30.0, 45.0,
    24.5, 21.0, 175.0,
    0, 0,
    0, 0, 0,
    0, 0, 0};
constexpr AutonSpots RIGHT_SPOTS {true, 
    0, 0, 0, 
    0, 0, 0,
    0, 0, 0, 
    0, 0, 0, 
    0, 0, 0, 
    0, 0, 0, 
    0, 0,
    0, 0, 0,
    0, 0, 0,
    0, 0,
    0, 0, 0,
    0, 0, 0};

constexpr int TOGGLE_SPIN_MS = 650;
constexpr int RELEASE_MS = 250;
constexpr uint32_t PIN_SEEK_TIMEOUT_MS = 2000;
constexpr uint32_t PIN_SEEK_SPINUP_MS = 150;
constexpr uint32_t PIN_GRAB_TIME_MS = 50;

void mainAuton(const AutonSpots& spots) {
    chassis.setPose(0, 0, 0);

    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.second);

    toggle.move(127);
    pros::delay(TOGGLE_SPIN_MS/2);
    claw.move(0);
    pros::delay(TOGGLE_SPIN_MS/2);
    toggle.move(0);

    chassis.moveToPoint(0, spots.goalMid1Y, 1000, {}, false);
    chassis.turnToHeading(spots.goalMid1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.goalMid1X, spots.goalMid1Y, 1000, {}, false);

    setLiftHeight(LIFT_HEIGHTS.first);
    waitUntilLiftSettled(1000);
    claw.move(-127);
    pros::delay(500);

    chassis.moveToPoint(spots.goalMid1X/2, spots.goalMid1Y, 1000, {}, false);
    setLiftHeight(LIFT_HEIGHTS.rest);
    claw.move(0);

    chassis.swingToPoint(spots.pinSwing1X, spots.pinSwing1Y, spots.rightSide ? lemlib::DriveSide::LEFT : lemlib::DriveSide::RIGHT, 1000, {}, false);
    chassis.turnToHeading(spots.fieldPin1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.fieldPin1X, spots.fieldPin1Y, 1000, {}, false);

    setLiftHeight(1);
    claw.move(127);
    chassis.arcade(24, 0, true);
    const uint32_t start = pros::millis();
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
    chassis.arcade(0, 0, true);
    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.third);

    chassis.turnToHeading(spots.goalPin1Heading, 1000, {}, false);
    claw.move(0);
    chassis.moveToPoint(spots.goalPin1X, spots.goalPin1Y, 1000, {}, false);

    setLiftHeight(LIFT_HEIGHTS.second);
    waitUntilLiftSettled(1000);
    claw.move(-127);

    chassis.arcade(-24, 0, true);

    pros::delay(500);


    claw.move(0);
    
    /*
    chassis.turnToHeading(spots.backWallPinFacing1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.backWallPinFacing1X, spots.backWallPinFacing1Y, 1000, {}, false);

    claw.move(127);
    chassis.moveToPose(spots.backWallPin1X, spots.backWallPin1Y, spots.backWallPin1Heading, 1000, {.lead = 3, .maxSpeed = 75}, false);
    
    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.third);
    pros::delay(100);
    claw.move(0);

    chassis.moveToPose(spots.backWallPinFacing1X, spots.backWallPinFacing1Y, spots.backWallPinFacing1Heading, 1000, {.lead = 3}, false);
    chassis.moveToPoint(spots.goalMid1X/2, spots.goalMid1Y, 1000, {}, false);
    chassis.turnToHeading(spots.goalMid1Heading, 1000, {}, false);
    chassis.moveToPoint(spots.goalMid1X, spots.goalMid1Y, 1000, {}, false);

    setLiftHeight(LIFT_HEIGHTS.second);
    waitUntilLiftSettled(1000);
    claw.move(-127);
    pros::delay(500);

    chassis.moveToPoint(spots.goalMid2X/2, spots.goalMid2Y, 1000, {}, false);
    setLiftHeight(LIFT_HEIGHTS.rest);
    claw.move(0);
    chassis.turnToHeading(spots.backWallPinFacing2Heading, 1000, {}, false);
    chassis.moveToPoint(spots.backWallPinFacing2X, spots.backWallPinFacing2Y, 1000, {}, false);

    claw.move(127);
    chassis.moveToPose(spots.backWallPin2X, spots.backWallPin2Y, spots.backWallPin2Heading, 1000, {.lead = 3, .maxSpeed = 75}, false);
    
    claw.move(30);
    setLiftHeight(LIFT_HEIGHTS.third);
    pros::delay(100);
    claw.move(0);

    chassis.moveToPose(spots.backWallPinFacing2X, spots.backWallPinFacing2Y, spots.backWallPinFacing2Heading, 1000, {.lead = 3}, false);
    chassis.moveToPoint(spots.goalMid2X/2, spots.goalMid2Y, 1000, {}, false);
    chassis.turnToHeading(spots.goalMid2Heading, 1000, {}, false);
    chassis.moveToPoint(spots.goalMid2X, spots.goalMid2Y, 1000, {}, false);

    setLiftHeight(LIFT_HEIGHTS.blackGoal);
    waitUntilLiftSettled(1000);
    claw.move(-127);
    pros::delay(500);

    chassis.moveToPoint(0, spots.goalMid2Y, 1000, {}, false);
    setLiftHeight(LIFT_HEIGHTS.rest);
    claw.move(0);
    */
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