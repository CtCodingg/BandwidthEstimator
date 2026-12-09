#pragma once

#include "Types.hpp"

#include <cstdint>
#include <mutex>
#include <ostream>

namespace bwe
{

/**
 * @brief  Writes the events accepted by Estimator (UpdateChannel/UpdateStream/RemoveStream), plus
 *		   optionally a computed Estimator::Outputs() value as a checkpoint, as CSV, one line per event,
 *		   in call order. Thread-safe.
 *		   Values use '.' as decimal separator and full precision, so a replay feeds identical values.
 *
 * @ingroup BandwidthEstimator
*/
class Recorder
{
public:
	/**
     * @brief First line of every recording.
     */
	static constexpr const char* kHeader = "step,kind,streamId,rttMs,dropRatePercent,receiveRateBps,weight,maxRateBps,estimatedRateBps";

	/**
     * @brief Writes the header to @p out. @p out must outlive the recorder.
     */
	explicit Recorder(std::ostream& out);

	/**
     * @brief Records a call to Estimator::UpdateChannel(). The step number starts at 1.
     */
	void RecordChannel(double rtt_ms, double drop_rate_percent);

	/**
     * @brief Records a call to Estimator::UpdateStream().
     */
	void RecordStream(const StreamInput& stream);

	/**
     * @brief Records a call to Estimator::RemoveStream().
     */
	void RecordRemove(StreamId stream_id);

	/**
     * @brief Records one computed Estimator::Outputs() entry as a checkpoint of the rate expected at
	 *		  this point in the recording, e.g. after the session settles. Purely informational: Player
	 *		  does not feed this back into a replayed Estimator, so it never affects replay behavior.
     */
	void RecordOutput(const Output& output);

private:
	void _WriteLine(const char* kind, StreamId stream_id, double rtt_ms, double drop_rate_percent,
		double receive_rate_bps, double weight, double max_rate_bps, double estimated_rate_bps);

	std::mutex mutex_;
	std::ostream& out_;
	uint64_t step_ = 0;
};

}
