#pragma once

#include <cstdint>
#include <limits>

namespace bwe
{

/// Identifies one stream sharing the channel, i.e. one sender.
using StreamId = uint32_t;

/// Available estimation algorithms.
enum class AlgorithmType
{
	kTfrc, ///< TCP-Friendly Rate Control, throughput equation of RFC 5348.
	kAimd, ///< Additive-Increase/Multiplicative-Decrease, classic TCP/RTP congestion control.
	kRttTrend ///< Delay-primary, loss-backstop: reacts to RTT rise, tolerates ordinary loss. Good
	          ///< fit for links (e.g. radio) where most loss is corruption, not congestion.
};

/// Estimator configuration.
struct Config
{
	AlgorithmType algorithm = AlgorithmType::kTfrc; ///< Algorithm to use.
	uint32_t packet_size_bytes = 1316; ///< Payload size of one packet in bytes, must be > 0.
	uint32_t update_interval_ms = 100; ///< How often the background thread recalculates the outputs, must be > 0.
	uint32_t stream_timeout_ms = 0; ///< Drops a stream once its last UpdateStream() call is older than
	                                ///< this, as if RemoveStream() was called. 0 disables the timeout.
};

/// Condition of the channel, used by IAlgorithm to estimate its total rate.
/// Carries no per-stream information; it is the aggregate of all streams an algorithm call sees,
/// built by the Estimator from the latest StreamInput of every known stream.
struct Input
{
	double rtt_ms = 0.0; ///< Round-trip time of the channel in milliseconds, receive-rate weighted mean of
	                     ///< all streams' rtt_ms. Must be > 0.
	double drop_rate_percent = 0.0; ///< Share of lost packets of the channel in percent, receive-rate weighted
	                                ///< mean of all streams' drop_rate_percent. 0 to 100.
	double receive_rate_bps = 0.0; ///< Currently received data rate of the channel in bit/s, sum of all
	                               ///< streams' receive_rate_bps. Must be >= 0.
};

/// Measurement of one stream sharing the channel, taken at the receiver.
struct StreamInput
{
	StreamId stream_id = 0; ///< Stream (sender) the values belong to.
	double receive_rate_bps = 0.0; ///< Currently received data rate of this stream in bit/s, must be >= 0.
	double weight = 1.0; ///< Share of the channel this stream gets, relative to the other streams' weights. Must be > 0.
	double max_rate_bps = std::numeric_limits<double>::infinity(); ///< Upper bound of the output rate. Must be > 0.
	double rtt_ms = 0.0; ///< Round-trip time measured for this stream in milliseconds, must be > 0.
	double drop_rate_percent = 0.0; ///< Share of lost packets of this stream in percent, 0 to 100.
};

/// Estimation result for one stream.
struct Output
{
	StreamId stream_id = 0; ///< Stream (sender) the result belongs to.
	double rate_bps = 0.0; ///< Rate the sender may use in bit/s.
};

}
