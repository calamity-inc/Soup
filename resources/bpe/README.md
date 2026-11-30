To export an encoding from js-tiktoken:
```js
const { Tiktoken } = require("js-tiktoken");
const o200k_base = require("js-tiktoken/ranks/o200k_base");
const fs = require("node:fs");

const enc = new Tiktoken(o200k_base);

const bytes = [];
const u32_le = i => {
	bytes.push(i & 0xff);
	bytes.push((i >> 8) & 0xff);
	bytes.push((i >> 16) & 0xff);
	bytes.push((i >> 24) & 0xff);
};
const patStrUtf8 = enc.textEncoder.encode(enc.patStr);
u32_le(patStrUtf8.length);
bytes.push(...patStrUtf8);
for (const [k, v] of enc.textMap) {
	u32_le(k);
	console.assert(v.length < 256);
	bytes.push(v.length);
	bytes.push(...v);
}
console.log(bytes.length);
fs.writeFileSync("o200k_base.bin", new Uint8Array(bytes));
```
