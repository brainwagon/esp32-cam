# Available Camera Modules: OV3660 vs OV5640

Both sensors are popular choices for ESP32-based camera projects and share the same
24-pin DVP ribbon connector, making them physically interchangeable on most
ESP32-CAM boards (including the XIAO ESP32S3 Sense). However, they differ
significantly in capability and demands on the host microcontroller.

## Quick Summary

| Feature | OV3660 | OV5640 |
|---|---|---|
| **Max Resolution** | 2048×1536 (3 MP, QSXGA) | 2592×1944 (5 MP) |
| **Optical Format** | 1/5″ | 1/4″ |
| **Pixel Size** | 1.4 μm × 1.4 μm | 1.4 μm × 1.4 μm |
| **Technology** | OmniBSI™ | OmniBSI™ |
| **Autofocus** | No (fixed focus) | Yes (most modules) |
| **Max Frame Rate** | 720p@30 fps, QSXGA ~15 fps | 1080p@30 fps, 720p@60 fps, 5 MP@15 fps |
| **Output Formats** | YUV, JPEG, RGB | RGB565/555/444, YUV(422/420), YCbCr422, JPEG |
| **Control Interface** | SCCB (I2C) | SCCB (I2C) |
| **Data Interface** | DVP (parallel) | DVP (parallel) |
| **Typical FOV** | 66–69° (up to 130° on fisheye modules) | 67° (varies by lens) |
| **Power Consumption** | Lower | Higher (AF mechanism) |

---

## Resolution & Image Quality

### OV3660 (3 MP)
- **Effective pixels:** 2048 × 1536
- Stills are suitable for webcam-style monitoring, QR/barcode scanning, and
  low-resolution machine vision.
- At 3 MP the JPEG file size is modest, which is important on ESP32-class
  hardware with limited PSRAM.

### OV5640 (5 MP)
- **Effective pixels:** 2592 × 1944
- Delivers noticeably sharper stills when lighting is good. Useful for
  document scanning, higher-quality snapshots, and applications that need to
  crop into a captured frame.
- JPEG files are significantly larger — expect 150–300 KB per still at
  moderate quality, which can overwhelm an ESP32's PSRAM or cause longer
  capture times.

**Verdict:** OV5640 wins on raw resolution, but on the ESP32 the OV3660
often produces more usable results because it generates smaller files that
fit within the constrained memory pipeline.

---

## Frame Rates

| Resolution | OV3660 | OV5640 |
|---|---|---|
| 5 MP (2592×1944) | — | ~15 fps |
| QSXGA (2048×1536) | ~15 fps | — |
| 1080p (1920×1080) | not officially listed | 30 fps |
| 720p (1280×720) | 30 fps | 60 fps |
| VGA (640×480) | ~30–45 fps | 90 fps |
| QVGA (320×240) | ~60 fps | 120+ fps |

The OV5640 has a clear edge at every resolution level, supporting higher
frame rates thanks to its more advanced readout architecture. However,
achieving those rates on an ESP32 is limited by PSRAM bandwidth, JPEG
encoding overhead, and Wi-Fi streaming throughput — the sensor itself is
rarely the bottleneck in practice.

---

## Autofocus

**OV3660:** Fixed focus only. The lens is glued at a set distance (typically
~1 m to infinity). Objects closer than ~30 cm are blurry.

**OV5640:** Most modules include an integrated voice-coil motor (VCM) for
autofocus. The host can control focus via I²C (writing to the VCM driver).
This allows sharp captures from ~5 cm to infinity. The AF mechanism draws
extra current during actuation (~100 mA peak).

Autofocus is the single biggest practical differentiator. If your project
needs to read barcodes, capture documents, or visually inspect objects at
varying distances, the OV5640 is the right choice.

---

## Sensor Size & Low-Light Performance

- **OV3660:** 1/5″ optical format — smaller photosensitive area, so each
  pixel receives less light. Noise is higher in dim conditions.
- **OV5640:** 1/4″ optical format — ~56% larger area. With the same 1.4 μm
  pixel pitch, it collects more total light, producing cleaner images at
  twilight or in indoor lighting.

Both sensors use OmniBSI backside-illumination technology, which helps but
does not close the gap caused by the size difference.

**Verdict:** OV5640 has better low-light performance.

---

## Memory & CPU Demands on the ESP32

This matters a lot in practice:

| Concern | OV3660 | OV5640 |
|---|---|---|
| **PSRAM needed** | 4 MB sufficient | 8 MB recommended |
| **JPEG still size (max res)** | ~50–100 KB | ~150–300 KB |
| **Wi-Fi streaming load** | Lower | Higher — bigger frames mean more bytes on the air |
| **Frame buffer count** | Can use 2 buffers | Often limited to 1 buffer at 5 MP |

On the XIAO ESP32S3 Sense (8 MB PSRAM) the OV5640 is usable but you will
notice longer capture latency and lower net streaming frame rates compared
to the OV3660. The OV3660 is more forgiving and leaves headroom for
additional tasks (serving a web UI, temperature polling, SD card writes,
etc.).

---

## ESP32 Compatibility Table

| Board | OV3660 | OV5640 |
|---|---|---|
| AI-Thinker ESP32-CAM (4 MB PSRAM) | ✅ Good | ⚠️ Works but memory tight |
| XIAO ESP32S3 Sense (8 MB PSRAM) | ✅ Excellent | ✅ Good |
| M5Stack Timer Cam (8 MB PSRAM) | ✅ Excellent | ✅ Good |
| Freenove ESP32-S3 (8 MB PSRAM) | ✅ Excellent | ✅ Good |
| Waveshare ESP32-S3-CAM | ✅ Excellent | ✅ Good |
| Any board with <4 MB PSRAM | ✅ Usable at VGA | ❌ Not recommended |

> All boards listed use the standard 24-pin DVP connector, so physical
> swapping is straightforward.

---

## Power Consumption (Typical)

| State | OV3660 | OV5640 |
|---|---|---|
| Active (streaming) | ~110–130 mW | ~150–180 mW |
| Autofocus actuation | N/A | +100 mA burst |
| Standby / power-down | ~200 μW | ~300 μW |

The OV5640 draws more power in every state, and the AF mechanism adds
noticeable current spikes during actuation. For battery-powered projects
the OV3660 is more economical.

---

## Which One Should You Choose?

**Choose OV3660 (3 MP) if:**

- You are streaming video over Wi-Fi and want smooth frame rates.
- Your subject is at a fixed distance (e.g., a room monitor).
- You have limited PSRAM (<4 MB) or want to leave headroom for other tasks.
- Power consumption matters (battery-powered deployment).
- You just need "good enough" image quality for monitoring.

**Choose OV5640 (5 MP) if:**

- You need autofocus (variable-distance subjects, barcodes, documents).
- Still-image quality matters more than streaming frame rate.
- You have adequate PSRAM (≥8 MB) and are willing to tune JPEG quality.
- Low-light conditions are common.
- You want the headroom to crop into high-resolution captures.

---

## References

- OmniVision OV3660 product brief (1/5″ 3 MP QSXGA, OmniBSI)
- OmniVision OV5640 product brief (1/4″ 5 MP, OmniBSI, integrated AF)
- [ESP32 Camera Modules Compared](https://www.espboards.dev/blog/esp32-camera-modules-compared/)
- Arducam OV5640 module documentation