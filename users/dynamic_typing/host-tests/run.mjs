import test, { after } from "node:test";
import assert from "node:assert/strict";
import { readFileSync, mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { pathToFileURL } from "node:url";
import { spawnSync } from "node:child_process";

const hostTests = import.meta.dirname;
const root = resolve(hostTests, "../../..");
const shared = resolve(hostTests, "..");
const k3Keymap = join(root, "keyboards/keychron/k3_version_3/iso/rgb/keymaps/dynamic");
const temporary = mkdtempSync(join(tmpdir(), "keyboard-native-"));
after(() => rmSync(temporary, { recursive: true, force: true }));

const emulator = process.env.DYNAMIC_KEYBOARD_EMULATOR;
const parityOptions = { skip: emulator ? false : "Set DYNAMIC_KEYBOARD_EMULATOR to run emulator parity checks." };
async function loadEmulator() {
  const load = name => import(pathToFileURL(resolve(emulator, name)).href);
  const [{ createModel, parseFrequencyCsv, rankLetters, layout }, generator] = await Promise.all([
    load("engine.mjs"), load("firmware-model.mjs")
  ]);
  const settings = JSON.parse(readFileSync(join(shared, "settings.json"), "utf8"));
  const specifications = [
    ["english_words", "word", /^[a-z]+$/], ["english_1grams", "unigram", /^[a-z]$/],
    ["english_2grams", "bigram", /^[a-z]{2}$/], ["english_3grams", "trigram", /^[a-z]{3}$/]
  ];
  const entries = specifications.map(([name, column, pattern]) =>
    parseFrequencyCsv(readFileSync(join(emulator, `data/corpus/${name}.csv`), "utf8"), column, pattern));
  const model = createModel(...entries,
    JSON.parse(readFileSync(join(emulator, "data/corpus/corrections.json"), "utf8")));
  const expectedMapping = typed => layout(model, settings.rows, typed, settings.fingers, settings.rules,
    { priorities: settings.priorities, pairPenalties: settings.pairPenalties })
    .map((letter, index) => settings.priorities[index] === null ? "." : letter).join("");
  return { settings, model, expectedMapping, rankLetters, ...generator };
}
let emulatorData;
const parityData = () => emulatorData ??= loadEmulator();

function compile(name, sources, extras = []) {
  const executable = join(temporary, name);
  const result = spawnSync("gcc", ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
    "-I", shared, ...extras, ...sources, "-o", executable], { encoding: "utf8" });
  assert.equal(result.status, 0, result.stderr || result.error?.message);
  return executable;
}
test("K3 quick numbers supports tap-to-arm, hold-to-type, cancel, and lock", () => {
  const numbers = compile("quick-numbers", [join(hostTests, "firmware-quick-numbers.c")], ["-I", k3Keymap]);
  const result = spawnSync(numbers, { encoding: "utf8" });
  assert.equal(result.status, 0, result.stderr || result.error?.message);
});

const executable = compile("core", [
  join(hostTests, "firmware-core.c"), join(shared, "dynamic_core.c")
]);
function run(commands) {
  const result = spawnSync(executable, { input: `${commands.join("\n")}\n`, encoding: "utf8", maxBuffer: 16 * 1024 * 1024 });
  assert.equal(result.status, 0, result.stderr || result.error?.message);
  return result.stdout.trimEnd().split("\n");
}
const typed = [
  { char: "d", slot: 2 }, { char: "o", slot: 7 }, { char: "n", slot: 12 },
  { char: "'", slot: 19 }, { char: "t", slot: 14 }, { char: " ", slot: 32 },
  { char: "W", slot: 0 }, { char: "e", slot: 10 }, { char: "-", slot: 255 },
  { char: "r", slot: 11 }, { char: "!", slot: 255 }
];
const feed = ({ char, slot }) => `F ${char.charCodeAt(0)} ${slot}`;

test("native backspace restores the earlier layout across punctuation and word boundaries", () => {
  const forward = run(["R", "M", ...typed.flatMap(entry => [feed(entry), "M"])]);
  assert.notEqual(forward[1], forward[0]);
  const undo = run(["R", ...typed.map(feed), ...typed.flatMap(() => ["U", "M"])]);
  assert.deepEqual(undo, forward.slice(0, -1).reverse());
  assert.deepEqual(run(["R", ...Array(200).fill("F 97 0"), ...Array(129).fill("U"), "M"]),
    [forward[0]]);
});

test("generated compact firmware tables reproduce the frozen settings and corrected model", parityOptions, async () => {
  const { model, settings, compileFirmwareModel, firmwareHeader } = await parityData();
  const data = compileFirmwareModel(model, settings);
  assert.equal(firmwareHeader(data), readFileSync(join(shared, "dynamic_model.h"), "utf8"));
  assert.ok(data.nodeCount < model.prefixes.size / 2);
  assert.ok(data.labels.length < 65535);
});

test("native firmware rankings match the emulator at every corpus prefix and all n-gram contexts", parityOptions, async () => {
  const { model, rankLetters } = await parityData();
  const prefixes = [...new Set([...model.prefixes.keys(), ...model.words.map(([word]) => word),
    ...[..."abcdefghijklmnopqrstuvwxyz"].flatMap(a => [..."abcdefghijklmnopqrstuvwxyz"].map(b => `zzzz${a}${b}`)),
    "", "'", "-", "''", "don't", "well-", "xyzzy", "foo'bar", "a--b", "THE", "we're", "we're'"])];
  const actual = run(prefixes.map(prefix => `P${prefix}`));
  assert.equal(actual.length, prefixes.length);
  for (let index = 0; index < prefixes.length; index++) {
    // The browser normalizes case and boundaries through context().
    const text = prefixes[index];
    const normalized = text.toLowerCase();
    let prefix = "";
    for (const char of normalized) {
      if (/[a-z]/.test(char) || /['-]/.test(char) && /[a-z]$/.test(prefix)) prefix += char;
      else prefix = "";
    }
    assert.equal(actual[index], rankLetters(model, prefix).join(""), text);
  }
});

test("native firmware mappings match every two-key ergonomic history including fixed slots", parityOptions, async () => {
  const { expectedMapping } = await parityData();
  const commands = ["R", "M"], expected = [expectedMapping([])];
  for (let previous = 0; previous < 38; previous++) {
    commands.push("R", `F 116 ${previous}`, "M");
    expected.push(expectedMapping([{ char: "t", slot: previous }]));
    for (let before = 0; before < 38; before++) {
      commands.push("R", `F 116 ${before}`, `F 104 ${previous}`, "M");
      expected.push(expectedMapping([{ char: "t", slot: before }, { char: "h", slot: previous }]));
    }
  }
  assert.deepEqual(run(commands), expected);
});

test("native undo mappings match the emulator across punctuation and boundaries", parityOptions, async () => {
  const { expectedMapping } = await parityData();
  const commands = ["R"], expected = [];
  for (let index = 0; index < typed.length; index++) {
    commands.push(feed(typed[index]), "M");
    expected.push(expectedMapping(typed.slice(0, index + 1).map(entry => ({
      ...entry, ...(entry.slot === 255 ? { slot: undefined } : {})
    }))));
  }
  for (let index = typed.length - 1; index >= 0; index--) {
    commands.push("U", "M");
    expected.push(expectedMapping(typed.slice(0, index).map(entry => ({
      ...entry, ...(entry.slot === 255 ? { slot: undefined } : {})
    }))));
  }
  assert.deepEqual(run(commands), expected);
  assert.deepEqual(run(["R", ...Array(200).fill("F 97 0"), ...Array(129).fill("U"), "M"]),
    [expectedMapping([])]);
});

test("QMK adapter preserves native controls and releases dynamically assigned outputs safely", () => {
  const adapter = compile("adapter", [
    join(hostTests, "firmware-qmk.c"), join(shared, "dynamic_core.c"), join(shared, "dynamic_qmk.c")
  ], ["-I", hostTests, "-I", join(root, "quantum"),
    '-DQMK_KEYBOARD_H="firmware-qmk-stub.h"']);
  const result = spawnSync(adapter, { encoding: "utf8" });
  assert.equal(result.status, 0, result.stderr || result.error?.message);
  assert.match(result.stdout, /QMK adapter passed/);
});
