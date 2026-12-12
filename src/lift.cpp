#include "main.h"
#include "robotConfigs.h"
#include "lift.h"
#include <algorithm>
#include <atomic>
#include <cmath>

constexpr float TOP_MOTOR_DEGREES = 1950;
// placeholder, estimate of how far the lift rises, tape measure it
constexpr float TOP_REAL_INCHES = 46.5;
// placeholder, stops this far under the top so the stoppers don't slip out
constexpr float TOP_WIGGLE_INCHES = 0.4;

constexpr float TOP_SLOW_ZONE = 3;
constexpr int TOP_SLOW_MIN_POWER = 40;

constexpr bool CALIBRATED = TOP_MOTOR_DEGREES != 0 && TOP_REAL_INCHES > 0;
constexpr float LIFT_INCHES_PER_DEGREE = CALIBRATED ? TOP_REAL_INCHES / TOP_MOTOR_DEGREES : 18 * 0.385 / 360;
constexpr float LIFT_MIN_HEIGHT = 0;
constexpr float LIFT_MAX_HEIGHT = CALIBRATED ? TOP_REAL_INCHES - TOP_WIGGLE_INCHES : 500;
constexpr float LIFT_TOLERANCE = 0.25;
// placeholder, power needed to hold the lift up against gravity
constexpr float LIFT_KG = 5;
// placeholders, least power used to go up or down so small moves don't crawl
constexpr float LIFT_MIN_UP_POWER = 127;
constexpr float LIFT_MIN_DOWN_POWER = 127;

namespace {
std::atomic<float> target {0};
std::atomic<bool> manualMode {false};
std::atomic<bool> resetRequested {false};

float clampHeight(float inches) { return std::clamp(inches, LIFT_MIN_HEIGHT, LIFT_MAX_HEIGHT); }
}

float getLiftDegrees() { return cascade.get_position(); }

float getLiftHeight() { return getLiftDegrees() * LIFT_INCHES_PER_DEGREE; }

float getLiftTarget() { return target; }

bool liftAtTarget() { return std::fabs(target - getLiftHeight()) < LIFT_TOLERANCE; }

void setLiftHeight(float inches) {
    target = clampHeight(inches);
    resetRequested = true;
}

void moveLiftBy(float inches) { setLiftHeight(target + inches); }

void waitUntilLiftSettled(int timeoutMs) {
    const uint32_t start = pros::millis();
    while (!liftAtTarget() && pros::millis() - start < static_cast<uint32_t>(timeoutMs)) pros::delay(10);
}

void liftManual(int power) {
    if (power < 0 && getLiftHeight() <= LIFT_MIN_HEIGHT) power = 0;
    if (power > 0) {
        const float roomLeft = LIFT_MAX_HEIGHT - getLiftHeight();
        if (roomLeft <= 0) power = 0;
        else if (roomLeft < TOP_SLOW_ZONE) power = std::max(TOP_SLOW_MIN_POWER, static_cast<int>(power * roomLeft / TOP_SLOW_ZONE));
    }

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
    cascade.tare_position_all();
    target = LIFT_MIN_HEIGHT;

    pros::Task liftTask([] {
        while (true) {
            if (resetRequested.exchange(false)) liftPID.reset();

            if (!manualMode) {
                const float height = getLiftHeight();
                if (!std::isfinite(height) || std::fabs(height) > 1000) {
                    cascade.move(0);
                } else if (target <= LIFT_MIN_HEIGHT && height < LIFT_TOLERANCE) {
                    cascade.move(0);
                } else {
                    float output = liftPID.update(target - height) + LIFT_KG;
                    if (target - height > LIFT_TOLERANCE) output = std::max(output, LIFT_MIN_UP_POWER);
                    if (height - target > LIFT_TOLERANCE) output = std::min(output, -LIFT_MIN_DOWN_POWER);
                    if (height >= LIFT_MAX_HEIGHT) output = std::min(output, 0.0f);
                    cascade.move(std::clamp(output, -127.0f, 127.0f));
                }
            }
            pros::delay(10);
        }
    });
}
