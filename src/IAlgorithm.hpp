#pragma once

#include "Types.hpp"

namespace bwe
{

/**
 * @brief Interface of an estimation algorithm.
 *
 * @ingroup BandwidthEstimator
*/
class IAlgorithm
{
public:
	virtual ~IAlgorithm() = default;

	/**
     * @brief Calculates the total rate available on the channel, later split among its streams.
	 * 
	 * @return Estimated rate in bit/s. 
     */
	virtual double Estimate(const Input& input) = 0;
};

}
