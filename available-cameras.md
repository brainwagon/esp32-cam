# Available Camera Modules: OV2640 vs OV3660 vs OV5640

All three sensors share the same 24-pin DVP ribbon connector, making them physically
interchangeable on most ESP32-CAM boards (including the XIAO ESP32S3 Sense). However,
they differ significantly in resolution, feature set, and demands on the host
microcontroller.

## Quick Summary

| Feature | OV2640 | OV3660 | OV5640 |
|---|---|---|---|---|
| **Max Resolution** | 1632×1232 (2 MP, UXGA) | 2048×1536 (3 MP, QSXGA) | 2592×1944 (5 MP) |
| **Optical Format** | 1/4″ | 1/5″ | 1/4″ |
| **Pixel Size** | 2.2 μm × 2.2 μm | 1.4 μm × 1.4 μm | 1.4 μm × 1.4 μm |
| **Technology** | OmniPixel2™ | OmniBSI™ | OmniBSI™ |
| **Autofocus** | No (fixed focus) | No (fixed focus) | Yes (most modules) |
| **Max Frame Rate** | UXGA ~15 fps, SVGA ~30 fps, VGA ~60 fps | 720p@30 fps, QSXGA ~15 fps | 1080p@30 fps, 720p@60 fps, 5 MP@15 fps |
| **Output Formats** | YUV(422/420), RGB565/555, GRB422, JPEG | YUV, JPEG, RGB | RGB565/555/444, YUV(422/420), YCbCr422, JPEG |
| **Control Interface** | SCCB (I2C) | SCCB (I2C) | SCCB (I2C) |
| **Data Interface** | DVP (parallel) | DVP (parallel) | DVP (parallel) |
| **Typical FOV** | ~65–70° (varies by lens) | 66–69° (up to 130° on fisheye modules) | 67° (varies by lens) |
| **Power Consumption** | Lowest (~100 mW) | Low (~120 mW) | Higher (~150–180 mW + AF) |

---

## Resolution & Image Quality

### OV2640 (2 MP)
- **Effective pixels:** 1632 × 1232 (UXGA)
- The most widely deployed sensor on ESP32-CAM boards. Mature espressif/arduino
  driver support, well-tested JPEG pipeline.
- JPEG stills at max resolution are ~30–60 KB, making it the easiest on PSRAM
  and fastest for capture + Wi-Fi transfer.
- Image quality is adequate for indoor/outdoor monitoring but noticeably softer
  than the 3 MP and 5 MP sensors.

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

**Verdict:** OV5640 wins on raw resolution, but on the ESP32 the OV2640 and OV3660
often produce more usable real-time results because they generate smaller files that
fit within the constrained memory pipeline. The OV2640 is the safest choice for
streaming; the OV3660 offers a resolution bump without overloading the bus.

---

## Frame Rates

| Resolution | OV2640 | OV3660 | OV5640 |
|---|---|---|---|
| 5 MP (2592×1944) | — | — | ~15 fps |
| QSXGA (2048×1536) | — | ~15 fps | — |
| UXGA / 1080p | UXGA ~15 fps | not officially listed | 1080p@30 fps |
| 720p (1280×720) | ~20 fps | 30 fps | 60 fps |
| VGA (640×480) | ~60 fps | ~30–45 fps | 90 fps |
| QVGA (320×240) | ~90 fps | ~60 fps | 120+ fps |

The OV5640 has a clear edge at every resolution level, supporting higher
frame rates thanks to its more advanced readout architecture. However,
achieving those rates on an ESP32 is limited by PSRAM bandwidth, JPEG
encoding overhead, and Wi-Fi streaming throughput — the sensor itself is
rarely the bottleneck in practice.

---

## Autofocus

**OV2640 & OV3660:** Fixed focus only. The lens is glued at a set distance
(typically ~1 m to infinity). Objects closer than ~30 cm are blurry.

**OV5640:** Most modules include an integrated voice-coil motor (VCM) for
autofocus. The host can control focus via I²C (writing to the VCM driver).
This allows sharp captures from ~5 cm to infinity. The AF mechanism draws
extra current during actuation (~100 mA peak).

Autofocus is the single biggest practical differentiator. If your project
needs to read barcodes, capture documents, or visually inspect objects at
varying distances, the OV5640 is the right choice.

---

## Sensor Size & Low-Light Performance

- **OV2640:** 1/4″ optical format with large 2.2 μm pixels — the largest
  pixels of the three. This gives it the best per-pixel light collection,
  resulting in good low-light performance despite the older OmniPixel2
  architecture. The trade-off is lower resolution.
- **OV3660:** 1/5″ optical format — smaller photosensitive area, so each
  pixel receives less light. Noise is higher in dim conditions.
- **OV5640:** 1/4″ optical format — ~56% larger area than the OV3660. With
  the same 1.4 μm pixel pitch, it collects more total light, producing
  cleaner images at twilight or in indoor lighting.

The OV3660 and OV5640 use OmniBSI backside-illumination technology, which
helps but does not close the gap caused by the size difference. The OV2640's
older OmniPixel2 is front-illuminated, but its larger 2.2 μm pixels compensate
significantly.

**Verdict:** OV2640 has the best per-pixel sensitivity (largest pixels);
OV5640 has the best total light capture (largest area + modern BSI).
OV3660 is the weakest in low light.

---

## Memory & CPU Demands on the ESP32

This matters a lot in practice:

| Concern | OV2640 | OV3660 | OV5640 |
|---|---|---|---|---|
| **PSRAM needed** | 2–4 MB sufficient | 4 MB sufficient | 8 MB recommended |
| **JPEG still size (max res)** | ~30–60 KB | ~50–100 KB | ~150–300 KB |
| **Wi-Fi streaming load** | Lowest | Lower | Higher — bigger frames mean more bytes on the air |
| **Frame buffer count** | Can use 2 buffers | Can use 2 buffers | Often limited to 1 buffer at 5 MP |

On the XIAO ESP32S3 Sense (8 MB PSRAM) the OV5640 is usable but you will
notice longer capture latency and lower net streaming frame rates compared
to the OV3660 or OV2640. The OV2640 is the lightest on system resources,
making it the best choice for smooth streaming or when running concurrent
tasks (web UI, temperature polling, SD card writes, etc.). The OV3660
strikes a good middle ground — higher resolution than the OV2640 without
the overhead of the OV5640.

---

## ESP32 Compatibility Table

| Board | OV2640 | OV3660 | OV5640 |
|---|---|---|---|
| AI-Thinker ESP32-CAM (4 MB PSRAM) | ✅ Excellent | ✅ Good | ⚠️ Works but memory tight |
| XIAO ESP32S3 Sense (8 MB PSRAM) | ✅ Excellent | ✅ Excellent | ✅ Good |
| M5Stack Timer Cam (8 MB PSRAM) | ✅ Excellent | ✅ Excellent | ✅ Good |
| Freenove ESP32-S3 (8 MB PSRAM) | ✅ Excellent | ✅ Excellent | ✅ Good |
| Waveshare ESP32-S3-CAM | ✅ Excellent | ✅ Excellent | ✅ Good |
| Any board with <4 MB PSRAM | ✅ Usable at VGA | ✅ Usable at VGA | ❌ Not recommended |

> All boards listed use the standard 24-pin DVP connector, so physical
> swapping is straightforward.

---

## Power Consumption (Typical)

| State | OV2640 | OV3660 | OV5640 |
|---|---|---|---|
| Active (streaming) | ~100 mW | ~110–130 mW | ~150–180 mW |
| Autofocus actuation | N/A | N/A | +100 mA burst |
| Standby / power-down | ~150 μW | ~200 μW | ~300 μW |

The OV5640 draws more power in every state, and the AF mechanism adds
noticeable current spikes during actuation. The OV2640 is the most frugal
overall. For battery-powered projects the OV2640 or OV3660 are better
choices.

---
## Which One Should You Choose?

**Choose OV2640 (2 MP) if:**

- You want the most mature, well-tested ESP32 camera experience.
- Smooth video streaming is your top priority.
- You have limited PSRAM (≤4 MB) or want maximum headroom for other tasks.
- Lowest power consumption is important (battery-powered).
- You don't need high-resolution stills.

**Choose OV3660 (3 MP) if:**

- You are streaming video over Wi-Fi and want a resolution bump over the OV2640.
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
- You want the headroom to crop into high-resolution captures.

---

## References

- OmniVision OV2640 product brief (1/4″ 2 MP UXGA, OmniPixel2)
- OmniVision OV3660 product brief (1/5″ 3 MP QSXGA, OmniBSI)
- OmniVision OV5640 product brief (1/4″ 5 MP, OmniBSI, integrated AF)
- [ESP32 Camera Modules Compared](https://www.espboards.dev/blog/esp32-camera-modules-compared/)
- Arducam OV5640 module documentation