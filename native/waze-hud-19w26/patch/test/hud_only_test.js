#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 JustAnotherPU; waze-hud-19w26 changes 2026-12-08
/* waze-hud-19w26 is HUD arrows only: `patchd.js activate` and `deactivate`
 * exit 0 and write nothing to carplay or aapd (no patch, no backup, no
 * pending marker) and run no systemctl, mount or reboot, with or without
 * robertnisipeanu's Waze on cluster installed; the daemon refuses apply and
 * aa-apply with the HUD-only reason. Harness from conflict_test.js.
 *
 *   node hud_only_test.js
 */
'use strict';

var fs = require('fs');
var os = require('os');
var net = require('net');
var path = require('path');
var cp = require('child_process');

var PATCHD = path.join(__dirname, '..', 'patchd.js');
var fails = 0;
function ok(name, cond, detail) {
    process.stdout.write((cond ? 'ok   ' : 'FAIL ') + name + (detail !== undefined && !cond ? '  — ' + detail : '') + '\n');
    if (!cond) fails++;
}

var dir = fs.mkdtempSync(path.join(os.tmpdir(), 'w19-hudonly-'));
var children = [];
process.on('exit', function () {
    children.forEach(function (c) { try { c.kill('SIGKILL'); } catch (e) {} });
    try { cp.execFileSync('rm', ['-rf', dir]); } catch (e) {}
});

var OTHER = path.join(dir, 'other', 'current', 'component.json');
var CALLS = path.join(dir, 'calls');
var BIN = path.join(dir, 'bin');
var SOCKDIR = path.join(dir, 'shm');
var TGT = path.join(dir, 'carplay');
var AAPD = path.join(dir, 'aapd');
var AAPD_CONF = path.join(dir, 'aapd.conf');
fs.mkdirSync(BIN);
fs.mkdirSync(path.dirname(OTHER), { recursive: true });
fs.writeFileSync(CALLS, '');
['systemctl', 'kill', 'reboot', 'mount', 'journalctl'].forEach(function (n) {
    fs.writeFileSync(path.join(BIN, n), '#!/bin/sh\necho "' + n + ' $*" >> "' + CALLS + '"\n');
    fs.chmodSync(path.join(BIN, n), 0o755);
});
/* The deploy tool: status lists what is installed; uninstall of the other
 * tool removes its folder, as mgu-deploy does; FAIL_ID fails that removal. */
var INSTALLED = path.join(dir, 'installed.json');
var DEPLOY = path.join(dir, 'mgu-deploy.sh');
fs.writeFileSync(DEPLOY, '#!' + process.execPath + '\n' + [
    "var fs = require('fs'), a = process.argv.slice(2);",
    "fs.appendFileSync(" + JSON.stringify(CALLS) + ", 'deploy ' + a.join(' ') + '\\n');",
    "var ids = JSON.parse(fs.readFileSync(" + JSON.stringify(INSTALLED) + ", 'utf8'));",
    "if (a[0] === 'status') { process.stdout.write(JSON.stringify({ components: ids.map(function (id) { return { id: id }; }) })); process.exit(0); }",
    "if (a[0] === 'uninstall') {",
    "    if (process.env.FAIL_ID === a[1]) { process.stderr.write('waze-on-cluster deactivate: refused\\n'); process.exit(2); }",
    "    fs.writeFileSync(" + JSON.stringify(INSTALLED) + ", JSON.stringify(ids.filter(function (i) { return i !== a[1]; })));",
    "    if (a[1] === 'waze-on-cluster') require('child_process').execFileSync('rm', ['-rf', " + JSON.stringify(path.join(dir, 'other')) + "]);",
    "}",
].join('\n') + '\n');
fs.chmodSync(DEPLOY, 0o755);

var CARPLAY = Buffer.from('a carplay patched by the other tool');
fs.writeFileSync(TGT, CARPLAY, { mode: 0o755 });
fs.writeFileSync(AAPD, 'aapd');
fs.writeFileSync(AAPD_CONF, 'conf');
fs.writeFileSync(OTHER, '{"id":"waze-on-cluster"}');

var ENV = Object.assign({}, process.env, {
    PATH: BIN + path.delimiter + process.env.PATH,
    WOC_OTHER_TOOL_FILE: OTHER,
    WOC_DEPLOY: DEPLOY,
    WOC_PATCH_SOCK: path.join(SOCKDIR, 'patch.sock'),
    WOC_CARPLAY: TGT,
    WOC_AAPD: AAPD,
    WOC_AAPD_CONF: AAPD_CONF,
    WOC_MOUNT: path.join(BIN, 'mount'),
    WOC_PROC_MOUNTS: path.join(dir, 'no-mounts'),
    WOC_UNIT_DIRS: path.join(dir, 'no-units'),
    WOC_CAPTURE_SOCK: path.join(dir, 'no-capture.sock'),
    WOC_DLT_RECEIVE: path.join(dir, 'no-dlt-receive'),
    WOC_DLT_RETRY_MS: '600000',
    WOC_REBOOT_CMD: path.join(BIN, 'reboot'),
    WOC_STATE_DIR: path.join(dir, 'var'),
    WOC_REMOUNT_LOCK: path.join(SOCKDIR, 'remount.lock'),
});

function hook(which) {
    var r = cp.spawnSync(process.execPath, [PATCHD, which], { env: ENV, encoding: 'utf8', timeout: 30000 });
    var lines = (r.stdout || '').split('\n').filter(function (l) { return l.trim(); });
    var result = {};
    try { result = JSON.parse(lines[lines.length - 1]); } catch (e) {}
    return { code: r.status, result: result, out: (r.stdout || '') + (r.stderr || '') };
}
function untouched() {
    return fs.readFileSync(TGT).equals(CARPLAY) && fs.readFileSync(AAPD, 'utf8') === 'aapd' &&
        !fs.existsSync(TGT + '.w19-orig') && !fs.existsSync(AAPD + '.w19-orig') &&
        !fs.existsSync(path.join(SOCKDIR, 'activation-pending'));
}
function calls() { return fs.readFileSync(CALLS, 'utf8').split('\n').filter(Boolean); }

/* patchd as a daemon: send cmds in turn, resolve with every status seen. */
function daemon(cmds, until) {
    return new Promise(function (resolve, reject) {
        var d = cp.spawn(process.execPath, [PATCHD], { env: ENV, stdio: ['ignore', 'ignore', 'inherit'] });
        children.push(d);
        var tries = 0, seen = [];
        var timer = setTimeout(function () { d.kill('SIGKILL'); reject(new Error('timed out; saw ' + JSON.stringify(seen))); }, 20000);
        (function connect() {
            var c = net.connect(path.join(SOCKDIR, 'patch.sock')), buf = '', sent = false;
            c.setEncoding('utf8');
            c.on('error', function () { if (++tries > 200) { reject(new Error('no patchd socket')); } else setTimeout(connect, 25); });
            c.on('data', function (chunk) {
                buf += chunk;
                var i;
                while ((i = buf.indexOf('\n')) >= 0) {
                    var m = JSON.parse(buf.slice(0, i));
                    buf = buf.slice(i + 1);
                    if (m.ev !== 'status') continue;
                    seen.push(m);
                    if (!sent) { sent = true; cmds.forEach(function (x) { c.write(JSON.stringify(x) + '\n'); }); }
                    if (until(m, seen)) { clearTimeout(timer); c.destroy(); d.kill('SIGKILL'); resolve(seen); return; }
                }
            });
        })();
    });
}

var REASON = 'HUD arrows only on this software: CarPlay and Android Auto are left as they are';
function quiet() { return !calls().some(function (l) { return /^(systemctl|kill|reboot|mount) /.test(l); }); }

[true, false].forEach(function (otherInstalled) {
    var tag = otherInstalled ? ' (other Waze on cluster installed)' : ' (alone)';
    if (otherInstalled) fs.writeFileSync(OTHER, '{"id":"waze-on-cluster"}');
    else try { fs.unlinkSync(OTHER); } catch (e) {}
    ['activate', 'deactivate'].forEach(function (which) {
        fs.writeFileSync(CALLS, '');
        var r = hook(which);
        ok(which + ' exits 0' + tag, r.code === 0, r.out);
        ok(which + ' says HUD only' + tag, r.result.status === which + ': ' + REASON, JSON.stringify(r.result));
        ok(which + ' leaves carplay and aapd as they are' + tag, untouched());
        ok(which + ' runs no systemctl, kill, mount or reboot' + tag, quiet(), calls().join('; '));
        ok(which + ' is not blocked' + tag, !r.result.blocked);
    });
});

fs.writeFileSync(CALLS, '');
daemon([{ cmd: 'apply', panel: 'high', mode: 'avb' }, { cmd: 'aa-apply' }], function (m, seen) {
    return seen.some(function (s) { return s.reason === REASON && s.state !== 'error'; }) &&
        seen.some(function (s) { return s.aa && s.aa.reason === REASON; });
}).then(function (seen) {
    ok('the daemon refuses Enable map with the HUD-only reason', seen.some(function (s) { return s.reason === REASON; }));
    ok('the daemon refuses Android Auto with the HUD-only reason', seen.some(function (s) { return s.aa && s.aa.reason === REASON; }));
    ok('carplay and aapd still untouched', untouched());
    ok('still no systemctl, kill, mount or reboot', quiet(), calls().join('; '));
}, function (e) {
    ok('the daemon answers apply and aa-apply', false, e.message);
}).then(function () {
    process.stdout.write(fails ? fails + ' failed\n' : 'hud_only_test: all passed\n');
    process.exit(fails ? 1 : 0);
});
