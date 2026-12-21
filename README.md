# pynquino bsp library (work in progress)
## What is this
This is an Arduino API porting to PYNQ by Xilinx. You'll be able to compile Arduino sketches on the PYNQ.

## Status
Written for the Arduino IOP (MicroBlaze) of the PYNQ-Z1 base overlay, PYNQ v3.0.

| Part | State |
|---|---|
| `pinMode`, `digitalWrite`, `digitalRead` | AXI GPIO. There are no pull-ups: `INPUT_PULLUP` acts as `INPUT` |
| `micros`, `millis`, `delay`, `delayMicroseconds` | AXI Timer 5. Call one of them (not `delayMicroseconds`) at least every 42.9 s, or time is lost |
| `analogWrite` | 1 kHz PWM on D3, D5, D6, D9, D10 (AXI Timers 0 to 4). No PWM on D11: its timer keeps the time |
| `analogRead` | A0 to A5 through the XADC, 0 to 1023. Full scale is that of the XADC, not 5 V |
| `shiftIn`, `shiftOut`, `interrupts`, `noInterrupts` | Available |
| `attachInterrupt`, `Serial`, `SPI`, `Wire`, `String`, `pulseIn` | **Not available.** The C++ files in `src/` are unfinished and are not built |

Do not call `delay_us()` or `delay_ms()` of the PYNQ BSP in a sketch: they use Timer 5 too.

Until December 2026 the GPIO functions used the GPIO driver of the ARM side (`XGpioPs`), so
`wiring_digital.c` did not compile for the IOP, and `delayMicroseconds` and `analogWrite` were empty.

### Tests
```sh
bash test/host_test.sh        # logic, on a PC
bash test/build_check.sh      # build, on a PYNQ board
sudo bash test/hw_test.sh     # on the hardware, about 2 minutes, loads the base overlay
```

Checked on a PYNQ-Z1 on 2026-12-20 with `hw_test.sh`: `micros`, `millis` and `delay` over 100 s, and
that `analogRead`, `digitalRead` and `analogWrite` return.

Checked with an oscilloscope (SIGLENT SDS1204X-E, x10 probes, 10 captures) on 2026-12-21 while
`hw_test.sh` ran:

| Pin | Set by `hw_test.c` | Measured |
|---|---|---|
| D3 | `analogWrite(3, 64)` | 999.987 Hz, duty 25.098 % (64/255 = 25.10 %) |
| D5 | `analogWrite(5, 128)` | 999.987 Hz, duty 50.196 % (128/255 = 50.20 %) |
| D13 | toggled once per `loop()` with `delay(1)` | half period 1.098 ms |

On all three pins HIGH was 3.34 V and LOW −0.06 V.

**Not checked**: PWM on D6, D9 and D10, the accuracy of `analogRead`, and the library build through
`make` in `boards/sw_repo` (below).

## How to use 

### Prerequisites 1. Fix mailbox_bram library
You must update mailbox_bram library accordingly. This is caused by the BRAM size increase mentioned above.
https://github.com/shohei/PYNQ/commit/ef48cbed829094b6bce712e859e3d857db5741fc
#### mailbox_bram
```sh
cd pynq/boards/sw_repo/mailbox_bram/src
```
```diff
- #define STDIN_OFFSET 0xF000
- #define STDOUT_OFFSET 0xF400
- #define RPCIN_OFFSET 0xF800
- #define RPCOUT_OFFSET 0xFC00
+ #define STDIN_OFFSET 0x3F000
+ #define STDOUT_OFFSET 0x3F400
+ #define RPCIN_OFFSET 0x3F800
+ #define RPCOUT_OFFSET 0x3FC00
```
```diff
- int last_available = 0xFFFF;
+ int last_available = 0x3FFFF;
```
#### circular_buffer
boards/sw_repo/pynqmb/src/circular_buffer.h
```diff
- #define MAILBOX_CMD_ADDR       (*(volatile u32 *)(0x0000FFFC))
- #define MAILBOX_DATA(x)        (*(volatile u32 *)(0x0000F000 +((x)*4)))
- #define MAILBOX_DATA_PTR(x)    ( (volatile u32 *)(0x0000F000 +((x)*4)))
- #define MAILBOX_DATA_FLOAT(x)     (*(volatile float *)(0x0000F000 +((x)*4)))
- #define MAILBOX_DATA_FLOAT_PTR(x) ( (volatile float *)(0x0000F000 +((x)*4)))

+ #define MAILBOX_CMD_ADDR       (*(volatile u32 *)(0x00003FFFC))
+ #define MAILBOX_DATA(x)        (*(volatile u32 *)(0x00003F000 +((x)*4)))
+ #define MAILBOX_DATA_PTR(x)    ( (volatile u32 *)(0x00003F000 +((x)*4)))
+ #define MAILBOX_DATA_FLOAT(x)     (*(volatile float *)(0x00003F000 +((x)*4)))
+ #define MAILBOX_DATA_FLOAT_PTR(x) ( (volatile float *)(0x00003F000 +((x)*4)))```
```
### Prerequisites 2. Fix makefile
Create BSP based on hardware definition file top.hdf, rather than default base.hdf.

PYNQ/boards/sw_repo/makefile
```diff
- HDF := ../Pynq-Z1/base/base/base.sdk/base.hdf
+ HDF := ../Pynq-Z1/base/base/base.sdk/base_wrapper.hdf
```

### Prerequisites 3. Update Uartlite library
Add readline() function to Uartlite library

boards/sw_repo/pynqmb/src/uart.c
```c
void uart_readline(uart dev_id, char* read_data){
    unsigned int ReceivedCount = 0;
    while (1) {
            ReceivedCount += XUartLite_Recv(&xuart[dev_id],
                           read_data + ReceivedCount,
                           1);
            if (read_data[ReceivedCount - 1] == '\n') {
                break;
            }
        }
}
```
boards/sw_repo/pynqmb/src/uart.h
```c
void uart_readline(uart dev_id, char* read_data);
```
### Prerequisites 4. Edit build .tcl script
Add pynquino as a build dependency to: 

PYNQ/boards/sw_repo/build_xsdk.tcl
```c
foreach mb $processors {
    set bsp "bsp_${mb}"
    if {![file exists $bsp]} {
        puts "Creating new BSP ${bsp} ..."
        createbsp -name $bsp -proc $mb -hwproject $hw_def -os standalone
        setlib -bsp $bsp -lib pynqmb
add --> setlib -bsp $bsp -lib pynquino
```

### Build 
Here we build a PYNQ-MicroBlaze BSP with pynquino-bsp-library. All the Arduino functions will be merged into libxil.a.
```sh
cd pynq/boards/sw_repo
git clone https://github.com/shohei/pynquino-bsp-library
make
```
Now you've got a bsp_iop_arduino_mb. 


### Install
Copy bsp_iop_arduino_mb folder to pynq/pynq/lib/arduino and rename it as bsp_iop_arduino.
```sh
cp -r bsp_iop_arduino_mb pynq/lib/arduino/bsp_iop_arduino
```

### Post-process. 
#### Fix linker script
You have to update the linker script if you increase the BRAM size to 256K. 

pynq/boards/sw_repo/bsp_iop_arduino_mb/lscript.ld
```diff
MEMORY
{
-  microblaze_bram : ORIGIN = 0x50, LENGTH = 0xEFB0
+  microblaze_bram : ORIGIN = 0x50, LENGTH = 0x3EFB0
}
```
### Fix bsp project name
pynq/boards/sw_repo/bsp_iop_arduino_mb/.project
```diff
-  <name>bsp_iop_arduino_mb</name>
+  <name>bsp_iop_arduino</name>
```
### Fix hardware project name
pynq/lib/arduino/bsp_iop_arduino/.sdkproject
```diff
THIRPARTY=false
- HW_PROJECT_REFERENCE=hw_base
+ HW_PROJECT_REFERENCE=base_wrapper_hw_platform_0 # or suitable name
PROCESSOR=iop_arduino_mb
MSS_FILE=system.mss
```

## Reference
The original code was taken from the project folowing:
http://igg.me/at/zynq

https://github.com/Trenz-Electronic/Arduino-Vivado-SDK
