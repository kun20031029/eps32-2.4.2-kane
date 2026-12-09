# [OPEN] kane-no-dialogue

## Summary
- Symptom: Device on `COM20` boots after flashing, but cannot enter normal dialogue flow and appears not to connect.
- Goal: Determine whether the failure is in network connection, activation/handshake, audio pipeline, or board-specific startup state.

## Hypotheses
1. Network transport is up, but activation or server handshake fails, so dialogue never becomes available.
2. Wi-Fi or dual-network state does not reach a true connected state on `esp32s3-kane`.
3. Audio input/output initialization fails and blocks normal dialogue readiness.
4. A board-specific config/state mismatch keeps the app in an initialization or waiting state.

## Evidence Log
- Runtime serial log from `COM20` shows repeated OTA hostname resolution failures:
  - `esp-tls: couldn't get hostname for :api.tenclass.net: getaddrinfo() returns 202`
  - `Ota: Failed to open HTTP connection, code=0x8001`
  - `Application: Alert [cloud_off] ... 检查新版本失败，将在 10/20/40 秒后重试`
- No evidence of reboot loop in current run; the device remains alive and continues retries.
- Audio codec initializes successfully after OTA failure, so audio init is not the primary blocker.

## Next Steps
1. Implement a minimal fallback so OTA/version check failure does not block startup when cached protocol settings exist.
2. Prefer cached websocket or MQTT settings if fresh OTA config is unavailable.
3. Rebuild, flash, and verify with `COM20` runtime logs.
