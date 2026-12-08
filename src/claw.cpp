#include "main.h"
#include "robotConfigs.h"
#include "claw.h"
#include <algorithm>
#include <cmath>

// a tap of Y keeps opening up to this long so the claw opens all the way
constexpr uint32_t OPEN_MS = 1000;
// placeholders, holds the claw where it was opened against its spring
// base push plus extra power per degree it slips closed, capped so the 5.5W motor doesn't cook
constexpr int OPEN_HOLD_POWER = 15;
constexpr double OPEN_HOLD_KP = 3;
constexpr int OPEN_HOLD_MAX = 70;
// pushing at full power into a hard stop is what heats the motor most, so back off once it stops moving
constexpr double STALL_RPM = 5;
constexpr uint32_t STALL_MS = 200;
constexpr int STALLED_CLOSE_POWER = 40;

namespace {
bool wasOpenPressed = false;
bool wasClosePressed = false;
uint32_t openUntil = 0;
bool isOpen = false;
bool wasOpening = false;
double openPosition = 0;
uint32_t motionStart = 0;
uint32_t stalledSince = 0;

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
    // every move starts slow, so give it a moment before checking
    if (now - motionStart < STALL_MS) return false;
    if (std::fabs(claw.get_actual_velocity()) > STALL_RPM) {
        stalledSince = 0;
        return false;
    }
    if (stalledSince == 0) stalledSince = now;
    return now - stalledSince >= STALL_MS;
}
}

void clawInit() {
    // brake stops it without using power, hold keeps pushing at full strength whenever anything presses on it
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

    if (openPressed) openUntil = now + OPEN_MS;
    if (close) openUntil = 0;

    if (open || now < openUntil) {
        if (!wasOpening) startMotion(now);
        isOpen = true;
        wasOpening = true;
        // a tap stops pushing as soon as the claw hits fully open
        if (!open && stalled(now)) {
            openUntil = 0;
            startHoldingOpen();
        } else {
            claw.move(-127);
            return;
        }
    }

    if (close) {
        if (closePressed) startMotion(now);
        isOpen = false;
        wasOpening = false;
        claw.move(stalled(now) ? STALLED_CLOSE_POWER : 127);
        return;
    }

    if (isOpen) {
        if (wasOpening) startHoldingOpen();
        // closing moves the encoder up, so slipping makes this negative and pushes it back open
        const double slip = openPosition - claw.get_position();
        const int power = -OPEN_HOLD_POWER + static_cast<int>(slip * OPEN_HOLD_KP);
        claw.move(std::clamp(power, -OPEN_HOLD_MAX, 0));
    } else {
        claw.brake();
    }
}
