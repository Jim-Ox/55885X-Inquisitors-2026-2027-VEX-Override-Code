#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "selector.h"
#include "claw.h"

void initialize() {
    selectorInit();
    chassis.calibrate();
    liftInit();
    clawInit();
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

        pros::delay(10);
    }
}
