#pragma once

#include "IAlgorithm.hpp"

#include <cstdint>

namespace bwe
{


/**
 * @brief	TCP-Friendly Rate Control (RFC 5348 throughput equation).
 *			Stateless: every estimate depends only on the given input.
 *
 * @ingroup BandwidthEstimator
*/
class TfrcAlgorithm : public IAlgorithm
{
public:
	/**
     * @brief Constructor
     */
	explicit TfrcAlgorithm(uint32_t packet_size_bytes);

	/**
     * @brief Calculates the total rate available on the channel, later split among its streams.
	 *
	 * @return Estimated rate in bit/s.      
	 */
	double Estimate(const Input& input) override;

private:
	double packet_size_bytes_ = 0.;
};

}
