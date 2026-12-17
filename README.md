# SLAB-9  —  Mastering Console VST3
**by NONGNINE**

ปลั๊กอินมาสเตอร์ริ่งสำหรับเพลง Beat ฟีลคอนโซลเก่า (แนว SSL / Waves / Ozone) UI ภาษาอังกฤษล้วน

## สัญญาณไหลยังไง

```
INPUT → TONE (Low / Mid / Mid Freq / High)
      → GLUE COMPRESSOR (Threshold / Ratio / Attack / Release / Mix)
      → WIDTH (M/S)
      → [2x oversampling]  HEAT (saturation) → MAXIMIZER (Push / Ceiling)
      → OUTPUT
```

| Section | ทำอะไร |
|---|---|
| TONE | Low shelf 100 Hz, Mid bell (200 Hz – 6 kHz), High shelf 9 kHz |
| GLUE COMPRESSOR | คอมเพรสเซอร์บัสแบบ stereo-linked, soft knee, sidechain HPF 100 Hz (808 ไม่ดึงทั้งมิกซ์), Mix = parallel |
| COLOR | HEAT = ซาทูเรชันแบบหลอด, WIDTH = 0% (mono) ถึง 200% |
| MAXIMIZER | PUSH = ดันความดัง (สูงสุด +10 dB), CEILING = เพดานซอฟต์ลิมิต |
| OUTPUT | เกนสุดท้าย + มิเตอร์ |

มี **15 Presets**: INIT FLAT, 808 KNOCK, TRAP HEAT, DRILL GLUE, BOOM BAP DUST, PHONK CRUSH, LO-FI TAPE, MELODIC WIDE, CLUB LOUD, VOCAL ON BEAT, SOFT GLUE, AIR AND SPARKLE, WARM VINTAGE BUS, MONO PUNCH, SMASH 9
(แก้ค่า/เพิ่ม preset ได้ที่ `Source/Presets.h`)

## วิธีเอาไปใช้ (ง่ายสุด ไม่ต้องลงโปรแกรมอะไร)

1. สร้าง repo ใหม่บน GitHub (ฟรี) แล้วอัปโหลดทุกไฟล์ในโฟลเดอร์นี้ขึ้นไป (รวมโฟลเดอร์ `.github`)
2. ไปแท็บ **Actions** → รอ workflow "Build SLAB-9" รันเสร็จ (ประมาณ 10–15 นาที)
3. กดเข้า run ล่าสุด → ดาวน์โหลด **SLAB-9-Windows-VST3** (หรือ macOS)
4. แตก zip แล้วเอาโฟลเดอร์ `SLAB-9.vst3` ไปวางที่
   - Windows: `C:\Program Files\Common Files\VST3\`
   - macOS: `/Library/Audio/Plug-Ins/VST3/`
5. เปิด DAW → Rescan plugins → หา **SLAB-9** (ผู้ผลิต NONGNINE)

## Build เองในเครื่อง

ต้องมี CMake 3.22+ และคอมไพเลอร์ (Visual Studio 2022 / Xcode)

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

ไฟล์ออกที่ `build/SLAB9_artefacts/Release/VST3/SLAB-9.vst3` (และมี Standalone app ให้ลองเล่นด้วย)

## หมายเหตุ

- ปลั๊กอินมี latency เล็กน้อยจาก oversampling (DAW ชดเชยให้อัตโนมัติ)
- ฟอนต์: Bebas Neue + Barlow Condensed (SIL Open Font License) ฝังอยู่ในปลั๊กอินแล้ว
- JUCE ใช้ลิขสิทธิ์ GPLv3 / เชิงพาณิชย์ — ถ้าจะขายปลั๊กอิน ต้องมี JUCE license ที่เหมาะสม
