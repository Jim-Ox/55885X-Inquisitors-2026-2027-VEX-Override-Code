#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include "claw.h"

// placeholders, tune on the bot
constexpr int GRAB_CURRENT_MA = 1000;
constexpr uint32_t GRAB_TIME_MS = 100;
constexpr float GRAB_LIFT_INCHES = 1.0;
// the motor always spikes current when it starts spinning, so ignore that part
constexpr uint32_t SPINUP_MS = 250;

namespace {
bool holding = false;
bool closing = false;
uint32_t closeStart = 0;
uint32_t highCurrentSince = 0;
}

void clawInit() { claw.set_brake_mode(pros::MotorBrake::hold); }

void clawControl(bool close, bool open) {
    const uint32_t now = pros::millis();

    if (open) {
        holding = false;
        closing = false;
        claw.move(-127);
        return;
    }
    if (holding) {
        claw.brake();
        return;
    }
    if (!close) {
        closing = false;
        // hold wherever it stopped so the ratchet stays open
        claw.brake();
        return;
    }

    if (!closing) {
        closing = true;
        closeStart = now;
        highCurrentSince = 0;
    }
    claw.move(127);
    if (now - closeStart < SPINUP_MS) return;

    // current jumps when the rollers grab the pin and cup and slow down
    if (claw.get_current_draw() > GRAB_CURRENT_MA) {
        if (highCurrentSince == 0) highCurrentSince = now;
        if (now - highCurrentSince >= GRAB_TIME_MS) {
            holding = true;
            claw.brake();
            moveLiftBy(GRAB_LIFT_INCHES);
        }
    } else {
        highCurrentSince = 0;
    }
}
