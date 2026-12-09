#!/usr/bin/env node
// UXUI-Extreme: reproducible source generation, never installation.
import {readFile, writeFile, mkdir} from "node:fs/promises";
import path from "node:path";
import {fileURLToPath} from "node:url";
import {createHash} from "node:crypto";
import {buildFiles} from "./extreme_skins_core.mjs";

const root = fileURLToPath(new URL("../", import.meta.url));
const args = process.argv.slice(2);
let outputRoot = path.join(root, "Src/Skins/Extreme/generated");
let catalogPath = path.join(root, "Src/Skins/Extreme/catalog.json");
let check = false;
for (let i = 0; i < args.length; i++) {
  if (args[i] === "--check") check = true;
  else if (args[i] === "--output-root" && args[i + 1]) outputRoot = path.resolve(args[++i]);
  else if (args[i] === "--catalog" && args[i + 1]) catalogPath = path.resolve(args[++i]);
  else throw new Error("Usage: node tools/generate_extreme_skins.mjs [--check] [--catalog path] [--output-root path]");
}
const catalog = JSON.parse(await readFile(catalogPath, "utf8"));
const generated = buildFiles(catalog);
const inventory = {schemaVersion:1, files:Object.entries(generated).map(([name, content]) => ({
  path:name, bytes:Buffer.byteLength(content),
  sha256:createHash("sha256").update(content).digest("hex")
}))};
generated["generated-hashes.json"] = JSON.stringify(inventory, null, 2) + "\n";
const mismatches = [];
for (const [name, content] of Object.entries(generated)) {
  const destination = path.join(outputRoot, ...name.split("/"));
  if (check) {
    let existing;
    try { existing = await readFile(destination); } catch { mismatches.push(name); continue; }
    if (!existing.equals(Buffer.from(content))) mismatches.push(name);
  } else {
    await mkdir(path.dirname(destination), {recursive:true});
    await writeFile(destination, content);
  }
}
if (mismatches.length) {
  console.error("Generated skin resources differ:\n" + mismatches.join("\n"));
  process.exitCode = 1;
} else {
  console.log((check ? "Verified " : "Generated ") + Object.keys(generated).length + " native skin source resources.");
}
