#ifndef CAN_COMM_H
#define CAN_COMM_H

/* CAN communication: status frame 0x200 and service commands 0x201. */

/* Call once, after cooling_init(). */
void can_comm_init(void);

/*
 * Handles received commands and sends the status every 100 ms.
 * Call every 10 ms, after cooling_update().
 */
void can_comm_update(void);

#endif
