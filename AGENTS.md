# ToFUAV Betaflight

Keep firmware changes on the fork's `tofuav` branch. Use [the target and protocol guide](tofuav/README.md)
for host tests and a local firmware build. Keep the official upstream separate.
Preserve physical RC authorization, the 100 ms setpoint timeout and the one-shot
telemetry semantics. A host build does not authorize flashing, arming or flight.
