[Overview](_OVERVIEW.md)

## REST API Endpoint: `api/status`

`GET http://IP-ADDRESS/api/status`

State of the main process (used by the cycle display of the WebUI).

```json
{"api_name":"status:v1","state":"Idle - Waiting For Autostart","stateCode":7,"stateSeconds":42,"cycle":842,
 "autoStart":true,"running":false,"cycleStart":"ready","processInterval":5,"processTime":12,"uptime":123456,"error":0}
```

| Field | Description |
|---|---|
| `state` | Process state as text |
| `stateCode` | 0 init delayed, 1 init, 2 setup mode, 3 idle (manual), 4 image processing, 5 publish data, 6 additional tasks, 7 idle (automatic) |
| `stateSeconds` | Seconds since the state was entered |
| `cycle` | Number of the current / last cycle |
| `running` | A cycle is being processed |
| `cycleStart` | `ready` (a start triggers a cycle right away), `queued` (a start is executed after the running cycle), `unavailable` |
| `error` | 0 none, -1 / -2 error (in a row), 1 / 2 deviation (in a row) |
| `nextRunSeconds` | Seconds until the next automatic cycle, `-1` if the process is not waiting for one (running, manual mode) |
| `paused` | The countdown to the next automatic cycle is paused (see [cycle](cycle.md)). Reset by a reboot |
| `lastSuccessSeconds` | Seconds since the last cycle without error or deviation, `-1` if there was none since boot |
| `lastSuccess` | Local time of that cycle (`2026-11-07T10:04:12+0100`), empty if there was none |
| `roiCache.rois` | ROIs looked at in the last completed cycle by processing with an active ROI cache |
| `roiCache.hits` | Of these, the ROIs answered from the cache (the network did not run) |
| `roiCache.savedMs` | Estimated time the cache saved in that cycle [ms]: reused ROIs times the measured duration of a real network run (plus the tensor allocation when all ROIs were reused) |
| `psram.free` | Free PSRAM [byte] |
| `psram.largestFreeBlock` | Largest contiguous free PSRAM block [byte]. The image buffers need about 0.9 MB in one piece: a small value with much free memory means fragmentation |
| `psram.failedCycles` | Failed cycles in a row with a too small block. After 3 the device restarts itself (self-heal, not within the first 5 minutes after boot) |
| `psram.largestAtCycleEnd` | Largest contiguous free PSRAM block at the end of the last completed cycle [byte] |
| `psram.largestMin` | Smallest value of it since boot [byte], `0` before the first cycle ends |
| `psram.lastShrink` | Last cycle in which the largest block shrank by 100 KB or more compared to the cycle before: `cycle` (`0` = never since boot), `from`, `to` [byte], `uptime` [s]. Finds the moment fragmentation starts |
