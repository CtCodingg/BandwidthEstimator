# BandwidthEstimator

## Inputs

All measurements arrive per stream through one method, `Estimator::UpdateStream(StreamInput)`:
`receive_rate_bps`, `weight`, `max_rate_bps` and the stream's own `rtt_ms` and `drop_rate_percent`.
There is no global channel condition to set.

The algorithm still estimates the total rate of the shared channel, which is then split among the
streams by weight. The channel condition it sees is aggregated from the latest values of all known
streams:

- `receive_rate_bps`: sum of the streams' receive rates
- `rtt_ms`, `drop_rate_percent`: mean of the streams' values, weighted by their receive rate, so a
  stream carrying more traffic has a proportionally larger say (plain mean while every stream's
  receive rate is 0)

Removing a stream, or its timeout, also removes its RTT and drop rate from the aggregate.

## Record and replay

Format: `step,kind,streamId,rttMs,dropRatePercent,receiveRateBps,weight,maxRateBps,estimatedRateBps`,
one line per event, `kind` is `stream`, `remove` or `output`. `stream` lines carry the stream's own
`rttMs` and `dropRatePercent`. Recordings with `channel` lines, from before RTT and drop rate became
per-stream values, are rejected by `Player`. Since the estimator
recalculates on its own background thread against the wall clock, replay reproduces the recorded
*inputs* exactly but, unlike a purely stateless estimator, cannot promise bit-identical outputs -
which is also why `RecordOutput()` checkpoints are meant to be compared with a delta, not asserted
exactly.

### Recording fixtures as tests

Drop any `Recorder` output (a real one from production, or a hand-built scenario) as a `.csv` file
into `tests/fixtures/recordings/`; it is picked up automatically and replayed as its own named
GoogleTest test (`RecordingFixtureTest.<filename>`), no test code required. It always checks the
replay is structurally sane (settles on the right stream count, finite, non-negative rates); if the
recording also has `RecordOutput()` checkpoints, their values are compared against the live replay
within a relative delta. `realistic_session.csv` is the checked-in example, including checkpoints
for its final state. For a test that also asserts on that one recording explicitly, see
`RecordReplayTest.ReplaysARealisticRecordedSession`.

## Algorithm: TFRC

TCP-Friendly Rate Control (RFC 5348) gives the rate a TCP connection would reach under the
same round-trip time and loss:

```
X = s / ( R·sqrt(2p/3) + t_RTO · 3·sqrt(3p/8) · p · (1 + 32p²) )

s     packet size in bytes (Config::packet_size_bytes)
R     round-trip time in seconds (rtt_ms / 1000)
p     drop rate as fraction (drop_rate_percent / 100)
t_RTO 4·R
```

Result in bit/s: `rate = max( min(8·X, 2·receiveRate), 8·s / 64 )`

- `p = 0`: the equation has no limit, the rate is `2·receiveRate`
- upper limit `2·receiveRate`: the sender can at most double its rate per estimate
- lower limit: one packet per 64 seconds

Pros: smooth rate, fair against TCP and other TFRC streams on the same channel, cheap, no state.
Cons: reacts only after drops occur (no delay-based early detection); probes by doubling
while there are no drops; uses the plain drop rate instead of the RFC's loss event rate,
so bursty losses reduce the rate more than in RFC 5348.

## Algorithm: AIMD

Additive-Increase/Multiplicative-Decrease, the scheme classic TCP and RTP congestion control use.
Unlike TFRC it is stateful: every estimate builds on the previous one, seeded at `receiveRate` on
the first call.

- no drops: `rate += 8 · packet_size_bytes` (grows by one packet per call)
- any drop (`drop_rate_percent > 0`): `rate *= 0.5`, regardless of how large the drop rate is
- floor: one packet per 64 seconds, same as TFRC

Pros: simple, cheap, easy to reason about and test deterministically.
Cons: oscillates more than TFRC's smooth equation, is less fair against non-AIMD traffic, and
treats every drop the same regardless of severity (a 0.1% and a 50% drop rate cut the rate by the
same factor).

## Algorithm: RTT-trend

Delay-primary, loss-backstop rate control. TFRC and AIMD both treat any loss as a congestion
signal, which is the RFC 5348 / classic-TCP assumption for wired links - on a link where most loss
is corruption rather than queueing (radio, interference, fading), that assumption needlessly cuts
the rate on a link that is otherwise fine. This algorithm instead reacts primarily to RTT rising
above its observed baseline (i.e. actual queueing), and only falls back to loss as a backstop once
it gets severe - the case of a link with too little buffering to show queueing delay before it
drops.

Stateful, like AIMD: every estimate depends on the previous one and on the lowest RTT observed so
far (its baseline).

- baseline: `min_rtt = min(min_rtt, rttMs)`, never decreases
- overuse (`rttMs - min_rtt > 30`) or severe loss (`dropRatePercent > 10`): `rate *= 0.85`
- otherwise (including ordinary background loss): `rate += 8 · packet_size_bytes`
- floor: one packet per 64 seconds, same as TFRC and AIMD

Pros: tolerates the kind of loss a radio/wireless link produces under normal conditions instead of
needlessly backing off; reacts to real queueing before it turns into loss.
Cons: the 30 ms / 10% thresholds are tuned heuristics, not a standardized reference equation like
TFRC's - they may need adjusting per link; the RTT baseline only ever decreases, so a permanent
route change to a higher-latency path is read as sustained congestion until the process restarts.

## SRT mapping

Per stream, i.e. from the statistics of each SRT socket separately:

| Input               | SRT statistics (receiver, per interval)                 |
|---------------------|----------------------------------------------------------|
| `rtt_ms`            | `msRTT`                                                  |
| `drop_rate_percent` | `100 · pktRcvLoss / (pktRecv + pktRcvLoss)`              |
| `receive_rate_bps`  | `mbpsRecvRate · 1e6`                                     |
| `packet_size_bytes` | `SRTO_PAYLOADSIZE` (default 1316)                        |
