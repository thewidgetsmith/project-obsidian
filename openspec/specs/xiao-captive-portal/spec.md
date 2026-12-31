# xiao-captive-portal Specification

## Purpose

A phone that joins the rover's access point is sent to the rover's page on
its own: every name it looks up resolves to the rover, DHCP names the portal,
and unknown web paths redirect to it.

## Requirements

### Requirement: DNS answers

The reply to a valid query SHALL keep the query's ID and RD bit, set QR and
AA, carry the question and no authority or additional records, and, when the
question is type `A`, class `IN`, answer with one `A` record holding the AP
address with TTL `CONFIG_DNS_TTL_S` (60 s). Any other question type SHALL get
no answer records.

#### Scenario: A query answered

- **WHEN** an `A`/`IN` query for `connectivitycheck.gstatic.com` with ID 0x1234 and RD set is answered with address 192.168.4.1
- **THEN** the reply has ID 0x1234, flags 0x8500, one question, one answer, and the answer is `C0 0C 00 01 00 01 00 00 00 3C 00 04 C0 A8 04 01`

#### Scenario: Other types get no answer

- **WHEN** an `AAAA` query is answered
- **THEN** the reply carries the question and zero answers

#### Scenario: EDNS record dropped

- **WHEN** an `A` query carrying one EDNS additional record is answered
- **THEN** the reply has zero additional records and ends after its answer

### Requirement: DNS packets ignored

A packet SHALL get no reply unless it is a standard query (QR 0, opcode 0)
with exactly one question whose name is plain labels: no compression
pointers, labels of at most 63 bytes, at most 255 bytes in all, all inside
the packet. A reply that does not fit the output buffer SHALL not be sent.

#### Scenario: Malformed packets ignored

- **WHEN** the packet is shorter than 12 bytes, is a response, has two questions, uses a compression pointer in the name, or ends inside the question
- **THEN** there is no reply

#### Scenario: Output too small

- **WHEN** a valid `A` query's 63-byte reply would go into a 62-byte buffer
- **THEN** there is no reply

### Requirement: DNS responder service

`captive_dns_init()` SHALL open the DNS socket and set DHCP option 114 to
`CONFIG_CAPTIVE_PORTAL_URI` (`http://192.168.4.1/`), log
`dns: captive portal on 192.168.4.1` and return true, or log
`dns: captive portal failed` and return false. `captive_dns_poll()` SHALL
answer at most `CONFIG_DNS_MAX_PER_POLL` (4) waiting packets per call, each to
the address and port it came from, and SHALL NOT wait.

#### Scenario: Query answered to its sender

- **GIVEN** `captive_dns_init()` succeeded
- **WHEN** one valid `A` query from 192.168.4.2 port 5353 is waiting and `captive_dns_poll()` runs
- **THEN** one reply is sent to 192.168.4.2 port 5353

#### Scenario: Four per poll

- **WHEN** six valid queries are waiting
- **THEN** the first poll sends four replies and the second sends two

#### Scenario: HIL: nslookup

- **WHEN** `nslookup example.com 192.168.4.1` runs on a laptop joined to the AP
- **THEN** it answers 192.168.4.1

### Requirement: Captive portal at boot

`app_init()` SHALL call `captive_dns_init()` after `web_server` and log
`captive_dns: OK` or `captive_dns: FAIL`; `app_loop_once()` SHALL call
`captive_dns_poll()` last.

#### Scenario: Boot log

- **WHEN** a host test calls `app_init()` with the mocks' defaults
- **THEN** the log ends with `web_server: OK`, `dns: captive portal on 192.168.4.1`, `captive_dns: OK` and the summary line

### Requirement: Portal redirect

The HTTP server SHALL answer any path it has no handler for with
`303 See Other`, `Location: http://192.168.4.1/` and a short text body, so
phones' connectivity probes open the rover's page.

#### Scenario: HIL: Probe redirected

- **WHEN** `curl -i http://192.168.4.1/generate_204` runs on a laptop joined to the AP
- **THEN** it returns `303` with `Location: http://192.168.4.1/` and a body

#### Scenario: HIL: Sign-in sheet

- **WHEN** an Android phone and an iPhone each join the AP
- **THEN** each pops up a sign-in sheet showing the placeholder page within a few seconds
