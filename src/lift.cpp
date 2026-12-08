#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include <algorithm>
#include <atomic>
#include <cmath>

// left over from the chain cad, the lift is a winch so these aren't real inches until the spool size is known
constexpr float LIFT_INCHES_PER_REV = 18 * 0.385;
constexpr float LIFT_MIN_HEIGHT = 0;
// placeholder set high so it never stops early, raise the lift to the top and copy the lift number from the brain screen
constexpr float LIFT_MAX_HEIGHT = 500;
constexpr float LIFT_TOLERANCE = 0.25;
// placeholder, power needed to hold the lift up against gravity
constexpr float LIFT_KG = 0;

namespace {
std::atomic<float> target {0};
std::atomic<bool> manualMode {false};
std::atomic<bool> resetRequested {false};

float clampHeight(float inches) { return std::clamp(inches, LIFT_MIN_HEIGHT, LIFT_MAX_HEIGHT); }
}

float getLiftHeight() { return cascade.get_position() / 360.0 * LIFT_INCHES_PER_REV; }

float getLiftTarget() { return target; }

bool liftAtTarget() { return std::fabs(target - getLiftHeight()) < LIFT_TOLERANCE; }

void setLiftHeight(float inches) {
    target = clampHeight(inches);
    // avoids a derivative kick from the jump in error
    resetRequested = true;
}

void moveLiftBy(float inches) { setLiftHeight(target + inches); }

void waitUntilLiftSettled(int timeoutMs) {
    const uint32_t start = pros::millis();
    while (!liftAtTarget() && pros::millis() - start < static_cast<uint32_t>(timeoutMs)) pros::delay(10);
}

void liftManual(int power) {
    // past zero the winch winds the string back up and the lift rises again
    if (power < 0 && getLiftHeight() <= LIFT_MIN_HEIGHT) power = 0;
    if (power > 0 && getLiftHeight() >= LIFT_MAX_HEIGHT) power = 0;

    if (power != 0) {
        manualMode = true;
        cascade.move(power);
    } else if (manualMode) {
        setLiftHeight(getLiftHeight());
        manualMode = false;
    }
}

void liftInit() {
    cascade.set_brake_mode_all(pros::MotorBrake::hold);
    cascade.set_encoder_units_all(pros::MotorEncoderUnits::degrees);
    // lift has to be all the way down on startup
    cascade.tare_position_all();
    target = LIFT_MIN_HEIGHT;

    pros::Task liftTask([] {
        while (true) {
            if (resetRequested.exchange(false)) liftPID.reset();

            if (!manualMode) {
                const float height = getLiftHeight();
                // an unplugged motor reads as a huge number, don't drive off that
                if (!std::isfinite(height) || std::fabs(height) > 1000) {
                    cascade.move(0);
                } else if (target <= LIFT_MIN_HEIGHT && height < LIFT_TOLERANCE) {
                    cascade.move(0);
                } else {
                    const float output = liftPID.update(target - height) + LIFT_KG;
                    cascade.move(std::clamp(output, -127.0f, 127.0f));
                }
            }
            pros::delay(10);
        }
    });
}
