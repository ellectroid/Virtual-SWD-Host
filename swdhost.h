#ifndef SWDHOST_H_
#define SWDHOST_H_

/*
 Virtual Peripheral SWDHOST Single Header Library

 Supports SWDv1, SWDv2

 Technical documentation used:
 ARM Debug Interface Architecture Specification ADIv5.0 to ADIv5.2 IHI0031

 USAGE

 #include "swdhost.h"

 Optional before include:

 #define SWDHOST_IMPLEMENTATION
 Generate implementation.

 #define SWDHOST_DEBUG_TRACE_PIN_LEVEL
 Enable software tracing of the state of SWDCLK and SWDIO pins in the SR register

 #define SWDHOST_DEBUG_USE_STUB_HW_FUNCTIONS
 Implementation will include empty stub functions for hardware SWDIO control

 All inputs are expected to be valid SWD commands.
 Invalid input causes undefined behavior.

 Virtual register access policies:
 [RW] - Read/write
 [RO] - Read only (do not modify manually)

 Features:
 - SWD Host drives SWDIO on falling edge, samples on falling edge
 - SWD Target drives SWDIO on rising edge, samples on rising edge
 - SWD Host does not drive SWDIO during turnaround stages
 - SWD Reset sequence (50xHIGH + 16xLOW)
 - SWD Read & Write transactions
 - Optional data phase after WAIT/FAULT on read or write request (sticky overrun)
 - Configurable turnaround duration (1-8 cycles; Default: 1)
 - Optional trailing dummy cycles after transaction (1-8 cycles; Default: OFF)
 - Detection of bad/missing ACK from target
 - Detection of read data parity error
 - Optional ignore of ACK value during writes for SWDv2 target selection

 Initialization and use:
 - Call init function, it will set constants, clear SR, set ready flag
 - Configure SWD host parameters in CR
 - Load the desired operation into CR
 - Configure optional operation parameters in CR (e.g. trailing dummy cycles)
 - (Conditional) Load host request command into HRQXR
 - (Conditional) Load data into DR
 - Execute operation
 - Trigger hardware execution (externally) by triggering falling edge handler within hardware bit-bang timings
 - Wait until ready flag is set (transaction physically executed)
 - (Conditional) Inspect SR for errors (ACK error flag, ACK value, read parity error flag)
 - (Conditional) Read out the data from DR
 - Load the next desired operation in CR...
 - Prepare reset or prepare transaction operations
 are NOP if ready flag is not set.
 Clear SR operation executes always and always sets ready flag (do not use during physical communication)
 Prepare reset and prepare transaction automatically clear SR and internal state,
 no need to clear SR manually between operations.

 */

#include <stdint.h>

typedef struct {
	volatile uint32_t CR; //[RW] Control register (host config, dispatch operation)
	volatile uint32_t SR;   //[RO] Status register (ready, errors, ACK response)
	volatile uint32_t DR;         //[RW] Data register
	volatile uint32_t HRQXR;       //[RW] 8-bit host request register
	volatile uint32_t IDFR[4];    //[RO] Internal data flow registers
	volatile uint32_t CSDR[8];    //[RW] Custom sequence data registers
} SWDHOST;

/* ====== API ====== */
//API
void swdhost_init(SWDHOST *SWD);
void swdhost_execute_op(SWDHOST *SWD);
uint32_t swdhost_transaction_prepared(SWDHOST *SWD);
void swdhost_transaction_start(SWDHOST *SWD);
uint32_t swdhost_transaction_is_finished(SWDHOST *SWD);
void swdhost_swdclk_rising_edge_handler(SWDHOST *SWD);
void swdhost_swdclk_falling_edge_handler(SWDHOST *SWD);

//User-provided hw-specific hooks
//Stub implementation present if defined:
//SWDHOST_DEBUG_USE_STUB_HW_FUNCTIONS
void swdhost_swdio_hw_drive_on();
void swdhost_swdio_hw_drive_off();
void swdhost_swdio_hw_drive_high();
void swdhost_swdio_hw_drive_low();
uint8_t swdhost_swdio_hw_sample();

/* ====== Control register (CR) ====== */

//Modify CR only if SR_RDY is set
//Execute RQX command request
#define SWDHOST_CR_OP_Pos           0
#define SWDHOST_CR_OP_Msk           (0x0F << SWDHOST_CR_OP_Pos)
#define SWDHOST_CR_OP               SWDHOST_CR_OP_Msk
#define SWDHOST_CR_OP_NONE          (0 << SWDHOST_CR_OP_Pos)
#define SWDHOST_CR_OP_SR_CLR        (1 << SWDHOST_CR_OP_Pos) //just clear status register
#define SWDHOST_CR_OP_PREP_RESET    (2 << SWDHOST_CR_OP_Pos) //clears status register, sets operation prepared flag
#define SWDHOST_CR_OP_PREP_TRANSACT (3 << SWDHOST_CR_OP_Pos) //clears status register, sets operation prepared flag
#define SWDHOST_CR_OP_PREP_CS       (4 << SWDHOST_CR_OP_Pos) //clears status register, sets operation prepared flag

//SWD Turnaround cycles
#define SWDHOST_CR_TRNCYC_Pos       4
#define SWDHOST_CR_TRNCYC_Msk       (0x07 << SWDHOST_CR_TRNCYC_Pos)
#define SWDHOST_CR_TRNCYC_1         (0 << SWDHOST_CR_TRNCYC_Pos)
#define SWDHOST_CR_TRNCYC_2         (1 << SWDHOST_CR_TRNCYC_Pos)
#define SWDHOST_CR_TRNCYC_3         (2 << SWDHOST_CR_TRNCYC_Pos)
#define SWDHOST_CR_TRNCYC_4         (3 << SWDHOST_CR_TRNCYC_Pos)
#define SWDHOST_CR_TRNCYC           SWDHOST_CR_TRNCYC_Msk

//add dummy cycles at the end of transaction
#define SWDHOST_CR_TRDUMMYEN_Pos    7
#define SWDHOST_CR_TRDUMMYEN_Msk    (0x01 << SWDHOST_CR_TRDUMMYEN_Pos)
#define SWDHOST_CR_TRDUMMYEN        SWDHOST_CR_TRDUMMYEN_Msk

//Clock out N more dummy cycles after the end of data (trailing dummy cycles; 1 - 8)
#define SWDHOST_CR_TRDUMMY_Pos      8
#define SWDHOST_CR_TRDUMMY_Msk      (0x07 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY          SWDHOST_CR_TRDUMMY_Msk
#define SWDHOST_CR_TRDUMMY_1        (0 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_2        (1 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_3        (2 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_4        (3 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_5        (4 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_6        (5 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_7        (6 << SWDHOST_CR_TRDUMMY_Pos)
#define SWDHOST_CR_TRDUMMY_8        (7 << SWDHOST_CR_TRDUMMY_Pos)

//For sticky overrun, force data phase even with ack value WAIT or FAULT
#define SWDHOST_CR_WAIT_FAULT_CLOCK_DATA_Pos       12
#define SWDHOST_CR_WAIT_FAULT_CLOCK_DATA_Msk       (0x01 << SWDHOST_CR_WAIT_FAULT_CLOCK_DATA_Pos)
#define SWDHOST_CR_WAIT_FAULT_CLOCK_DATA           SWDHOST_CR_WAIT_FAULT_CLOCK_DATA_Msk

//For SWDv2 Target Select, ignore ACK value and proceed like it's OK
#define SWDHOST_CR_WRITE_ACK_IGNORE_Pos         13
#define SWDHOST_CR_WRITE_ACK_IGNORE_Msk         (0x01 << SWDHOST_CR_WRITE_ACK_IGNORE_Pos)
#define SWDHOST_CR_WRITE_ACK_IGNORE             SWDHOST_CR_WRITE_ACK_IGNORE_Msk

//Custom sequence length
#define SWDHOST_CR_CSLEN_Pos                       16
#define SWDHOST_CR_CSLEN_Msk                       (0xFF << SWDHOST_CR_CSLEN_Pos)
#define SWDHOST_CR_CSLEN                           SWDHOST_CR_CSLEN_Msk
#define SWDHOST_CR_CSLEN_MAX                       (0xFF)

/* ====== Status register (SR) ====== */

//Ready to execute the next command (device not busy; no physical communication)
//Modifying any registers while the device is not ready is undefined behavior
#define SWDHOST_SR_RDY_Pos          0
#define SWDHOST_SR_RDY_Msk          (0x01 << SWDHOST_SR_RDY_Pos)
#define SWDHOST_SR_RDY              SWDHOST_SR_RDY_Msk

//Hardware hooks not configured error
#define SWDHOST_SR_HWCONFERR_Pos    1
#define SWDHOST_SR_HWCONFERR_Msk    (0x01 << SWDHOST_SR_HWCONFERR_Pos)
#define SWDHOST_SR_HWCONFERR        SWDHOST_SR_HWCONFERR_Msk

//Read data parity error
#define SWDHOST_SR_RPERR_Pos        2
#define SWDHOST_SR_RPERR_Msk        (0x01 << SWDHOST_SR_RPERR_Pos)
#define SWDHOST_SR_RPERR            SWDHOST_SR_RPERR_Msk

//Protocol error flag (received invalid ACK)
#define SWDHOST_SR_ACKERR_Pos       3
#define SWDHOST_SR_ACKERR_Msk       (0x01 << SWDHOST_SR_ACKERR_Pos)
#define SWDHOST_SR_ACKERR           SWDHOST_SR_ACKERR_Msk

//Received ACK from target flag (TACK value is valid)
#define SWDHOST_SR_TACKF_Pos        4
#define SWDHOST_SR_TACKF_Msk        (0x01 << SWDHOST_SR_TACKF_Pos)
#define SWDHOST_SR_TACKF            SWDHOST_SR_TACKF_Msk

//Target ACK response (raw value)
#define SWDHOST_SR_TACK_Pos         5
#define SWDHOST_SR_TACK_Msk         (0x07 << SWDHOST_SR_TACK_Pos)
#define SWDHOST_SR_TACK             SWDHOST_SR_TACK_Msk
#define SWDHOST_SR_TACK_OK          (0x01 << SWDHOST_SR_TACK_Pos)
#define SWDHOST_SR_TACK_WAIT        (0x02 << SWDHOST_SR_TACK_Pos)
#define SWDHOST_SR_TACK_FAULT       (0x04 << SWDHOST_SR_TACK_Pos)

#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
//SWDCLK HIGH flag
#define SWDHOST_SR_SWDCLKH_Pos      8
#define SWDHOST_SR_SWDCLKH_Msk      (0x01 << SWDHOST_SR_SWDCLKH_Pos)
#define SWDHOST_SR_SWDCLKH          SWDHOST_SR_SWDCLKH_Msk

//SWDIO HIGH flag
#define SWDHOST_SR_SWDIOH_Pos      9
#define SWDHOST_SR_SWDIOH_Msk      (0x01 << SWDHOST_SR_SWDIOH_Pos)
#define SWDHOST_SR_SWDIOH          SWDHOST_SR_SWDIOH_Msk

#else
//RESERVED8 HIGH flag
#define SWDHOST_SR_RESERVED8_Pos      8
#define SWDHOST_SR_RESERVED8_Msk      (0x01 << SWDHOST_SR_RESERVED8_Pos)
#define SWDHOST_SR_RESERVED8          SWDHOST_SR_RESERVED8_Msk

//SWDIO HIGH flag
#define SWDHOST_SR_RESERVED9_Pos      9
#define SWDHOST_SR_RESERVED9_Msk      (0x01 << SWDHOST_SR_RESERVED9_Pos)
#define SWDHOST_SR_RESERVED9          SWDHOST_SR_RESERVED9_Msk
#endif

//Operation prepared, can be executed
#define SWDHOST_SR_OPPRPRD_Pos     31
#define SWDHOST_SR_OPPRPRD_Msk     (0x01 << SWDHOST_SR_OPPRPRD_Pos)
#define SWDHOST_SR_OPPRPRD         SWDHOST_SR_OPPRPRD_Msk

/* ====== Host Request Register (HRQXR) ====== */

// Start bit (always 1)
#define SWDHOST_HRQXR_START_Pos     0
#define SWDHOST_HRQXR_START_Msk     (0x01 << SWDHOST_HRQXR_START_Pos)
#define SWDHOST_HRQXR_START         SWDHOST_HRQXR_START_Msk

// Access Port / Debug Port select

#define SWDHOST_HRQXR_APNDP_Pos     1
#define SWDHOST_HRQXR_APNDP_Msk     (0x01 << SWDHOST_HRQXR_APNDP_Pos)
#define SWDHOST_HRQXR_APNDP         SWDHOST_HRQXR_APNDP_Msk

#define SWDHOST_HRQXR_DP            (0 << SWDHOST_HRQXR_APNDP_Pos)
#define SWDHOST_HRQXR_AP            (1 << SWDHOST_HRQXR_APNDP_Pos)

// Read / Write select

#define SWDHOST_HRQXR_RNW_Pos       2
#define SWDHOST_HRQXR_RNW_Msk       (0x01 << SWDHOST_HRQXR_RNW_Pos)
#define SWDHOST_HRQXR_RNW           SWDHOST_HRQXR_RNW_Msk

#define SWDHOST_HRQXR_WRITE         (0 << SWDHOST_HRQXR_RNW_Pos)
#define SWDHOST_HRQXR_READ          (1 << SWDHOST_HRQXR_RNW_Pos)

// Register address bit A2

#define SWDHOST_HRQXR_A2_Pos        3
#define SWDHOST_HRQXR_A2_Msk        (0x01 << SWDHOST_HRQXR_A2_Pos)
#define SWDHOST_HRQXR_A2            SWDHOST_HRQXR_A2_Msk

// Register address bit A3

#define SWDHOST_HRQXR_A3_Pos        4
#define SWDHOST_HRQXR_A3_Msk        (0x01 << SWDHOST_HRQXR_A3_Pos)
#define SWDHOST_HRQXR_A3            SWDHOST_HRQXR_A3_Msk

// Addresses

#define SWDHOST_HRQXR_ADDR_0        (0)
#define SWDHOST_HRQXR_ADDR_4        (SWDHOST_HRQXR_A2)
#define SWDHOST_HRQXR_ADDR_8        (SWDHOST_HRQXR_A3)
#define SWDHOST_HRQXR_ADDR_C        (SWDHOST_HRQXR_A2 | SWDHOST_HRQXR_A3)

// Request parity

#define SWDHOST_HRQXR_PARITY_Pos    5
#define SWDHOST_HRQXR_PARITY_Msk    (0x01 << SWDHOST_HRQXR_PARITY_Pos)
#define SWDHOST_HRQXR_PARITY        SWDHOST_HRQXR_PARITY_Msk

// Stop bit (always 0)

#define SWDHOST_HRQXR_STOP_Pos      6
#define SWDHOST_HRQXR_STOP_Msk      (0x01 << SWDHOST_HRQXR_STOP_Pos)
#define SWDHOST_HRQXR_STOP          SWDHOST_HRQXR_STOP_Msk

// Park bit (always 1)

#define SWDHOST_HRQXR_PARK_Pos      7
#define SWDHOST_HRQXR_PARK_Msk      (0x01 << SWDHOST_HRQXR_PARK_Pos)
#define SWDHOST_HRQXR_PARK          SWDHOST_HRQXR_PARK_Msk

/* ====== Internal data flow register (IDFR[..]) ====== */

//IDFR[0]
#define SWDHOST_IDFR0_OP_Pos        0
#define SWDHOST_IDFR0_OP_Msk        (0x0F << SWDHOST_IDFR0_OP_Pos)
#define SWDHOST_IDFR0_OP            SWDHOST_IDFR0_OP_Msk
#define SWDHOST_IDFR0_OP_WRITE      (0 << SWDHOST_IDFR0_OP_Pos)
#define SWDHOST_IDFR0_OP_READ       (1 << SWDHOST_IDFR0_OP_Pos)
#define SWDHOST_IDFR0_OP_RESET      (2 << SWDHOST_IDFR0_OP_Pos)
#define SWDHOST_IDFR0_OP_CS         (3 << SWDHOST_IDFR0_OP_Pos)

#define SWDHOST_IDFR0_STG_Pos       4
#define SWDHOST_IDFR0_STG_Msk       (0x0F << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG           SWDHOST_IDFR0_STG_Msk
#define SWDHOST_IDFR0_STG_IDLE      (0 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_HRQX      (1 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_HRQXTRN   (2 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_TACK      (3 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_TACKTRN   (4 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_TRDATA    (5 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_HWDATA    (6 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_TRDATATRN (7 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_SWDRST    (8 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_TRDUM     (9 << SWDHOST_IDFR0_STG_Pos)
#define SWDHOST_IDFR0_STG_CS        (10 << SWDHOST_IDFR0_STG_Pos)

#define SWDHOST_IDFR0_RDATA_PBIT_Pos  8
#define SWDHOST_IDFR0_RDATA_PBIT_Msk  (0x01 << SWDHOST_IDFR0_RDATA_PBIT_Pos)
#define SWDHOST_IDFR0_RDATA_PBIT      SWDHOST_IDFR0_RDATA_PBIT_Msk

#define SWDHOST_IDFR0_WDATA_PBIT_Pos  9
#define SWDHOST_IDFR0_WDATA_PBIT_Msk  (0x01 << SWDHOST_IDFR0_WDATA_PBIT_Pos)
#define SWDHOST_IDFR0_WDATA_PBIT      SWDHOST_IDFR0_WDATA_PBIT_Msk

#define SWDHOST_IDFR0_CSBIT_Pos       16
#define SWDHOST_IDFR0_CSBIT_Msk       (0xFF << SWDHOST_IDFR0_CSBIT_Pos)
#define SWDHOST_IDFR0_CSBIT           SWDHOST_IDFR0_CSBIT_Msk

#define SWDHOST_IDFR0_CSLEN_Pos       24
#define SWDHOST_IDFR0_CSLEN_Msk       (0xFF << SWDHOST_IDFR0_CSLEN_Pos)
#define SWDHOST_IDFR0_CSLEN           SWDHOST_IDFR0_CSLEN_Msk

//IDFR[1]

#define SWDHOST_IDFR1_HRQXBIT_Pos   0
#define SWDHOST_IDFR1_HRQXBIT_Msk   (0x0F << SWDHOST_IDFR1_HRQXBIT_Pos)
#define SWDHOST_IDFR1_HRQXBIT       SWDHOST_IDFR1_HRQXBIT_Msk

#define SWDHOST_IDFR1_HRQXLEN_Pos   4
#define SWDHOST_IDFR1_HRQXLEN_Msk   (0x0F << SWDHOST_IDFR1_HRQXLEN_Pos)
#define SWDHOST_IDFR1_HRQXLEN       SWDHOST_IDFR1_HRQXLEN_Msk

#define SWDHOST_IDFR1_HRQXTRNBIT_Pos  8
#define SWDHOST_IDFR1_HRQXTRNBIT_Msk  (0x0F << SWDHOST_IDFR1_HRQXTRNBIT_Pos)
#define SWDHOST_IDFR1_HRQXTRNBIT      SWDHOST_IDFR1_HRQXTRNBIT_Msk

#define SWDHOST_IDFR1_HRQXTRNLEN_Pos  12
#define SWDHOST_IDFR1_HRQXTRNLEN_Msk  (0x0F << SWDHOST_IDFR1_HRQXTRNLEN_Pos)
#define SWDHOST_IDFR1_HRQXTRNLEN      SWDHOST_IDFR1_HRQXTRNLEN_Msk

#define SWDHOST_IDFR1_ACKBIT_Pos    16
#define SWDHOST_IDFR1_ACKBIT_Msk    (0x03 << SWDHOST_IDFR1_ACKBIT_Pos)
#define SWDHOST_IDFR1_ACKBIT        SWDHOST_IDFR1_ACKBIT_Msk

#define SWDHOST_IDFR1_ACKLEN_Pos    18
#define SWDHOST_IDFR1_ACKLEN_Msk    (0x03 << SWDHOST_IDFR1_ACKLEN_Pos)
#define SWDHOST_IDFR1_ACKLEN        SWDHOST_IDFR1_ACKLEN_Msk

#define SWDHOST_IDFR1_ACKTRNBIT_Pos  20
#define SWDHOST_IDFR1_ACKTRNBIT_Msk  (0x0F << SWDHOST_IDFR1_ACKTRNBIT_Pos)
#define SWDHOST_IDFR1_ACKTRNBIT      SWDHOST_IDFR1_ACKTRNBIT_Msk

#define SWDHOST_IDFR1_ACKTRNLEN_Pos  24
#define SWDHOST_IDFR1_ACKTRNLEN_Msk  (0x0F << SWDHOST_IDFR1_ACKTRNLEN_Pos)
#define SWDHOST_IDFR1_ACKTRNLEN      SWDHOST_IDFR1_ACKTRNLEN_Msk

#define SWDHOST_IDFR1_RESERVED_Pos   28
#define SWDHOST_IDFR1_RESERVED_Msk  (0x0F << SWDHOST_IDFR1_RESERVED_Pos)
#define SWDHOST_IDFR1_RESERVED      SWDHOST_IDFR1_RESERVED_Msk

//IDFR[2]

#define SWDHOST_IDFR2_RDATABIT_Pos   0
#define SWDHOST_IDFR2_RDATABIT_Msk   (0x3F << SWDHOST_IDFR2_RDATABIT_Pos)
#define SWDHOST_IDFR2_RDATABIT       SWDHOST_IDFR2_RDATABIT_Msk

#define SWDHOST_IDFR2_RDATALEN_Pos    6
#define SWDHOST_IDFR2_RDATALEN_Msk    (0x3F << SWDHOST_IDFR2_RDATALEN_Pos)
#define SWDHOST_IDFR2_RDATALEN        SWDHOST_IDFR2_RDATALEN_Msk

#define SWDHOST_IDFR2_RDATATRNBIT_Pos   12
#define SWDHOST_IDFR2_RDATATRNBIT_Msk   (0x0F << SWDHOST_IDFR2_RDATATRNBIT_Pos)
#define SWDHOST_IDFR2_RDATATRNBIT       SWDHOST_IDFR2_RDATATRNBIT_Msk

#define SWDHOST_IDFR2_RDATATRNLEN_Pos    16
#define SWDHOST_IDFR2_RDATATRNLEN_Msk    (0x0F << SWDHOST_IDFR2_RDATATRNLEN_Pos)
#define SWDHOST_IDFR2_RDATATRNLEN        SWDHOST_IDFR2_RDATATRNLEN_Msk

#define SWDHOST_IDFR2_WDATABIT_Pos   20
#define SWDHOST_IDFR2_WDATABIT_Msk   (0x3F << SWDHOST_IDFR2_WDATABIT_Pos)
#define SWDHOST_IDFR2_WDATABIT       SWDHOST_IDFR2_WDATABIT_Msk

#define SWDHOST_IDFR2_WDATALEN_Pos    26
#define SWDHOST_IDFR2_WDATALEN_Msk    (0x3F << SWDHOST_IDFR2_WDATALEN_Pos)
#define SWDHOST_IDFR2_WDATALEN        SWDHOST_IDFR2_WDATALEN_Msk

//IDFR[3]

#define SWDHOST_IDFR3_SWDRSTBIT_Pos   0
#define SWDHOST_IDFR3_SWDRSTBIT_Msk   (0x3F << SWDHOST_IDFR3_SWDRSTBIT_Pos)
#define SWDHOST_IDFR3_SWDRSTBIT       SWDHOST_IDFR3_SWDRSTBIT_Msk

#define SWDHOST_IDFR3_SWDRSTLEN_Pos   6
#define SWDHOST_IDFR3_SWDRSTLEN_Msk   (0x3F << SWDHOST_IDFR3_SWDRSTLEN_Pos)
#define SWDHOST_IDFR3_SWDRSTLEN       SWDHOST_IDFR3_SWDRSTLEN_Msk

#define SWDHOST_IDFR3_TRDUMBIT_Pos   12
#define SWDHOST_IDFR3_TRDUMBIT_Msk   (0x0F << SWDHOST_IDFR3_TRDUMBIT_Pos)
#define SWDHOST_IDFR3_TRDUMBIT       SWDHOST_IDFR3_TRDUMBIT_Msk

#define SWDHOST_IDFR3_TRDUMLEN_Pos    16
#define SWDHOST_IDFR3_TRDUMLEN_Msk    (0x0F << SWDHOST_IDFR3_TRDUMLEN_Pos)
#define SWDHOST_IDFR3_TRDUMLEN        SWDHOST_IDFR3_TRDUMLEN_Msk

/* ====== Supplementary constants ====== */

#define SWDHOST_CONST_STGLEN_HRQX    8
#define SWDHOST_CONST_STGLEN_ACK     3
#define SWDHOST_CONST_STGLEN_DATA    33
#define SWDHOST_CONST_STGLEN_SWDRST  50
#define SWDHOST_CONST_STGLEN_RSTDUM  16

/* ====== IMPLEMENTATION ====== */

#ifdef SWDHOST_IMPLEMENTATION

static inline void swdhost_op_clear_sr(SWDHOST *SWD);
static inline void swdhost_op_clear_idfr(SWDHOST *SWD);
static inline void swdhost_op_prepare_reset(SWDHOST *SWD);
static inline void swdhost_op_prepare_read(SWDHOST *SWD);
static inline void swdhost_op_prepare_write(SWDHOST *SWD);
static inline void swdhost_op_prepare_custom_sequence(SWDHOST *SWD);


void swdhost_init(SWDHOST *SWD){
	//Initialize all constant fields
	SWD->IDFR[0] = 0;
	SWD->IDFR[1] = (SWDHOST_CONST_STGLEN_ACK << SWDHOST_IDFR1_ACKLEN_Pos) | (SWDHOST_CONST_STGLEN_HRQX << SWDHOST_IDFR1_HRQXLEN_Pos);
    SWD->IDFR[2] = (SWDHOST_CONST_STGLEN_DATA << SWDHOST_IDFR2_RDATALEN_Pos) | (SWDHOST_CONST_STGLEN_DATA << SWDHOST_IDFR2_WDATALEN_Pos);
    SWD->IDFR[3] = (SWDHOST_CONST_STGLEN_SWDRST << SWDHOST_IDFR3_SWDRSTLEN_Pos);
    SWD->CSDR[0] = 0;
    SWD->CSDR[1] = 0;
    SWD->CSDR[2] = 0;
    SWD->CSDR[3] = 0;
    SWD->CSDR[4] = 0;
    SWD->CSDR[5] = 0;
    SWD->CSDR[6] = 0;
    SWD->CSDR[7] = 0;

    //Initialize CR
    SWD->CR = SWDHOST_CR_TRNCYC_1;

    //Initialize SR, set ready flag
	swdhost_op_clear_sr(SWD);
}

void swdhost_execute_op(SWDHOST *SWD) {
	uint8_t swdhost_op = SWD->CR & SWDHOST_CR_OP;
	switch (swdhost_op) {
	case (SWDHOST_CR_OP_SR_CLR):
		swdhost_op_clear_sr(SWD);
		break;
	case (SWDHOST_CR_OP_PREP_RESET):
		if (!(SWD->SR & SWDHOST_SR_RDY))   return;
		swdhost_op_clear_sr(SWD);
		swdhost_op_clear_idfr(SWD);
		swdhost_op_prepare_reset(SWD);
		SWD->SR |= SWDHOST_SR_OPPRPRD;
		break;
	case (SWDHOST_CR_OP_PREP_TRANSACT):
		if (!(SWD->SR & SWDHOST_SR_RDY))   return;
		swdhost_op_clear_sr(SWD);
		swdhost_op_clear_idfr(SWD);
		if (SWD->HRQXR & SWDHOST_HRQXR_READ) {
			swdhost_op_prepare_read(SWD);
		} else {
			swdhost_op_prepare_write(SWD);
		}
		SWD->SR |= SWDHOST_SR_OPPRPRD;
		break;
	case (SWDHOST_CR_OP_PREP_CS):
		if (!(SWD->SR & SWDHOST_SR_RDY))   return;
	    if (!(SWD->CR & SWDHOST_CR_CSLEN) || (SWD->CR & SWDHOST_CR_CSLEN) > (SWDHOST_CR_CSLEN_MAX) << SWDHOST_CR_CSLEN_Pos) return;
	    swdhost_op_clear_sr(SWD);
	    swdhost_op_clear_idfr(SWD);
	    swdhost_op_prepare_custom_sequence(SWD);
	SWD->SR |= SWDHOST_SR_OPPRPRD;
	break;
	default:
		break;
	}
}

uint32_t swdhost_transaction_prepared(SWDHOST *SWD){
	return (SWD->SR & SWDHOST_SR_OPPRPRD);
}

void swdhost_transaction_start(SWDHOST *SWD){
	SWD->SR &= ~SWDHOST_SR_RDY;
}

uint32_t swdhost_transaction_is_finished(SWDHOST *SWD){
	return (SWD->SR & SWDHOST_SR_RDY);
}

static inline void swdhost_op_clear_sr(SWDHOST *SWD) {
	SWD->SR =
	    (SWD->SR &
	    ~(SWDHOST_SR_OPPRPRD |
	      SWDHOST_SR_HWCONFERR |
	      SWDHOST_SR_ACKERR |
	      SWDHOST_SR_RPERR |
	      SWDHOST_SR_TACKF |
	      SWDHOST_SR_TACK
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		| SWDHOST_SR_SWDCLKH
#endif
	    )
	    )
	    | SWDHOST_SR_RDY
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		| SWDHOST_SR_SWDIOH;
#endif
;
}

static inline void swdhost_op_clear_idfr(SWDHOST *SWD) {
	SWD->IDFR[0] = 0;
	SWD->IDFR[1] = SWD->IDFR[1] & (SWDHOST_IDFR1_ACKLEN | SWDHOST_IDFR1_HRQXLEN);
	SWD->IDFR[2] = SWD->IDFR[2] & (SWDHOST_IDFR2_RDATALEN | SWDHOST_IDFR2_WDATALEN);
	SWD->IDFR[3] = SWD->IDFR[3] & (SWDHOST_IDFR3_SWDRSTLEN);
}



static inline void swdhost_op_prepare_reset(SWDHOST *SWD) {
	    SWD->IDFR[0] |= SWDHOST_IDFR0_OP_RESET | SWDHOST_IDFR0_STG_SWDRST;
	    SWD->IDFR[3] |=
	        (SWDHOST_CONST_STGLEN_RSTDUM
	        << SWDHOST_IDFR3_TRDUMLEN_Pos);
}

static inline void swdhost_op_prepare_read(SWDHOST *SWD) {
    SWD->DR = 0;
    SWD->IDFR[0] |= SWDHOST_IDFR0_OP_READ | SWDHOST_IDFR0_STG_HRQX;
    uint32_t trnlen =
        ((SWD->CR & SWDHOST_CR_TRNCYC)
        >> SWDHOST_CR_TRNCYC_Pos) + 1;
    SWD->IDFR[1] |=
            (trnlen << SWDHOST_IDFR1_HRQXTRNLEN_Pos) | (trnlen << SWDHOST_IDFR1_ACKTRNLEN_Pos);
    SWD->IDFR[2] |= (trnlen << SWDHOST_IDFR2_RDATATRNLEN_Pos);
    if (SWD->CR & SWDHOST_CR_TRDUMMYEN)
    {
        SWD->IDFR[3] |=
            ((((SWD->CR & SWDHOST_CR_TRDUMMY)
            >> SWDHOST_CR_TRDUMMY_Pos) + 1)
            << SWDHOST_IDFR3_TRDUMLEN_Pos);
    }
}

static inline void swdhost_op_prepare_write(SWDHOST *SWD) {
    uint32_t wparity_bit = 0;
    uint32_t data = SWD->DR;
    for(uint8_t i = 0; i < 32; i++)
    {
        wparity_bit ^= (data & 0x01);
        data >>= 1;
    }

    uint32_t trnlen =
            ((SWD->CR & SWDHOST_CR_TRNCYC)
            >> SWDHOST_CR_TRNCYC_Pos) + 1;

    SWD->IDFR[0] |= SWDHOST_IDFR0_OP_WRITE | SWDHOST_IDFR0_STG_HRQX | (wparity_bit << SWDHOST_IDFR0_WDATA_PBIT_Pos);
    SWD->IDFR[1] |=
                (trnlen << SWDHOST_IDFR1_HRQXTRNLEN_Pos) | (trnlen << SWDHOST_IDFR1_ACKTRNLEN_Pos);
    if (SWD->CR & SWDHOST_CR_TRDUMMYEN)
    {
        SWD->IDFR[3] |=
            ((((SWD->CR & SWDHOST_CR_TRDUMMY)
            >> SWDHOST_CR_TRDUMMY_Pos) + 1)
            << SWDHOST_IDFR3_TRDUMLEN_Pos);
    }
}

static inline void swdhost_op_prepare_custom_sequence(SWDHOST* SWD){
	SWD->IDFR[0] |= SWDHOST_IDFR0_OP_CS | SWDHOST_IDFR0_STG_CS | (((SWD->CR & SWDHOST_CR_CSLEN) >> SWDHOST_CR_CSLEN_Pos) << SWDHOST_IDFR0_CSLEN_Pos);
}

#ifdef SWDHOST_DEBUG_USE_STUB_HW_FUNCTIONS
void swdhost_swdio_hw_drive_on() {
}
void swdhost_swdio_hw_drive_off() {
}
void swdhost_swdio_hw_drive_high() {
}
void swdhost_swdio_hw_drive_low() {
}
uint8_t swdhost_swdio_hw_sample() {
	return 0;
}
#endif

void swdhost_swdclk_falling_edge_handler(SWDHOST *SWD) {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
	SWD->SR &= ~SWDHOST_SR_SWDCLKH;
#endif
	//if this is the first falling edge handler (idle->operation)
	if (SWD->SR & SWDHOST_SR_OPPRPRD) {
		SWD->SR &= ~(SWDHOST_SR_OPPRPRD | SWDHOST_SR_RDY);
	}

	//get operation and stage so we know what to do on the edge and to what stage to switch if needed
	uint32_t op = SWD->IDFR[0] & SWDHOST_IDFR0_OP;
	uint32_t stage = SWD->IDFR[0] & SWDHOST_IDFR0_STG;

	//if bit 0 of stage, enable/disable swdio drive
	//drive/sample the bit (use DR; use SR ACK field for ACK stage)
	//advance in-stage bit counter
	//if bit counter reached stage len, determine the next stage, advance stage
	//use IDFR for all stage management
	//if ACK stage, check the value of ACK, set error flag and abort operation if invalid ACK value (e.g. ACK 000)

	switch (stage) {
	case (SWDHOST_IDFR0_STG_IDLE):
		//we enter this at the end of transaction
		SWD->SR |= SWDHOST_SR_RDY;
		swdhost_swdio_hw_drive_off();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		SWD->SR |= SWDHOST_SR_SWDIOH;
		SWD->SR &= ~SWDHOST_SR_SWDCLKH;
#endif
		break;

	case (SWDHOST_IDFR0_STG_HRQX):

		if ((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXBIT) == 0) {
			SWD->SR &= ~SWDHOST_SR_RDY;
			swdhost_swdio_hw_drive_on();
		}

		if ((SWD->HRQXR
				>> ((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXBIT)
						>> SWDHOST_IDFR1_HRQXBIT_Pos)) & 0x01) {
			swdhost_swdio_hw_drive_high();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
			SWD->SR |= SWDHOST_SR_SWDIOH;
#endif
		} else {
			swdhost_swdio_hw_drive_low();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
			SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
		}

		SWD->IDFR[1] += (1U << SWDHOST_IDFR1_HRQXBIT_Pos);

		if (((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXBIT) >> SWDHOST_IDFR1_HRQXBIT_Pos)
				>= ((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXLEN)
						>> SWDHOST_IDFR1_HRQXLEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			SWD->IDFR[0] |= SWDHOST_IDFR0_STG_HRQXTRN;
		}

		break;

	case (SWDHOST_IDFR0_STG_HRQXTRN):

		if ((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXTRNBIT) == 0) {
			swdhost_swdio_hw_drive_off();
		}

		SWD->IDFR[1] += (1U << SWDHOST_IDFR1_HRQXTRNBIT_Pos);

		if (((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXTRNBIT)
				>> SWDHOST_IDFR1_HRQXTRNBIT_Pos)
				>= ((SWD->IDFR[1] & SWDHOST_IDFR1_HRQXTRNLEN)
						>> SWDHOST_IDFR1_HRQXTRNLEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TACK;
		}

		break;

	case (SWDHOST_IDFR0_STG_TACK):

	{
		//Always comes after turnaround, so drive is already off
//		if ((SWD->IDFR[1] & SWDHOST_IDFR1_ACKBIT) == 0) {
//			swdhost_swdio_hw_drive_off();
//		}
		uint8_t ackbit = (SWD->IDFR[1] & SWDHOST_IDFR1_ACKBIT)
				>> SWDHOST_IDFR1_ACKBIT_Pos;

		uint8_t bit = swdhost_swdio_hw_sample();

#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL

		if (bit) {
			SWD->SR |= SWDHOST_SR_SWDIOH;
		} else {
			SWD->SR &= ~SWDHOST_SR_SWDIOH;
		}

#endif

		if (bit) {
			SWD->SR |= (1U << (SWDHOST_SR_TACK_Pos + ackbit));
		}

		SWD->IDFR[1] += (1U << SWDHOST_IDFR1_ACKBIT_Pos);

		ackbit++;

		if (ackbit
				>= ((SWD->IDFR[1] & SWDHOST_IDFR1_ACKLEN)
						>> SWDHOST_IDFR1_ACKLEN_Pos)) {
			uint32_t ack = SWD->SR & SWDHOST_SR_TACK;
			SWD->SR |= SWDHOST_SR_TACKF;
			if((op == SWDHOST_IDFR0_OP_WRITE) && (SWD->CR & SWDHOST_CR_WRITE_ACK_IGNORE)){
				ack = SWDHOST_SR_TACK_OK;
			}
			switch (ack) {
			case SWDHOST_SR_TACK_OK:
			    SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			    if (op == SWDHOST_IDFR0_OP_READ) {
			        SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDATA;
			    } else {
			        SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TACKTRN;
			    }
			    break;
			case SWDHOST_SR_TACK_WAIT:
			case SWDHOST_SR_TACK_FAULT:
				SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
				if (op == SWDHOST_IDFR0_OP_READ){
					if(SWD->CR & SWDHOST_CR_WAIT_FAULT_CLOCK_DATA){
				        SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDATA;
					}
					else{
					    SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TACKTRN;
					}
				}
				else{
				    SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TACKTRN;
				}
			    break;
			default:
                SWD->SR |= SWDHOST_SR_ACKERR;
			    SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			    SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
			    break;
			}
		}
	}

		break;

	case (SWDHOST_IDFR0_STG_TACKTRN):
		//Always comes after ACK, so drive is already off
//	    if ((SWD->IDFR[1] & SWDHOST_IDFR1_ACKTRNBIT) == 0) {
//	        swdhost_swdio_hw_drive_off();
//	    }
	    SWD->IDFR[1] += (1U << SWDHOST_IDFR1_ACKTRNBIT_Pos);
	    if (((SWD->IDFR[1] & SWDHOST_IDFR1_ACKTRNBIT)
	        >> SWDHOST_IDFR1_ACKTRNBIT_Pos) >=
	        ((SWD->IDFR[1] & SWDHOST_IDFR1_ACKTRNLEN)
	        >> SWDHOST_IDFR1_ACKTRNLEN_Pos))
	    {
	        SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
	        uint32_t ack = SWD->SR & SWDHOST_SR_TACK;
	        if((op == SWDHOST_IDFR0_OP_WRITE) && (SWD->CR & SWDHOST_CR_WRITE_ACK_IGNORE)){
	        				ack = SWDHOST_SR_TACK_OK;
	        }
	        switch (ack)
	        {
	        case SWDHOST_SR_TACK_OK:
	            SWD->IDFR[0] |= SWDHOST_IDFR0_STG_HWDATA;
	            break;
	        case SWDHOST_SR_TACK_WAIT:
	        case SWDHOST_SR_TACK_FAULT:
	        	if(SWD->CR & SWDHOST_CR_WAIT_FAULT_CLOCK_DATA){
	        		SWD->IDFR[0] |= SWDHOST_IDFR0_STG_HWDATA;
	        	}
	        	else{
	                SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
	        	}
	            break;
	        default:
	            SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
	            break;
	        }
	    }

	    break;

	case (SWDHOST_IDFR0_STG_TRDATA):
		//Always comes after ACK, so drive is already off
        uint32_t rdata_bit_pos = (SWD->IDFR[2] & SWDHOST_IDFR2_RDATABIT) >> SWDHOST_IDFR2_RDATABIT_Pos;
		if (rdata_bit_pos < 32) {
			uint8_t bit = swdhost_swdio_hw_sample();

			if (bit) {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR |= SWDHOST_SR_SWDIOH;
#endif

				SWD->DR |= (1UL
						<< rdata_bit_pos);

				SWD->IDFR[0] ^= SWDHOST_IDFR0_RDATA_PBIT;
			} else {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
			}
		} else {
			uint8_t parity_bit = swdhost_swdio_hw_sample();

			if (parity_bit) {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR |= SWDHOST_SR_SWDIOH;
#endif
			} else {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
			}

			if (parity_bit) {
				if (!(SWD->IDFR[0] & SWDHOST_IDFR0_RDATA_PBIT)) {
					SWD->SR |= SWDHOST_SR_RPERR;
				}
			} else {
				if (SWD->IDFR[0] & SWDHOST_IDFR0_RDATA_PBIT) {
					SWD->SR |= SWDHOST_SR_RPERR;
				}
			}
		}
		rdata_bit_pos++;
		SWD->IDFR[2] = (SWD->IDFR[2] & ~SWDHOST_IDFR2_RDATABIT_Msk) | (rdata_bit_pos << SWDHOST_IDFR2_RDATABIT_Pos);
		if (rdata_bit_pos
				>= ((SWD->IDFR[2] & SWDHOST_IDFR2_RDATALEN)
						>> SWDHOST_IDFR2_RDATALEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDATATRN;
		}

		break;

	case (SWDHOST_IDFR0_STG_HWDATA):
		if ((SWD->IDFR[2] & SWDHOST_IDFR2_WDATABIT) == 0) {
			swdhost_swdio_hw_drive_on();
		}
		if (((SWD->IDFR[2] & SWDHOST_IDFR2_WDATABIT)
				>> SWDHOST_IDFR2_WDATABIT_Pos) < 32) {
			if ((SWD->DR
					>> ((SWD->IDFR[2] & SWDHOST_IDFR2_WDATABIT)
							>> SWDHOST_IDFR2_WDATABIT_Pos)) & 0x01) {
				swdhost_swdio_hw_drive_high();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR |= SWDHOST_SR_SWDIOH;
#endif
			} else {
				swdhost_swdio_hw_drive_low();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
			}
		} else {
			if (SWD->IDFR[0] & SWDHOST_IDFR0_WDATA_PBIT) {
				swdhost_swdio_hw_drive_high();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR |= SWDHOST_SR_SWDIOH;
#endif
			} else {
				swdhost_swdio_hw_drive_low();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
				SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
			}
		}

		SWD->IDFR[2] += (1U << SWDHOST_IDFR2_WDATABIT_Pos);

		if (((SWD->IDFR[2] & SWDHOST_IDFR2_WDATABIT)
				>> SWDHOST_IDFR2_WDATABIT_Pos)
				>= ((SWD->IDFR[2] & SWDHOST_IDFR2_WDATALEN)
						>> SWDHOST_IDFR2_WDATALEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;

			if (((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMLEN)
					>> SWDHOST_IDFR3_TRDUMLEN_Pos) != 0) {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDUM;
			} else {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
			}
		}

		break;

	case (SWDHOST_IDFR0_STG_TRDATATRN):
		//Always comes after target data, so drive is already off
//		if ((SWD->IDFR[2] & SWDHOST_IDFR2_RDATATRNBIT) == 0) {
//			swdhost_swdio_hw_drive_off();
//		}

		SWD->IDFR[2] += (1U << SWDHOST_IDFR2_RDATATRNBIT_Pos);

		if (((SWD->IDFR[2] & SWDHOST_IDFR2_RDATATRNBIT)
				>> SWDHOST_IDFR2_RDATATRNBIT_Pos)
				>= ((SWD->IDFR[2] & SWDHOST_IDFR2_RDATATRNLEN)
						>> SWDHOST_IDFR2_RDATATRNLEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;

			if (((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMLEN)
					>> SWDHOST_IDFR3_TRDUMLEN_Pos) != 0) {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDUM;
			} else {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
			}
		}

		break;

	case (SWDHOST_IDFR0_STG_SWDRST):

		if ((SWD->IDFR[3] & SWDHOST_IDFR3_SWDRSTBIT) == 0) {
			swdhost_swdio_hw_drive_on();
		}

		swdhost_swdio_hw_drive_high();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		SWD->SR |= SWDHOST_SR_SWDIOH;
#endif

		SWD->IDFR[3] += (1U << SWDHOST_IDFR3_SWDRSTBIT_Pos);

		if (((SWD->IDFR[3] & SWDHOST_IDFR3_SWDRSTBIT)
				>> SWDHOST_IDFR3_SWDRSTBIT_Pos)
				>= ((SWD->IDFR[3] & SWDHOST_IDFR3_SWDRSTLEN)
						>> SWDHOST_IDFR3_SWDRSTLEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;

			if (((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMLEN)
					>> SWDHOST_IDFR3_TRDUMLEN_Pos) != 0) {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_TRDUM;
			} else {
				SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
			}
		}

		break;

	case (SWDHOST_IDFR0_STG_TRDUM):
		if ((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMBIT_Msk) == 0) {
			swdhost_swdio_hw_drive_on();
		}
		swdhost_swdio_hw_drive_low();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
		SWD->IDFR[3] += (1U << SWDHOST_IDFR3_TRDUMBIT_Pos);

		if (((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMBIT)
				>> SWDHOST_IDFR3_TRDUMBIT_Pos)
				>= ((SWD->IDFR[3] & SWDHOST_IDFR3_TRDUMLEN)
						>> SWDHOST_IDFR3_TRDUMLEN_Pos)) {
			SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
			SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
		}

		break;

	case(SWDHOST_IDFR0_STG_CS):
		if ((SWD->IDFR[0] & SWDHOST_IDFR0_CSBIT) == 0) {
			SWD->SR &= ~SWDHOST_SR_RDY;
			swdhost_swdio_hw_drive_on();
		}
		uint32_t bit_index = (SWD->IDFR[0] & SWDHOST_IDFR0_CSBIT) >> SWDHOST_IDFR0_CSBIT_Pos;
		uint32_t word = bit_index/32;
		uint32_t bit_in_word = bit_index%32;
		uint32_t output_val = SWD->CSDR[word] & ((uint32_t)1 << bit_in_word);
		if(output_val){
		    swdhost_swdio_hw_drive_high();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
		    SWD->SR |= SWDHOST_SR_SWDIOH;
#endif
		    } else {
		    swdhost_swdio_hw_drive_low();
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
			SWD->SR &= ~SWDHOST_SR_SWDIOH;
#endif
   			}
		    bit_index++;
		    SWD->IDFR[0] = (SWD->IDFR[0] & ~SWDHOST_IDFR0_CSBIT_Msk) | (bit_index << SWDHOST_IDFR0_CSBIT_Pos);
		    uint32_t len = (SWD->IDFR[0] & SWDHOST_IDFR0_CSLEN) >> SWDHOST_IDFR0_CSLEN_Pos;
		    if(bit_index >= len){
		    	SWD->IDFR[0] &= ~SWDHOST_IDFR0_STG;
		        SWD->IDFR[0] |= SWDHOST_IDFR0_STG_IDLE;
		    }
			break;

	default:

		break;
	}

}

void swdhost_swdclk_rising_edge_handler(SWDHOST *SWD) {
#ifdef SWDHOST_DEBUG_TRACE_PIN_LEVEL
	SWD->SR |= SWDHOST_SR_SWDCLKH;
#endif
}

#endif

#endif /* SWDHOST_H_ */
