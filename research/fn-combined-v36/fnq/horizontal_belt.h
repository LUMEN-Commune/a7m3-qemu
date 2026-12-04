#ifndef HORIZONTAL_BELT_H
#define HORIZONTAL_BELT_H

/* The UI dispatcher supplies its unobscured active view and generation, and
 * routes complete drag sequences here. Ordinary taps keep their original path.
 * Phases are 1 down, 2 up, 3 move, and 4 cancel. A 1 return owns that phase.
 * Cancel on capture transfer, view teardown and interruption. */
int horizontal_belt_pointer(void *view, unsigned generation, unsigned phase, int x, int y);
int horizontal_belt_replay_safe(void *view,unsigned generation,int x,int y);
void horizontal_belt_cancel(void);

#endif
