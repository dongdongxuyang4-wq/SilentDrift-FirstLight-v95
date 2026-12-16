const fs = require('node:fs');
const path = require('node:path');

const [folder, target, expected = '24', rate = '24'] = process.argv.slice(2);
if (!folder || !target) throw new Error('Directory of numbered PNG frames and destination are required');
const frameCount = Number(expected);
const frameRate = Number(rate);
if (!Number.isInteger(frameCount) || frameCount < 2 || frameCount > 300 ||
    !Number.isInteger(frameRate) || frameRate < 1 || frameRate > 60) {
  throw new Error('Expected a frame count between 2 and 300 and a frame rate between 1 and 60');
}
const names = fs.readdirSync(folder).filter(name => /^frame-\d{3}\.png$/.test(name)).sort();
if (names.length !== frameCount) throw new Error('Unexpected frame count for the game capture');

const crcTable = Array.from({length: 256}, (_, number) => {
  let crc = number;
  for (let bit = 0; bit < 8; bit++) crc = crc & 1 ? 0xedb88320 ^ (crc >>> 1) : crc >>> 1;
  return crc >>> 0;
});
const signature = Buffer.from([137,80,78,71,13,10,26,10]);
function chunk(type, bytes) {
  const entry = Buffer.alloc(12 + bytes.length);
  entry.writeUInt32BE(bytes.length);
  entry.write(type, 4, 'ascii');
  bytes.copy(entry, 8);
  let crc = 0xffffffff;
  for (const value of entry.subarray(4, 8 + bytes.length)) crc = crcTable[(crc ^ value) & 255] ^ (crc >>> 8);
  entry.writeUInt32BE((crc ^ 0xffffffff) >>> 0, 8 + bytes.length);
  return entry;
}
function readFrame(name) {
  const png = fs.readFileSync(path.join(folder, name));
  if (!png.subarray(0, 8).equals(signature)) throw new Error('Invalid capture');
  const parts = [];
  for (let offset = 8; offset + 12 <= png.length;) {
    const size = png.readUInt32BE(offset);
    const tag = png.toString('ascii', offset + 4, offset + 8);
    parts.push({ tag, data: png.subarray(offset + 8, offset + 8 + size) });
    offset += size + 12;
  }
  return parts;
}

const first = readFrame(names[0]);
const header = first.find(part => part.tag === 'IHDR').data;
const control = Buffer.alloc(8);
control.writeUInt32BE(names.length);
const output = [signature, chunk('IHDR', header), chunk('acTL', control)];
for (const item of first.slice(1)) {
  if (item.tag === 'IDAT') break;
  output.push(chunk(item.tag, item.data));
}
let sequence = 0;
for (const [index, name] of names.entries()) {
  const parts = index === 0 ? first : readFrame(name);
  if (!parts.find(part => part.tag === 'IHDR').data.equals(header)) throw new Error('Capture size or format changed');
  const frame = Buffer.alloc(26);
  frame.writeUInt32BE(sequence++);
  header.copy(frame, 4, 0, 8);
  frame.writeUInt16BE(1, 20);
  frame.writeUInt16BE(frameRate, 22);
  output.push(chunk('fcTL', frame));
  for (const part of parts.filter(entry => entry.tag === 'IDAT')) {
    if (index === 0) {
      output.push(chunk('IDAT', part.data));
    } else {
      const payload = Buffer.alloc(4 + part.data.length);
      payload.writeUInt32BE(sequence++);
      part.data.copy(payload, 4);
      output.push(chunk('fdAT', payload));
    }
  }
}
output.push(chunk('IEND', Buffer.alloc(0)));
fs.writeFileSync(target, Buffer.concat(output));
