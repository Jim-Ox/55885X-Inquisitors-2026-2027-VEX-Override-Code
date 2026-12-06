#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "selector.h"
#include "claw.h"
#include "autons.h"

void initialize() {
    //set gearing for each motor for 55W drivetrain
    left_motor_group.set_gearing(pros::v5::MotorGears::blue, 0);  // Port 1 (600 RPM)
    left_motor_group.set_gearing(pros::v5::MotorGears::blue, 1);  // Port 2 (600 RPM)
    left_motor_group.set_gearing(pros::v5::MotorGears::green, 2); // Port 4 (5.5W 200 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::green, 0); // Port -8 (5.5W 200 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::blue, 1); // Port -9 (600 RPM)
    right_motor_group.set_gearing(pros::v5::MotorGears::blue, 2); // Port -10 (600 RPM)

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

    while (true) {
        chassis.arcade(master.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y),
                       master.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_X));

        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) liftManual(127);
        else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) liftManual(-127);
        else liftManual(0);

        clawControl(master.get_digital(pros::E_CONTROLLER_DIGITAL_R1),
                    master.get_digital(pros::E_CONTROLLER_DIGITAL_R2));

        toggle.move(master.get_digital(pros::E_CONTROLLER_DIGITAL_Y) ? 127 : 0);

        if (master.get_digital(pros::E_CONTROLLER_DIGITAL_LEFT)) {
            //testAuton();
            testAuton();
            //autonomous();
        }

        pros::delay(10);
    }
}
