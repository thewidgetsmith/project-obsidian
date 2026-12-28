# Spec Delta

## ADDED Requirements

### Requirement: Web page tests

With the xiao board selected, `tools/run-checks.sh` SHALL run a `test:web`
step. The step SHALL run `node --check` on every `firmware/xiao/web/*.js`,
then the `node:test` tests in `firmware/xiao/test-web/*.test.mjs` with line
coverage, and SHALL fail when a test fails or when any page script other than
`main.js` has less than 90 % of its lines covered. With no test files it
SHALL print `SKIP`. It SHALL need no npm packages.

#### Scenario: Tests pass

- **WHEN** every web test passes and every covered script is at 90 % or more
- **THEN** the step prints one `PASS  test:web` line with the pass and fail counts

#### Scenario: Coverage too low

- **WHEN** a page script other than `main.js` has less than 90 % line coverage
- **THEN** the step fails with a `coverage: <file> has <n>% of lines covered, needs 90%` line

#### Scenario: No web tests yet

- **WHEN** `firmware/xiao/test-web/` has no `*.test.mjs` file
- **THEN** the step prints `SKIP  test:web` and does not fail the run

### Requirement: Web pages stay offline

The `web-offline` rule of `tools/check-conventions.py` SHALL flag every
`http://` or `https://` URL in the files directly in `firmware/xiao/web/`,
except URLs to `192.168.4.1` or `obsidian.local`.

#### Scenario: External URL

- **WHEN** a file in `firmware/xiao/web/` contains `https://cdn.example.com/x.js`
- **THEN** the rules step fails with a `[web-offline]` line naming the file and line

#### Scenario: Rover address

- **WHEN** a file in `firmware/xiao/web/` contains `http://192.168.4.1/`
- **THEN** no `[web-offline]` line is printed for it

### Requirement: Web files are served

The `web-assets` rule SHALL require each file directly in
`firmware/xiao/web/` to have one `WEB_ASSET` line in
`firmware/xiao/include/web_assets.def` and one `EMBED_TXTFILES` entry in
`firmware/xiao/src/CMakeLists.txt`, and SHALL flag lines in either that name
no existing file and any embedded `test-web` path.

#### Scenario: File not served

- **WHEN** a file in `firmware/xiao/web/` has no `WEB_ASSET` line or no `EMBED_TXTFILES` entry
- **THEN** the rules step fails with a `[web-assets]` line naming what to add

#### Scenario: Test file embedded

- **WHEN** `firmware/xiao/src/CMakeLists.txt` names a file under `test-web/`
- **THEN** the rules step fails with a `[web-assets]` line

### Requirement: Web scripts have tests

The `web-test` rule SHALL require each `firmware/xiao/web/<name>.js` other
than `main.js` to have `firmware/xiao/test-web/<name>.test.mjs`.

#### Scenario: Script without tests

- **WHEN** `firmware/xiao/web/foo.js` exists without `firmware/xiao/test-web/foo.test.mjs`
- **THEN** the rules step fails with a `[web-test]` line
