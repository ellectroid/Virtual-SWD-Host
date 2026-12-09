# Virtual-SWD-Host-Bit-Bang
Virtual SWD host peripheral for handling transactions on physical and data link layers (bit-bang of individual transactions)

Cross-platform virtual peripheral device for bit-banging SWD communication as SWD host.

Implementation follows ARM Debug Interface Architecture Specification ADIv5.0 to ADIv5.2 IHI0031.

Features:
- SWDv1 and SWDv2
- Implemented as a pseudo-peripheral with registers
- The entire structure is 64 bytes
- Completely platform-agnostic
- SWD line reset sequence
- Read/Write transactions
- Arbitrary bit sequence output for entering/exiting SWD/JTAG/Dormant modes (1-255 bits)
- Detection and handling of various error states and events:
  - ACK WAIT/FAULT recognition
  - Invalid ACK recognition
  - Bad parity bit recognition for read operations
  - Optional clocking of data phase with WAIT/FAULT for sticky overruns
- Full SWDv2 support: optional ignore of bad ACK on writes to enable SWDv2 Target Select
- Configurable turnaround length (1-4)
- Optional dummy low cycle phase at the end of a transaction (0 - 8)
- Uses user-supplied hardware-specific hooks to bit-bang using GPIO

This is a simple SWD bit-bang transaction engine. It takes one operation request and executes it using GPIO control hooks, while handling all possible error events, if necessary. It is completely agnostic to the request command it transmits/receives.   

See test code for details.
