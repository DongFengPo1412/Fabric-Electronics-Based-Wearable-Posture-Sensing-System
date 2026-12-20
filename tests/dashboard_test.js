'use strict';

// Run the script served by the firmware with a simulated network and clock.
const assert = require('assert').strict;
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const sketch = fs.readFileSync(path.join(__dirname, '../src/firmware/wearable_posture_node.ino'), 'utf8');
const page = sketch.split('<script>')[1].split('</script>')[0];
const healthy = 'POSTURE: WITHIN THRESHOLD';
const expired = 'IMU: DATA UNAVAILABLE';

function simulate(replies) {
  let now = 0;
  const nodes = {'posture-badge': {}, pitch: {}, roll: {}, accel: {}};
  const jobs = new Set();
  function schedule(fn, delay) {
    const job = {fn, time: now + delay};
    jobs.add(job);
    return job;
  }
  vm.runInNewContext(page, {
    document: {getElementById: id => nodes[id]},
    performance: {now: () => now},
    setTimeout: schedule, clearTimeout: job => jobs.delete(job),
    AbortController,
    fetch: (url, options) => new Promise((resolve, reject) => {
      options.signal.addEventListener('abort', () => reject(new Error('timeout')));
      const next = replies.shift();
      if (!next) return;  // unreachable device
      const sample = Object.assign({valid: true, abnormal: false, pitch: 2, roll: 3, accel: 1, age_ms: 0}, next);
      schedule(() => resolve({ok: true, json: async () => sample}), next.delay);
    })
  });
  return async function check(time, status) {
    while (jobs.size) {
      const next = [...jobs].sort((a, b) => a.time - b.time)[0];
      if (next.time > time) break;
      now = next.time;
      jobs.delete(next);
      next.fn();
      await new Promise(setImmediate);
    }
    assert.equal(nodes['posture-badge'].innerText, status);
    if (status === expired || status === 'CONNECTION LOST') {
      for (const id of ['pitch', 'roll', 'accel']) assert.equal(nodes[id].innerText, '--');
    }
  };
}

(async () => {
  const disconnected = simulate([{delay: 0}]);
  await disconnected(999, healthy);
  await disconnected(1000, expired);
  await disconnected(1700, 'CONNECTION LOST');
  await simulate([{delay: 1200}])(1200, expired);
  await simulate([{delay: 50, age_ms: 950}])(50, expired);
  const renewal = simulate([{delay: 50, age_ms: 500}, {delay: 100, age_ms: 100, abnormal: true}]);
  await renewal(349, healthy);
  await renewal(1149, 'ALERT: TILT THRESHOLD');
  await renewal(1150, expired);
  for (const sample of [{valid: false}, {age_ms: null}, {age_ms: -1}, {pitch: null}]) {
    await simulate([{delay: 0}, {...sample, delay: 0}])(200, expired);
  }
  console.log('Dashboard timing and invalid samples passed');
})().catch(error => { console.error(error); process.exitCode = 1; });
