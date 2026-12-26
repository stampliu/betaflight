/*
 * Custom MSP Protocol Extensions for ToFUAV
 *
 * This file defines custom MSP commands for direct setpoint rate control,
 * allowing AI/autonomous systems to bypass the RC rates curve.
 *
 * Copyright (c) 2025 ToFUAV Project
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

// Custom MSP commands (250-255 reserved for user extensions)
// These commands provide direct control interfaces for AI/autonomous flight

// MSP_SET_SETPOINT_RATE - Set angular rate setpoints directly (bypasses rates curve)
// Payload: 16 bytes (4 x float32, little-endian)
//   - Roll rate (deg/s): -1998 to +1998, positive = roll right
//   - Pitch rate (deg/s): -1998 to +1998, positive = pitch up
//   - Yaw rate (deg/s): -1998 to +1998, positive = yaw right
//   - Throttle (normalized): 0.0 to 1.0
#define MSP_SET_SETPOINT_RATE       251

// MSP_GET_SETPOINT_RATE - Read current external setpoint status (optional)
// Response: 17 bytes
//   - Active flag (uint8): 1 = external control active, 0 = normal RC
//   - Roll rate (float32), Pitch rate (float32), Yaw rate (float32), Throttle (float32)
#define MSP_GET_SETPOINT_RATE       252

// MSP_SET_EXTERNAL_HEADING - Override AHRS heading (yaw) from external source (e.g. Vicon)
// Keeps current roll/pitch, replaces yaw in the internal quaternion.
// Payload: 4 bytes (1 x float32, little-endian)
//   - Heading (degrees): 0..360 (or -180..180), same sign convention as BF attitude.values.yaw / 10
#define MSP_SET_EXTERNAL_HEADING    253

// Fixed native MSPv2 stream consumed by the companion computer.  It is
// emitted by the flight-controller scheduler at 100 Hz; there is no runtime
// configuration or acknowledgement command for this stream.
#define MSP2_TOFUAV_IMU_STREAM             0x7001
#define TOFUAV_MSP_STREAM_RATE_HZ           100
#define TOFUAV_MSP_STREAM_PAYLOAD_LENGTH    45
#define TOFUAV_MSP_STREAM_RC_MAIN_COUNT     4
#define TOFUAV_MSP_STREAM_RC_AUX_COUNT      6

#define TOFUAV_MSP_STREAM_FLAG_ARMED       (1U << 0)
#define TOFUAV_MSP_STREAM_FLAG_OVERRIDE    (1U << 1)

// The payload is deliberately packed.  All multibyte fields are little-endian
// on the target.  gyro_dps is the rounded gyro.gyroADCf value, not a raw sensor
// count reconstructed through the sensor scale.
typedef struct __attribute__((packed)) {
    uint32_t sequence;
    uint8_t flags;
    int16_t accel_raw[3];
    int16_t gyro_dps[3];
    int16_t attitude_decideg[3];
    uint16_t rc_main_us[TOFUAV_MSP_STREAM_RC_MAIN_COUNT];
    uint16_t rc_aux_us[TOFUAV_MSP_STREAM_RC_AUX_COUNT];
    uint16_t battery_voltage_cv;
} tofuavMspStreamPayload_t;

STATIC_ASSERT(sizeof(tofuavMspStreamPayload_t) == TOFUAV_MSP_STREAM_PAYLOAD_LENGTH,
    tofuav_msp_stream_payload_must_be_45_bytes);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, sequence) == 0,
    tofuav_msp_stream_sequence_offset_must_be_0);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, flags) == 4,
    tofuav_msp_stream_flags_offset_must_be_4);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, accel_raw) == 5,
    tofuav_msp_stream_accel_offset_must_be_5);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, gyro_dps) == 11,
    tofuav_msp_stream_gyro_offset_must_be_11);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, attitude_decideg) == 17,
    tofuav_msp_stream_attitude_offset_must_be_17);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, rc_main_us) == 23,
    tofuav_msp_stream_rc_main_offset_must_be_23);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, rc_aux_us) == 31,
    tofuav_msp_stream_rc_aux_offset_must_be_31);
STATIC_ASSERT(offsetof(tofuavMspStreamPayload_t, battery_voltage_cv) == 43,
    tofuav_msp_stream_battery_offset_must_be_43);

#define MSP2_TOFUAV_RPM_STREAM             0x7002
#define TOFUAV_MSP_RPM_PAYLOAD_LENGTH       33
#define TOFUAV_MSP_RPM_MAX_AGE_US           10000
#define TOFUAV_MSP_RPM_MOTORS               4

// Same scheduler cycle and sequence as MSP2_TOFUAV_IMU_STREAM.
typedef struct __attribute__((packed)) {
    uint32_t sequence;
    uint32_t fc_sample_us;
    uint8_t valid_mask;
    uint32_t mechanical_rpm[TOFUAV_MSP_RPM_MOTORS]; // mixer order: RR, FR, RL, FL
    uint16_t age_us[TOFUAV_MSP_RPM_MOTORS];         // FC time since eRPM decoded
} tofuavMspRpmPayload_t;

STATIC_ASSERT(sizeof(tofuavMspRpmPayload_t) == TOFUAV_MSP_RPM_PAYLOAD_LENGTH,
    tofuav_msp_rpm_size_must_be_33);
STATIC_ASSERT(offsetof(tofuavMspRpmPayload_t, mechanical_rpm) == 9,
    tofuav_msp_rpm_offset_must_be_9);
STATIC_ASSERT(offsetof(tofuavMspRpmPayload_t, age_us) == 25,
    tofuav_msp_age_offset_must_be_25);
