#ifndef _CLAW_H_
#define _CLAW_H_

void clawInit();
void clawControl(bool close, bool open);
void clawOpenFor(int ms);
bool clawCurrentHigh();

#endif
