# ToFUAV flight controller

The `tofuav` branch of the Betaflight fork owns the firmware, target and host tests.
The telemetry changes are commits on top of `8a09a459fddb48a2576e2c75925d96d042acd78c`.
The tracked [BETAFPVG473 header](configs/BETAFPVG473/config.h) derives from
`betaflight/config` commit `fd8cd854cb1bffebf9e098a1d48700a6ac03c5fc`
with the ToFUAV USB product name, SG47 identifier and UID serial enabled.
It is selected by default for this target. No local edits to `src/config` are needed.

## Build and test

Run from the fork root. The firmware build uses Arm GNU 13.3.rel1 and validates
its embedded revision, target name and USB identity. It does not flash a device.

```sh
mkdir -p obj
cc -std=c11 -O2 -Wall -Wextra -Werror -I src/main tofuav/tests/test_msp_cadence.c -o obj/test_msp_cadence
./obj/test_msp_cadence
make -C src/test CC=gcc CXX=g++ test_scheduler_unittest test_vtx_msp_unittest -j4
JOBS=4 ./build_tofuav.sh
```

## MSP contract

Target: `BETAFPVG473` (`STM32G47X_BETAFPVG473`).

Commit `8a09a459f` contains the external setpoint implementation and its
100 ms timeout. The ToFUAV branch adds the required `BOXMSPOVERRIDE` authorization,
forces UART4 to dedicated MSP at 230400 baud before MSP port allocation, and
schedules a nominal 100 Hz native MSPv2 `0x7001` stream. `BOXMSPOVERRIDE` authorizes MSP251 direct rate/thrust setpoints. Keep `msp_override_channels_mask` at `0` so
all physical receiver channels, including the authorization switch, remain the
source of RC data. There is no runtime stream configuration, acknowledgement,
slow polling, retry, or diagnostic protocol.

Configure the receiver mode switch on physical CH6 (Betaflight AUX2) with the
following CLI settings:

```text
set msp_override_channels_mask = 0
aux 2 50 1 1300 2100 0 0
save
```

The first `2` is the free mode-condition slot, permanent ID `50` is
`MSP OVERRIDE`, and AUX index `1` is AUX2/physical CH6. CH6 below 1300 selects
MANUAL with BOX inactive; 1300--1699 selects POSITION with BOX active; and 1700
or above selects AUTO with BOX active. Configuration validation keeps
the existing protection that removes any nonzero raw-RC mask bit assigned to
the AUX channel used by the BOX condition.

The packed little-endian payload is exactly 45 bytes (54 bytes including the
native MSPv2 framing):

| Offset | Field | Type |
|---:|---|---|
| 0 | sequence | `uint32_t` |
| 4 | flags: bit 0 armed, bit 1 `BOXMSPOVERRIDE` direct-setpoint authorization active | `uint8_t` |
| 5 | accelerometer raw XYZ | `int16_t[3]` |
| 11 | gyro XYZ in deg/s, rounded directly from `gyro.gyroADCf` | `int16_t[3]` |
| 17 | attitude XYZ in decidegrees | `int16_t[3]` |
| 23 | main RC channels 1--4 in microseconds | `uint16_t[4]` |
| 31 | AUX1--AUX6 in microseconds | `uint16_t[6]` |
| 43 | filtered battery voltage in centivolts | `uint16_t` |

The scheduler increments `sequence` for every scheduled sample, including a
sample dropped because UART TX is busy. The existing MSP push path remains
latest-only: it neither queues nor retries a frame that does not fit.

## RPM companion frame

The existing `0x7001`/45-byte frame and recording
ABI are unchanged. On the same 100 Hz tick, after successfully sending
`0x7001`, firmware attempts one native MSPv2 `0x7002` frame:

| Payload offset | Field |
|---:|---|
| 0 | `uint32` matching MSP45 sequence |
| 4 | `uint32` FC clock in µs at the start of the source tick; wraps |
| 8 | `uint8` valid bits 0–3 for logical RR/FR/RL/FL |
| 9 | `uint32[4]` mechanical RPM, from Betaflight's pole-aware DShot conversion |
| 25 | `uint16[4]` µs since each valid eRPM value was decoded |

All fields are little-endian. Only four-motor QUADX bidirectional DShot
with configured even pole count is eligible. Values older than 10 ms
are invalid; invalid entries have zeroed data and clear validity bits.
A valid zero can represent a stopped motor. The Betaflight logical
indices already account for output-pin remapping: do not reorder again
on Linux. Linux accepts only a matching, not-yet-paired MSP45 sample
within 10 ms of Linux receive time. Companion reception alone does not
make MSP45 fresh for flight or collection. Both frames total 96 wire bytes per tick (~42% of the 230400 8N1 TX capacity at 100 Hz).

## Source cadence

- The existing real-time `GYRO` task checks an **absolute 10,000 µs phase**
  after each gyro update, at about 8 kHz on A. A snapshot uses the most recent
  completed filtered gyro and DShot values; their producers and rates are
  unchanged. The timestamp is the actual `micros()` reading at capture, not
  the nominal deadline. The next slot does not depend on when a sample ran.
  There is no new timer interrupt or busy wait.
- The slot has a 500 µs late window. Missed slots consume sequence numbers
  and are not backfilled with repeats or closely spaced samples.
- The medium-priority MSP task only sends the latest completed snapshot,
  once. It drops snapshots at age ≥10 ms, and an unsent snapshot may be
  overwritten. Serial encoding and writes are outside the real-time gyro task;
  no retry or snapshot queue is added.
