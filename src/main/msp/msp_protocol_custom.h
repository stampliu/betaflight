/*
 * Custom MSP Protocol Extensions for ToFUAV
 *
 * This file defines custom MSP commands for direct setpoint rate control,
 * allowing AI/autonomous systems to bypass the RC rates curve.
 *
 * Copyright (c) 2025 ToFUAV Project
 */

#pragma once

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
