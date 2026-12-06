#include "main.h"
#include "robotConfigs.h"

// rotation sensor ports are still placeholders, imu and pistons aren't on yet

pros::adi::Pneumatics Wedge('A', false);

pros::MotorGroup left_motor_group({1, 2, 4}, pros::MotorGears::blue);
pros::MotorGroup right_motor_group({-8, -9, -10}, pros::MotorGears::blue);

pros::MotorGroup cascade({6, -7}, pros::MotorGears::green);
// both 5.5W, toggle is geared down to 66 rpm
pros::Motor claw(-20, pros::MotorGears::green);
pros::Motor toggle(5, pros::MotorGears::green);

lemlib::Drivetrain drivetrain(&right_motor_group,
                             &left_motor_group,
                              10.726, // track width, 10.726
                              lemlib::Omniwheel::NEW_325,
                              450, // rpm
                              2 // horizontal drift, placeholder
);

pros::Imu imu(19);
pros::Rotation horizontal_encoder(17);
pros::Rotation vertical_encoder(18);
lemlib::TrackingWheel horizontal_tracking_wheel(&horizontal_encoder, 2, -0.436749); // placeholder offset
lemlib::TrackingWheel vertical_tracking_wheel(&vertical_encoder, 2, -0.812992); // placeholder offset

// tracking wheels and imu aren't mounted yet, lemlib falls back to the drive motor encoders
lemlib::OdomSensors sensors(&vertical_tracking_wheel,
                            nullptr,
                            &horizontal_tracking_wheel,
                            nullptr,
                            &imu
);

// placeholder gains, tune once the bot is built
lemlib::ControllerSettings lateral_controller(12, // kP 12
                                              0, // kI
                                              80, // kD 80
                                              3, // anti windup
                                              1, // small error range inches
                                              100, // small error timeout ms
                                              3, // large error range inches
                                              500, // large error timeout ms
                                              20 // slew
);

// placeholder gains
lemlib::ControllerSettings angular_controller(8, // proportional gain (kP) 8
                                             0, // integral gain (kI)
                                             74.35, // derivative gain (kD) 74.35
                                             0, // anti windup
                                             1, // small error range, in degrees
                                             100, // small error range timeout, in milliseconds
                                             3, // large error range, in degrees
                                             500, // large error range timeout, in milliseconds
                                             0 // maximum acceleration (slew)
);


// input curve for throttle input during driver control
lemlib::ExpoDriveCurve throttleCurve(3, // joystick deadband out of 127
                                     5, // minimum output where drivetrain will move out of 127
                                     1.019 // expo curve gain
);

// input curve for steer input during driver control
lemlib::ExpoDriveCurve steerCurve(3, // joystick deadband out of 127
                                  5, // minimum output where drivetrain will move out of 127
                                  1.019 // expo curve gain
);

// placeholder gains, output is motor power -127 to 127, error is inches
lemlib::PID liftPID(10, // kP
                    0, // kI
                    0, // kD
                    2, // anti windup inches
                    true // reset integral on sign flip
);

// create the chassis
lemlib::Chassis chassis(drivetrain, 
    lateral_controller, 
    angular_controller, 
    sensors, 
    &throttleCurve, 
    &steerCurve
);