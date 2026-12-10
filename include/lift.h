#ifndef _LIFT_H_
#define _LIFT_H_

struct LiftHeights {
    float rest;
    float first;
    float second;
    float third;
    float fourth;
    float max;
    float blackGoal;
};
constexpr LiftHeights LIFT_HEIGHTS {0.00, 2.25, 3.00, 8.50, 13.75, 23.25, 5.50};

void liftInit();
void setLiftHeight(float inches);
void moveLiftBy(float inches);
void liftManual(int power);
float getLiftHeight();
float getLiftDegrees();
float getLiftTarget();
bool liftAtTarget();
void waitUntilLiftSettled(int timeoutMs = 2000);

#endif
