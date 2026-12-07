// .opencode/plugins/cloud-reviewers.js — add the optional cloud reviewers when enabled.
//
// The agents in .opencode/optional-agents/ (reviewer-claude, reviewer-deepseek)
// use cloud models billed in API credits, so they are off by default. This
// plugin adds them only when OBSIDIAN_CLOUD_REVIEWERS=1 is set in
// ~/.config/litellm/obsidian.env (or the file named by OBSIDIAN_ENV_FILE).
// A plugin is used because OpenCode reads it however it is started
// (tools/start-opencode.sh, Orca, a plain `opencode`), while environment variables
// only reach OpenCode when the launcher sets them.
//
// Only the OBSIDIAN_CLOUD_REVIEWERS line of that file is read; nothing from it
// is logged.

import { readFileSync, readdirSync } from "node:fs";
import { homedir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const OPTIONAL_DIR = fileURLToPath(new URL("../optional-agents/", import.meta.url));

// ─── Setting ───

function cloudReviewersEnabled() {
  const file = process.env.OBSIDIAN_ENV_FILE || join(homedir(), ".config/litellm/obsidian.env");
  let text = "";
  try {
    text = readFileSync(file, "utf8");
  } catch {
    return false; // no file: off
  }
  let value = "0";
  for (const line of text.split(/\r?\n/)) {
    const m = line.match(/^\s*(?:export\s+)?OBSIDIAN_CLOUD_REVIEWERS\s*=\s*["']?([^"'\s#]*)/);
    if (m) value = m[1];
  }
  return value === "1";
}

// ─── Agent files ───

// Parses the front matter subset used in .opencode/agents/*.md:
// `key: value` lines and a `permissions:` list of `- { action: a, resource: "r", effect: e }`.
function parseAgentFile(text) {
  const m = text.match(/^---\r?\n([\s\S]*?)\r?\n---\r?\n?([\s\S]*)$/);
  if (!m) return null;
  const agent = { permissions: [], system: m[2].trim() };
  for (const line of m[1].split(/\r?\n/)) {
    const perm = line.match(/^\s*-\s*\{(.*)\}\s*$/);
    if (perm) {
      const rule = {};
      for (const part of perm[1].matchAll(/(\w+)\s*:\s*("([^"]*)"|[^,]+)/g)) {
        rule[part[1]] = (part[3] !== undefined ? part[3] : part[2]).trim();
      }
      agent.permissions.push({ action: rule.action, resource: rule.resource, effect: rule.effect });
      continue;
    }
    const kv = line.match(/^(\w+):\s*(.*)$/);
    if (!kv || kv[1] === "permissions") continue;
    agent[kv[1]] = kv[2].trim().replace(/^"(.*)"$/, "$1");
  }
  return agent;
}

function optionalAgents() {
  const out = [];
  for (const name of readdirSync(OPTIONAL_DIR).sort()) {
    if (!name.endsWith(".md")) continue;
    const agent = parseAgentFile(readFileSync(join(OPTIONAL_DIR, name), "utf8"));
    if (agent) out.push({ name: name.slice(0, -3), ...agent });
  }
  return out;
}

// ─── Plugin ───

async function setup(ctx) {
  if (!cloudReviewersEnabled()) return;
  const agents = optionalAgents();
  await ctx.agent.transform((registry) => {
    for (const a of agents) {
      registry.update(a.name, (draft) => {
        draft.description = a.description;
        draft.mode = a.mode || "subagent";
        draft.system = a.system;
        if (a.steps) draft.steps = Number(a.steps);
        if (a.model) {
          const slash = a.model.indexOf("/");
          draft.model = { providerID: a.model.slice(0, slash), id: a.model.slice(slash + 1) };
        }
        // OpenCode appends the shared opencode.json rules after these, so a
        // shared rule (e.g. `shell * ask`) can outrank one of the agent's own;
        // the agent's edit and subagent denies are never overridden.
        draft.permissions = [...(draft.permissions || []), ...a.permissions];
      });
    }
  });
}

export default { id: "obsidian-cloud-reviewers", setup };
