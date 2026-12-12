#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "selector.h"
#include "claw.h"
#include "autons.h"
#include <algorithm>
#include <cstdlib>

// placeholder, power per degree of drift used to keep the drive straight
constexpr float STRAIGHT_KP = 3;
constexpr int STICK_DEADBAND = 5;

void initialize() {
    left_motor_group.set_gearing(pros::v5::MotorGears::green, 0); // Port -8 (5.5W 200 RPM)
    left_motor_group.set_gearing(pros::v5::MotorGears::blue, 1);  // Port -9 (600 RPM)
    left_motor_group.set_gearing(pros::v5::MotorGears::blue, 2);  // Port -10 (600 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::blue, 0);  // Port 1 (600 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::blue, 1);  // Port 2 (600 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::green, 2); // Port 4 (5.5W 200 RPM)

    Wedge.retract();

    selectorInit();
    liftInit();
    clawInit();
    
    chassis.calibrate();
    chassis.setPose(0, 0, 0);
}

void disabled() {}

void competition_initialize() {}

void autonomous() { runSelectedAuton(); }

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    bool drivingStraight = false;
    float straightHeading = 0;

    while (true) {
        const int throttle = master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
        int turn = master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X);

        if (std::abs(turn) < STICK_DEADBAND && std::abs(throttle) > STICK_DEADBAND) {
            if (!drivingStraight) {
                drivingStraight = true;
                straightHeading = chassis.getPose().theta;
            }
            const float drift = chassis.getPose().theta - straightHeading;
            turn = std::clamp(static_cast<int>(-drift * STRAIGHT_KP), -127, 127);
        } else {
            drivingStraight = false;
        }
        chassis.arcade(throttle, turn);

        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) liftManual(127);
        else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) liftManual(-127);
        else liftManual(0);

        clawControl(master.get_digital(pros::E_CONTROLLER_DIGITAL_L1),
                    master.get_digital(pros::E_CONTROLLER_DIGITAL_Y));

        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A)) Wedge.toggle();
        toggle.move(master.get_digital(pros::E_CONTROLLER_DIGITAL_B) ? 127 : 0);

        
        /*if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_UP)) {
            leftAuton();
        }*/

        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_RIGHT)) {
            Wedge.toggle();
        }

        /*
        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_X)) moveLiftBy(0.25);
        if (master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_A)) moveLiftBy(-0.25);*/

        pros::delay(10);
    }
}
