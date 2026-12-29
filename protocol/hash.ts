import { createHash } from "node:crypto";
import fs from "node:fs";
import path from "node:path";

export const PROTOCOL_MANIFEST_NAME = "manifest.json";

const SKIP = new Set([
  PROTOCOL_MANIFEST_NAME,
  "protocol.lock",
  "bridge-events.json",
  "BridgeProtocol.h",
]);

const walk = (dir: string, prefix = ""): string[] => {
  const entries = fs.readdirSync(dir, { withFileTypes: true });
  const files: string[] = [];
  for (const entry of entries) {
    const rel = prefix ? `${prefix}/${entry.name}` : entry.name;
    if (SKIP.has(entry.name)) continue;
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) files.push(...walk(full, rel));
    else files.push(rel.replaceAll("\\", "/"));
  }
  return files.sort();
};

const hashBody = (body: Buffer): Buffer => {
  if (body.includes(0)) return body;
  return Buffer.from(body.toString("utf8").replace(/\r\n/g, "\n"), "utf8");
};

export const hashProtocolTree = (
  root: string
): { files: Record<string, string>; hash: string } => {
  const files: Record<string, string> = {};
  const digest = createHash("sha256");
  for (const rel of walk(root)) {
    const body = hashBody(fs.readFileSync(path.join(root, rel)));
    const fileHash = createHash("sha256").update(body).digest("hex");
    files[rel] = fileHash;
    digest.update(rel);
    digest.update("\0");
    digest.update(fileHash);
    digest.update("\0");
  }
  return { files, hash: digest.digest("hex") };
};
