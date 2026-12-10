//Tests passed:
//Reset sequence (50+16)

//Write with ACK=OK
//Write with ACK=WAIT/FAULT
//Write with ACK=WAIT/FAULT with clocking out data
//Write with invalid ACK
//Write with ACK ignore (SWDv2 Target Select)

//Read with ACK=OK
//Read with ACK=OK and bad parity bit
//Read with ACK=WAIT/FAULT
//Read with ACK=WAIT/FAULT with clocking out data
//Read with invalid ACK

//Turnarounds work correctly with all
//Trailing dummies work correctly with all

//Custom sequence tested with lengths 1, 7, 32, 33, MAX (255)

#define SWDHOST_IMPLEMENTATION
#define SWDHOST_DEBUG_TRACE_PIN_LEVEL  //optional
#include "swdhost.h"

/* SWDIO hardware events on SWDCLK falling edge */
//observe hardware events to debug
uint8_t swdio[256] = { }; //falling edge events
uint32_t swdio_bit = 0;
#define SWDIO_EVENT_DRIVE_ON       (0x80)
#define SWDIO_EVENT_DRIVE_OFF      (0x40)
#define SWDIO_EVENT_DRIVE_HIGH     (0x08)
#define SWDIO_EVENT_DRIVE_LOW      (0x04)
#define SWDIO_EVENT_DRIVE_SAMPLE   (0x02)

/* Fake ACK response from target, choose one */
#define FORCE_TARGET_RESPONSE_ACK
//#define FORCE_TARGET_RESPONSE_WAIT
//#define FORCE_TARGET_RESPONSE_FAULT
//#define FORCE_TARGET_RESPONSE_INVALID

uint8_t ack_seq_ok = 0x01;
uint8_t ack_seq_wait = 0x02;
uint8_t ack_seq_fault = 0x04;
uint8_t ack_seq_bad = 0x08;

/* Fake data coming from target */
uint32_t rdata = 0x12345678;
uint8_t rdata_parity = 0x01;
uint8_t rdata_bad_parity = 0x00;
uint32_t rbit = 0; //tracking bit index

/* Fake hardware-specific hooks that track hw events */
void swdhost_swdio_hw_drive_on() {
	swdio[swdio_bit] |= SWDIO_EVENT_DRIVE_ON;
}
void swdhost_swdio_hw_drive_off() {
	swdio[swdio_bit] |= SWDIO_EVENT_DRIVE_OFF;
}
void swdhost_swdio_hw_drive_high() {
	swdio[swdio_bit] |= SWDIO_EVENT_DRIVE_HIGH;
}
void swdhost_swdio_hw_drive_low() {
	swdio[swdio_bit] |= SWDIO_EVENT_DRIVE_LOW;
}
uint8_t swdhost_swdio_hw_sample() {
	swdio[swdio_bit] |= SWDIO_EVENT_DRIVE_SAMPLE;
	uint8_t retval = 0;
	if (rbit < 3) {
		//ack stage
#ifdef FORCE_TARGET_RESPONSE_ACK
		retval = (ack_seq_ok >> rbit) & 0x01;
#endif
#ifdef FORCE_TARGET_RESPONSE_WAIT
		retval = (ack_seq_wait >> rbit) & 0x01;
#endif
#ifdef FORCE_TARGET_RESPONSE_FAULT
		retval = (ack_seq_fault >> rbit) & 0x01;
#endif
#ifdef FORCE_TARGET_RESPONSE_INVALID
		retval = (ack_seq_bad >> rbit) & 0x01;
#endif
	} else if (rbit < 35) {
		//data stage
		retval = (rdata >> (rbit - 3)) & 0x01;
	} else {
		//data parity
		retval = rdata_parity; //rdata_bad_parity; //rdata_parity;
	}
	rbit++;
	return retval;
}

/* Error flags */
uint32_t err = 0;
#define ERR_TRANSACTION_NOT_PREPARED_RESET   0x01
#define ERR_TRANSACTION_NOT_PREPARED_WRITE   0x02
#define ERR_TRANSACTION_NOT_PREPARED_READ    0x04
#define ERR_TRANSACTION_NOT_PREPARED_CS      0x08

int main() {
	SWDHOST SWD = { };
	swdhost_init(&SWD);

	//Testing reset sequence
	swdio_bit = 0;
	rbit = 0;
	for (int i = 0; i < 256; i++)
		swdio[i] = 0;

	SWD.CR |= SWDHOST_CR_OP_PREP_RESET;
	swdhost_execute_op(&SWD);
	if (swdhost_transaction_prepared(&SWD)) {
		swdhost_transaction_start(&SWD);
		for (; !swdhost_transaction_is_finished(&SWD);) {
			swdhost_swdclk_falling_edge_handler(&SWD);
			swdio_bit++;
		}
	} else {
		err |= ERR_TRANSACTION_NOT_PREPARED_RESET;
	}
	//Reset finished

	//Testing write
	swdio_bit = 0;
	rbit = 0;
	for (int i = 0; i < 256; i++)
		swdio[i] = 0;
	SWD.CR = (SWD.CR & ~(SWDHOST_CR_OP | SWDHOST_CR_TRNCYC | SWDHOST_CR_TRDUMMY))
			| SWDHOST_CR_OP_PREP_TRANSACT
			| /*SWDHOST_CR_WAIT_FAULT_CLOCK_DATA | */SWDHOST_CR_TRNCYC_4
			| SWDHOST_CR_TRDUMMYEN | SWDHOST_CR_TRDUMMY_8
	/*| SWDHOST_CR_WRITE_ACK_IGNORE*/;
	//easily recognizable bit patterns
	SWD.DR = 0x1177C3C1;
	SWD.HRQXR = 0x33; //RnW bit (bit 2) 0
	swdhost_execute_op(&SWD);

	if (swdhost_transaction_prepared(&SWD)) {
		swdhost_transaction_start(&SWD);
		for (; !swdhost_transaction_is_finished(&SWD);) {
			swdhost_swdclk_falling_edge_handler(&SWD);
			swdio_bit++;
		}
	} else {
		err |= ERR_TRANSACTION_NOT_PREPARED_WRITE;
	}
	//Write finished

	//Testing read
	swdio_bit = 0;
	rbit = 0;
	for (int i = 0; i < 256; i++)
		swdio[i] = 0;
	SWD.CR = (SWD.CR & ~(SWDHOST_CR_OP | SWDHOST_CR_TRNCYC | SWDHOST_CR_TRDUMMY))
			| SWDHOST_CR_OP_PREP_TRANSACT | SWDHOST_CR_WAIT_FAULT_CLOCK_DATA
			| SWDHOST_CR_TRNCYC_4 | SWDHOST_CR_TRDUMMYEN | SWDHOST_CR_TRDUMMY_2;
	//easily recognizable bit patterns
	SWD.DR = 0x1177C3C1; //we'll see if it's replaced
	SWD.HRQXR = 0x37; //RnW bit (bit 2) 1
	swdhost_execute_op(&SWD);

	if (swdhost_transaction_prepared(&SWD)) {
		swdhost_transaction_start(&SWD);
		for (; !swdhost_transaction_is_finished(&SWD);) {
			swdhost_swdclk_falling_edge_handler(&SWD);
			swdio_bit++;
		}
	} else {
		err |= ERR_TRANSACTION_NOT_PREPARED_READ;
	}
	//Read finished

	//Testing custom bit sequence
	swdio_bit = 0;
	rbit = 0;
	for (int i = 0; i < 256; i++)
		swdio[i] = 0;
	SWD.CR = (SWD.CR & ~(SWDHOST_CR_OP | SWDHOST_CR_TRNCYC))
			| SWDHOST_CR_OP_PREP_CS
			| (SWDHOST_CR_CSLEN_MAX << SWDHOST_CR_CSLEN_Pos);

	SWD.CSDR[0] = 0x11111110;
	SWD.CSDR[1] = 0xCCCC3331;
	SWD.CSDR[2] = 0x7777EEE2;
	SWD.CSDR[3] = 0xF0F0F0F3;
	SWD.CSDR[4] = 0x88888884;
	SWD.CSDR[5] = 0x7777EEE5;
	SWD.CSDR[6] = 0xF0F0F0F6;
	SWD.CSDR[7] = 0x88888887;

	swdhost_execute_op(&SWD);
	if (swdhost_transaction_prepared(&SWD)) {
		swdhost_transaction_start(&SWD);
		for (; !swdhost_transaction_is_finished(&SWD);) {
			swdhost_swdclk_falling_edge_handler(&SWD);
			swdio_bit++;
		}
	} else {
		err |= ERR_TRANSACTION_NOT_PREPARED_CS;
	}

	return 0;
}
