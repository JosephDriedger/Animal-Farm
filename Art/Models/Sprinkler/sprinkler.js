// Writes a low-poly impact sprinkler as OBJ (Y up, centimetres). Parts are grouped by material.
const fs = require("fs");
const out = process.argv[2];
const V = [], F = {};
const add = (mat, verts, faces) => {
  const base = V.length;
  verts.forEach(v => V.push(v));
  (F[mat] = F[mat] || []).push(...faces.map(f => f.map(i => i + base + 1)));
};
// Rotate a point (x, y up, z) about Z (tilts toward +x), then translate.
const place = (p, tilt, at) => {
  const c = Math.cos(tilt), s = Math.sin(tilt);
  return [p[0] * c - p[1] * s + at[0], p[0] * s + p[1] * c + at[1], p[2] + at[2]];
};
const box = (mat, sx, sy, sz, at = [0, 0, 0], tilt = 0) => {
  const h = [sx / 2, sy / 2, sz / 2];
  const v = [];
  for (const x of [-1, 1]) for (const y of [-1, 1]) for (const z of [-1, 1]) v.push(place([x * h[0], y * h[1], z * h[2]], tilt, at));
  add(mat, v, [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]]);
};
// A cylinder standing along Y from y0 to y1.
const cyl = (mat, r, y0, y1, n = 10, at = [0, 0, 0]) => {
  const v = [];
  for (let i = 0; i < n; i++) {
    const a = (i / n) * Math.PI * 2;
    v.push([Math.cos(a) * r + at[0], y0, Math.sin(a) * r + at[2]]);
    v.push([Math.cos(a) * r + at[0], y1, Math.sin(a) * r + at[2]]);
  }
  const f = [];
  for (let i = 0; i < n; i++) { const j = (i + 1) % n; f.push([i * 2, i * 2 + 1, j * 2 + 1, j * 2]); }
  f.push([...Array(n).keys()].map(i => i * 2));
  f.push([...Array(n).keys()].map(i => i * 2 + 1).reverse());
  add(mat, v, f);
};
box("Brown", 24, 14, 24, [0, 7, 0]);            // wooden stake block
box("DarkBrown", 30, 3, 30, [0, 1.5, 0]);       // its foot board
cyl("DarkGrey", 6.5, 14, 21);                    // lower coupling
cyl("Grey", 4, 21, 74);                        // riser pipe
cyl("DarkGrey", 6.5, 69, 76);                    // upper coupling
cyl("DarkGrey", 8.5, 76, 87, 12);                  // head
cyl("Black", 3, 87, 93);                         // pivot cap
const tilt = 0.45;
box("Grey", 32, 5.5, 5.5, [18, 85, 0], tilt);    // nozzle arm, angled up
box("DarkGrey", 7, 7, 7, [33, 92, 0], tilt);   // nozzle tip
box("Black", 4, 11, 9, [28, 98, 0], 0);           // deflector paddle
box("Grey", 4.5, 13, 4.5, [-9, 93, 0], -0.3);        // counterweight spring arm
let s = "# Impact sprinkler, generated for Animal Farm\no Sprinkler\n";
// Turned about X so up is the file's Z, which is how Unreal reads OBJ.
V.forEach(v => s += `v ${[v[0], -v[2], v[1]].map(n => n.toFixed(3)).join(" ")}\n`);
for (const m in F) { s += `usemtl ${m}\ns off\n`; F[m].forEach(f => s += `f ${f.join(" ")}\n`); }
fs.writeFileSync(out, s);
console.log(`${V.length} verts, ${Object.values(F).flat().length} faces`);
