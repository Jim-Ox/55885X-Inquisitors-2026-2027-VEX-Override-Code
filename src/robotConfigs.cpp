#include "main.h"
#include "robotConfigs.h"

// rotation sensor ports are still placeholders, imu and pistons aren't on yet

pros::MotorGroup left_motor_group({1, 2, 4}, pros::MotorGears::blue);
pros::MotorGroup right_motor_group({-5, -6, -7}, pros::MotorGears::blue);

pros::MotorGroup cascade({8, -9}, pros::MotorGears::green);
pros::Rotation cascade_sensor(67);
// both 5.5W, toggle is geared down to 66 rpm
pros::Motor claw(20, pros::MotorGears::green);
pros::Motor toggle(-10, pros::MotorGears::green);

lemlib::Drivetrain drivetrain(&left_motor_group,
                              &right_motor_group,
                              10, // track width, placeholder
                              lemlib::Omniwheel::NEW_325,
                              450, // rpm
                              2 // horizontal drift, placeholder
);

pros::Rotation horizontal_encoder(67);
pros::Rotation vertical_encoder(67);
lemlib::TrackingWheel horizontal_tracking_wheel(&horizontal_encoder, lemlib::Omniwheel::NEW_275, -5.75); // placeholder offset
lemlib::TrackingWheel vertical_tracking_wheel(&vertical_encoder, lemlib::Omniwheel::NEW_275, -2.5); // placeholder offset

// tracking wheels and imu aren't mounted yet, lemlib falls back to the drive motor encoders
lemlib::OdomSensors sensors(nullptr,
                            nullptr,
                            nullptr,
                            nullptr,
                            nullptr
);

// placeholder gains, tune once the bot is built
lemlib::ControllerSettings lateral_controller(10, // kP
                                              0, // kI
                                              3, // kD
                                              3, // anti windup
                                              1, // small error range inches
                                              100, // small error timeout ms
                                              3, // large error range inches
                                              500, // large error timeout ms
                                              20 // slew
);

// placeholder gains
lemlib::ControllerSettings angular_controller(2, // kP
                                              0, // kI
                                              10, // kD
                                              3, // anti windup
                                              1, // small error range degrees
                                              100, // small error timeout ms
                                              3, // large error range degrees
                                              500, // large error timeout ms
                                              0 // slew
);

// placeholder gains, output is motor power -127 to 127, error is inches
lemlib::PID liftPID(10, // kP
                    0, // kI
                    0, // kD
                    2, // anti windup inches
                    true // reset integral on sign flip
);

lemlib::Chassis chassis(drivetrain,
                        lateral_controller,
                        angular_controller,
                        sensors
);