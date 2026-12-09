#pragma once

#include "IAlgorithm.hpp"

#include <cstdint>

namespace bwe
{

/**
 * @brief  Additive-Increase/Multiplicative-Decrease rate control, the scheme classic TCP and RTP.
 * 		   congestion control use: grows the rate by one packet per call while there are no drops, halves
 *		   it the instant any drop is reported.
 *
 *		   Stateful: unlike TfrcAlgorithm, every estimate depends on the previous one, so one instance
 *		   must be used for one channel for its whole lifetime (which is exactly how Estimator uses it).
 *
 * @ingroup BandwidthEstimator
*/
class AimdAlgorithm : public IAlgorithm
{
public:
	/**
     * @brief Constructor
     */
	explicit AimdAlgorithm(uint32_t packet_size_bytes);

	/**
     * @brief Calculates the total rate available on the channel, later split among its streams.
	 *		  The first call seeds the internal rate at @p input.receive_rate_bps.
	 *
	 * @return Estimated rate in bit/s.      
	 */
	double Estimate(const Input& input) override;

private:
	double packet_size_bytes_ = 0.;
	double rate_bps_ = 0.;
	bool initialized_ = false;
};

}
