#ifndef _LIFT_H_
#define _LIFT_H_

struct LiftHeights {
    float rest;
    float pinHeight;
    float first;
    float mid;
    float second;
    float secondMid;
    float third;
    float thirdMid;
    float fourth;
    float max;
    float blackGoal1;
    float blackGoal2;
};
constexpr LiftHeights LIFT_HEIGHTS {0.00, 1.00, 3.00, 4.25, 3.00, 9.50, 8.50, 16.50, 13.75, 23.25, 5.50, 0};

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
