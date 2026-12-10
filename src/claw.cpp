#include "main.h"
#include "robotConfigs.h"
#include "claw.h"
#include "lift.h"
#include <algorithm>
#include <cmath>

constexpr uint32_t OPEN_MS = 1000;
// placeholders, light push that keeps the claw open against its spring, grows per degree it slips, capped so the 5.5W motor doesn't overheat
constexpr int OPEN_HOLD_POWER = 15;
constexpr double OPEN_HOLD_KP = 3;
constexpr int OPEN_HOLD_MAX = 70;
// placeholders, once the claw stops moving while closing it drops to STALLED_CLOSE_POWER so the 5.5W motor doesn't overheat
constexpr double STALL_RPM = 5;
constexpr uint32_t STALL_MS = 200;
constexpr int STALLED_CLOSE_POWER = 40;
// placeholders, current jumps when the rollers catch something, then the lift raises a bit off the floor
// GRAB_SPINUP_MS skips the current spike every motor has when it starts, too low and it lifts before grabbing
constexpr int GRAB_CURRENT_MA = 750;
constexpr uint32_t GRAB_SPINUP_MS = 120;
constexpr uint32_t GRAB_TIME_MS = 50;
constexpr float GRAB_LIFT_AMOUNT = 2;

namespace {
bool wasOpenPressed = false;
bool wasClosePressed = false;
uint32_t openUntil = 0;
bool isOpen = false;
bool wasOpening = false;
double openPosition = 0;
uint32_t motionStart = 0;
uint32_t stalledSince = 0;
uint32_t highCurrentSince = 0;
bool liftedSinceOpen = false;

void startMotion(uint32_t now) {
    motionStart = now;
    stalledSince = 0;
}

void startHoldingOpen() {
    isOpen = true;
    wasOpening = false;
    openPosition = claw.get_position();
}

bool stalled(uint32_t now) {
    if (now - motionStart < STALL_MS) return false;
    if (std::fabs(claw.get_actual_velocity()) > STALL_RPM) {
        stalledSince = 0;
        return false;
    }
    if (stalledSince == 0) stalledSince = now;
    return now - stalledSince >= STALL_MS;
}
}

bool clawCurrentHigh() { return claw.get_current_draw() > GRAB_CURRENT_MA; }

void clawInit() {
    claw.set_brake_mode(pros::MotorBrake::brake);
    claw.set_encoder_units(pros::MotorEncoderUnits::degrees);
}

void clawOpenFor(int ms) {
    claw.move(-127);
    pros::delay(ms);
    startHoldingOpen();
    claw.move(-OPEN_HOLD_POWER);
}

void clawControl(bool close, bool open) {
    const uint32_t now = pros::millis();
    const bool openPressed = open && !wasOpenPressed;
    const bool closePressed = close && !wasClosePressed;
    wasOpenPressed = open;
    wasClosePressed = close;

    if (openPressed) {
        openUntil = now + OPEN_MS;
        liftedSinceOpen = false;
    }
    if (close) openUntil = 0;

    if (open || now < openUntil) {
        if (!wasOpening) startMotion(now);
        isOpen = true;
        wasOpening = true;
        if (!open && stalled(now)) {
            openUntil = 0;
            startHoldingOpen();
        } else {
            claw.move(-127);
            return;
        }
    }

    if (close) {
        if (closePressed) {
            startMotion(now);
            highCurrentSince = 0;
        }
        isOpen = false;
        wasOpening = false;
        claw.move(stalled(now) ? STALLED_CLOSE_POWER : 127);

        if (!liftedSinceOpen && now - motionStart >= GRAB_SPINUP_MS && claw.get_current_draw() > GRAB_CURRENT_MA) {
            if (highCurrentSince == 0) highCurrentSince = now;
            if (now - highCurrentSince >= GRAB_TIME_MS) {
                liftedSinceOpen = true;
                moveLiftBy(GRAB_LIFT_AMOUNT);
            }
        } else {
            highCurrentSince = 0;
        }
        return;
    }

    if (isOpen) {
        if (wasOpening) startHoldingOpen();
        const double slip = openPosition - claw.get_position();
        const int power = -OPEN_HOLD_POWER + static_cast<int>(slip * OPEN_HOLD_KP);
        claw.move(std::clamp(power, -OPEN_HOLD_MAX, 0));
    } else {
        claw.brake();
    }
}
