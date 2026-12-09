#pragma once

#include "Estimator.hpp"
#include "Types.hpp"

#include <cstdint>
#include <istream>
#include <vector>

namespace bwe
{

/**
 * @brief  Kind of one recorded event, mirrors the Estimator method (or output checkpoint) that produced it.
 *
 * @ingroup BandwidthEstimator
*/
enum class EventKind
{
	kChannel, ///< Estimator::UpdateChannel(rtt_ms, drop_rate_percent).
	kStream, ///< Estimator::UpdateStream(stream).
	kRemove, ///< Estimator::RemoveStream(stream.stream_id).
	kOutput ///< Recorder::RecordOutput(); informational only, Replay() ignores it.
};

/**
 * @brief  One recorded call to the Estimator, or a Recorder::RecordOutput() checkpoint.
 *
 * @ingroup BandwidthEstimator
*/
struct RecordedEvent
{
	uint64_t step = 0; ///< Step number written by the Recorder.
	EventKind kind = EventKind::kChannel;
	double rtt_ms = 0.0; ///< Valid for EventKind::kChannel.
	double drop_rate_percent = 0.0; ///< Valid for EventKind::kChannel.
	StreamInput stream; ///< Valid for EventKind::kStream (all fields); stream_id only for
	                    ///< EventKind::kRemove and EventKind::kOutput.
	double estimated_rate_bps = 0.0; ///< Valid for EventKind::kOutput.
};

/**
 * @brief  Reads a recording and replays its events into an estimator.
 *
 * @ingroup BandwidthEstimator
*/
class Player
{
public:
	/**
     * @brief Reads all lines from @p in. Empty lines are skipped.
     */
	explicit Player(std::istream& in);

	/**
     * @brief All recorded events in file order.
     */
	const std::vector<RecordedEvent>& Events() const;

	/**
     * @brief Feeds every recorded event into @p estimator, in file order. EventKind::kOutput events are
	 *		  skipped: they are not an Estimator input, only informational (see Recorder::RecordOutput()).
	 *		  Since Estimator recalculates on its own background thread, this does not wait for or
	 *		  return results; poll estimator.Outputs() afterwards for the current state.
     */
	void Replay(Estimator& estimator) const;

private:
	std::vector<RecordedEvent> events_;
};

}
