// Join the detector build and ESP-SDR into one image written at address 0.
// usage: node merge.mjs <arduino build folder>   (copy boot_app0.bin from the Arduino core's tools/partitions into that folder first)
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
const here = new URL(".", import.meta.url), b = process.argv[2];
const parts = [[0, `${b}/station.ino.bootloader.bin`], [0x8000, `${b}/station.ino.partitions.bin`], [0xe000, `${b}/boot_app0.bin`],
  [0x10000, `${b}/station.ino.bin`], [0x310000, new URL("esp-sdr/esp_sdr-1e8715f-esp32s3.bin", here)]].map(([at, f]) => [at, readFileSync(f), f]);
const last = parts.at(-1), img = Buffer.alloc(Math.ceil((last[0] + last[1].length) / 4096) * 4096, 0xff);
let end = 0;
for (const [at, d, f] of parts) { if (at < end) throw new Error(`${f} overlaps the part before it`); d.copy(img, at); end = at + d.length; }
mkdirSync(new URL("dist/", here), { recursive: true });
writeFileSync(new URL("dist/spectrum-station-esp32s3.bin", here), img);
console.log("spectrum-station-esp32s3.bin", img.length);
